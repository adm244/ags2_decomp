#!/usr/bin/env python3
"""Measure the AGS build number and compile stamp of the engine binaries we hold.

Every number this tool reports is read out of the binary itself, never from a
file name or a directory name:

  * "ACI version X.YY.ZZZ"        -> the build number
  * "Compiled on <date> at <time>" -> the compile stamp

Three container shapes are handled:

  * DJP-wrapped DJGPP-COFF DOS engines (2.00-2.21). The wrapper carries an
    LZO1X-compressed copy of the real COFF image; the wrapper is unpacked
    first and the strings are read from the unpacked image. The layout is the
    DJP v1.05/1.07 one: COFF header at e_cp * 512, decompressor block size in
    coff[16], compressed stream size in coff[26], stream at
    coff + 0xa8 + coff[16].
  * Plain DJGPP-COFF images (the unpacked copies under /workspace/unpacked and
    the orig/ copies in this repository).
  * Win32 PE images. The 2.4x-2.5x engines are UPX-packed, so their version
    strings only exist in the unpacked image; the unpacked copies live under
    /workspace/unpacked_pe.

Usage:

    python3 tools/measure_builds.py FILE [FILE ...]
    python3 tools/measure_builds.py --roots ROOT [ROOT ...] [--json OUT]

The output is one JSON record per binary.
"""

from __future__ import annotations

import argparse
import ctypes
import datetime
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The UPX binary that unpacked the Win32 and DOS images of 2.25-2.71 (5.3.1).
# The version strings of a packed image live in the compressed sections, so the
# image is unpacked before the strings are read. Override with AGS_UPX.
UPX_BIN = os.environ.get("AGS_UPX", "/workspace/toolchain/upx/upx")

ACI_RE = re.compile(rb"ACI version ([0-9]+\.[0-9]+\.[0-9]+)")
ACI_ANY_RE = re.compile(rb"ACI version[^0-9]{0,4}([0-9]+(?:\.[0-9]+){1,3})")
COMPILED_RE = re.compile(
    rb"Compiled on ([A-Z][a-z]{2} [ 0-9][0-9] [0-9]{4} at [0-9:]+)"
)
BUILD_RE = re.compile(rb"(?<![0-9.])([0-9]\.[0-9]{2}\.[0-9]{3})(?![0-9.])")
AGS_MARKERS = (
    b"Adventure Game Studio",
    b"Adventure Creator",
    b"ACI version",
    b"Compiled on",
)


# --------------------------------------------------------------------------
# container handling


def _lzo_lib():
    try:
        return ctypes.CDLL("liblzo2.so.2")
    except OSError:
        return None


def _lzo_decompress_c(src, out_size):
    lib = _lzo_lib()
    if lib is None:
        raise RuntimeError("liblzo2 not available")
    lib.lzo1x_decompress_safe.argtypes = [
        ctypes.c_char_p,
        ctypes.c_size_t,
        ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_size_t),
        ctypes.c_void_p,
    ]
    lib.lzo1x_decompress_safe.restype = ctypes.c_int
    out = ctypes.create_string_buffer(out_size + 4096)
    n = ctypes.c_size_t(out_size + 4096)
    rc = lib.lzo1x_decompress_safe(src, len(src), out, ctypes.byref(n), None)
    if rc != 0 and not (rc == -8 and n.value > 0):
        raise RuntimeError("lzo1x_decompress_safe failed rc=%d" % rc)
    return out.raw[: n.value]


def _lzo_decompress_py(src, out_size):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import lzo1x

    out = lzo1x.lzo1x_decompress(src, max_out=max(out_size, 1 << 26))
    if isinstance(out, tuple):
        out = out[0]
    return bytes(out)


def unpack_djp(data):
    """Return the unpacked COFF image of a DJP-wrapped DOS exe, or None."""
    if data[:2] != b"MZ" or len(data) < 1024:
        return None
    cblp, cp = struct.unpack_from("<HH", data, 2)
    off = cp * 512 + (cblp - 512 if cblp else 0)
    if off + 0xA8 > len(data):
        return None
    coff = struct.unpack_from("<42I", data, off)
    if (coff[0] & 0xFFFF) != 0x14C:
        return None
    block = coff[16]
    stream_size = coff[26]
    total = coff[6] + coff[7]
    if stream_size <= 0 or total <= 0:
        return None
    start = off + 0xA8 + block
    if start + stream_size > len(data) or total > 200 * 1024 * 1024:
        return None
    src = data[start : start + stream_size]
    for fn in (_lzo_decompress_c, _lzo_decompress_py):
        try:
            out = fn(src, total)
        except Exception:
            continue
        if out and len(out) > 4096:
            return out
    return None


def unpack_upx(path):
    """Return the unpacked image of a UPX-packed file, or None."""
    if not os.path.isfile(UPX_BIN):
        return None
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, "unpacked.bin")
        try:
            proc = subprocess.run(
                [UPX_BIN, "-d", "-q", "-o", out, path],
                capture_output=True,
                timeout=120,
            )
        except Exception:
            return None
        if proc.returncode != 0 or not os.path.isfile(out):
            return None
        with open(out, "rb") as fh:
            return fh.read()


def is_coff(data):
    return len(data) > 4 and data[:2] == b"\x4c\x01"


def pe_timestamp(data):
    """Return the PE COFF TimeDateStamp as an ISO string, or None."""
    if data[:2] != b"MZ" or len(data) < 0x40:
        return None
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    if e_lfanew + 8 > len(data) or data[e_lfanew : e_lfanew + 4] != b"PE\x00\x00":
        return None
    ts = struct.unpack_from("<I", data, e_lfanew + 8)[0]
    if ts == 0:
        return None
    return datetime.datetime.fromtimestamp(ts, datetime.timezone.utc).strftime(
        "%Y-%m-%dT%H:%M:%SZ"
    )


# --------------------------------------------------------------------------
# measurement


def _pick_banner_version(aci, compiled, data):
    """Pick the engine's own build when an image carries more than one.

    The engine banner is the version that sits right before "Compiled on";
    the other strings in the image belong to data files or to the minimum
    engine version a game requires.
    """
    for stamp in compiled:
        idx = data.find(stamp.encode("latin-1"))
        if idx < 0:
            continue
        window = data[max(0, idx - 64) : idx]
        found = ACI_RE.findall(window)
        if found:
            return found[-1].decode("latin-1")
    return aci[0]


def read_build(data):
    """Return (build, compiled, all_version_strings) read out of the image."""
    aci = sorted({m.group(1).decode("latin-1") for m in ACI_RE.finditer(data)})
    compiled = sorted({m.group(1).decode("latin-1") for m in COMPILED_RE.finditer(data)})
    every = sorted({m.group(1).decode("latin-1") for m in ACI_ANY_RE.finditer(data)})
    build = None
    if aci:
        build = aci[0] if len(aci) == 1 else _pick_banner_version(aci, compiled, data)
    else:
        loose = sorted({m.group(1).decode("latin-1") for m in BUILD_RE.finditer(data)})
        if loose and any(marker in data for marker in AGS_MARKERS):
            build = loose[0]
    return build, compiled, every


def upx_version():
    try:
        proc = subprocess.run([UPX_BIN, "--version"], capture_output=True, timeout=30)
        return proc.stdout.decode("latin-1").split()[1]
    except Exception:
        return "?"


def measure(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    rec = {
        "path": path,
        "bytes": len(raw),
        "sha256": hashlib.sha256(raw).hexdigest(),
        "container": "unknown",
        "build": None,
        "compiled": [],
        "version_strings": [],
        "pe_timestamp": None,
        "note": None,
    }
    image = raw
    if is_coff(raw):
        rec["container"] = "coff (plain DJGPP image)"
    else:
        unpacked = unpack_djp(raw)
        if unpacked is not None:
            image = unpacked
            rec["container"] = "djp (LZO1X-unpacked DJGPP-COFF)"
        elif b"UPX!" in raw:
            upx = unpack_upx(path)
            if upx is not None:
                image = upx
                rec["container"] = "upx (unpacked with upx %s)" % upx_version()
            else:
                rec["container"] = "upx (packed; not unpacked)"
        elif raw[:2] == b"MZ":
            if pe_timestamp(raw) is not None:
                rec["container"] = "pe (win32)"
            else:
                rec["container"] = "mz (dos executable)"
        else:
            rec["container"] = "raw"
    build, compiled, every = read_build(image)
    rec["build"] = build
    rec["compiled"] = compiled
    rec["version_strings"] = every
    rec["pe_timestamp"] = pe_timestamp(image)
    if build is None:
        if b"UPX!" in raw:
            rec["note"] = "UPX-packed: the version strings live in the compressed sections"
        else:
            rec["note"] = "no ACI version string found in the image"
    elif len(every) > 1:
        rec["note"] = "other version strings in the image: " + ", ".join(
            v for v in every if v != build
        )
    return rec


# --------------------------------------------------------------------------
# driver


def iter_files(roots):
    for root in roots:
        if os.path.isfile(root):
            yield root
            continue
        for dirpath, dirnames, filenames in os.walk(root):
            dirnames[:] = sorted(d for d in dirnames if d != ".git")
            for fn in sorted(filenames):
                yield os.path.join(dirpath, fn)


def main(argv=None):
    ap = argparse.ArgumentParser(description="measure AGS build numbers")
    ap.add_argument("files", nargs="*", help="binaries to measure")
    ap.add_argument("--roots", nargs="*", default=[], help="directories to scan")
    ap.add_argument("--json", help="write the records to this file")
    args = ap.parse_args(argv)

    paths = list(args.files)
    for root in args.roots:
        paths.extend(iter_files([root]))
    if not paths:
        ap.error("no files given")

    records = []
    for p in paths:
        try:
            records.append(measure(p))
        except Exception as exc:
            records.append({"path": p, "error": str(exc)})
    text = json.dumps(records, indent=1, sort_keys=True) + "\n"
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            fh.write(text)
        print("wrote %s (%d records)" % (args.json, len(records)))
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
