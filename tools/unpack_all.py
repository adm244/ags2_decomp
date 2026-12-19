#!/usr/bin/env python3
"""Unpack every downloaded AGS DOS engine into a plain COFF image.

Handles:
  * djp-packed DJGPP executables (LZO1X blob in the loader's .data)
  * plain stub+COFF executables (nothing to decompress)
  * UPX-packed files are reported and skipped (needs the upx binary)

Output: /workspace/unpacked/<version>/<engine>.coff  + a JSON report.
"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lzo1x import lzo1x_decompress  # noqa: E402

BIN = "/workspace/bin"
OUT = "/workspace/unpacked"


def find_coff(data):
    for off in range(0, min(len(data) - 64, 1 << 16), 4):
        machine, nsect, _t, _s, _n, optsz, flags = struct.unpack_from("<HHIIIHH", data, off)
        if machine == 0x014C and 1 <= nsect <= 20 and optsz == 28 and (flags & 0x0002):
            return off, nsect, optsz
    return None


def sections(data, coff_off, nsect, optsz):
    base = coff_off + 20 + optsz
    out = []
    for i in range(nsect):
        h = base + i * 40
        name = data[h:h + 8].rstrip(b"\0").decode("latin1")
        paddr, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, h + 8)
        out.append(dict(name=name, paddr=paddr, vaddr=vaddr, rawsize=rawsize, rawptr=rawptr))
    return out


def main():
    report = []
    for version in sorted(os.listdir(BIN)):
        vdir = os.path.join(BIN, version)
        for fn in sorted(os.listdir(vdir)):
            path = os.path.join(vdir, fn)
            data = open(path, "rb").read()
            entry = dict(version=version, file=fn, size=len(data))
            if data[:2] != b"MZ":
                entry["status"] = "skip: not MZ"
                report.append(entry)
                continue
            if b"UPX!" in data[:4096] or b"UPX!" in data:
                entry["status"] = "skip: UPX packed"
                report.append(entry)
                continue
            found = find_coff(data)
            if not found:
                entry["status"] = "skip: no COFF header"
                report.append(entry)
                continue
            coff_off, nsect, optsz = found
            secs = sections(data, coff_off, nsect, optsz)
            entry["coff_off"] = coff_off
            entry["sections"] = [(s["name"], s["paddr"], s["vaddr"], s["rawsize"], s["rawptr"]) for s in secs]
            data_sec = next((s for s in secs if s["name"] == ".data"), None)
            text_sec = next((s for s in secs if s["name"] == ".text"), None)
            is_djp = b"djp" in data[coff_off:coff_off + 4096] or b"LZO" in data[coff_off:coff_off + 4096]
            if is_djp and data_sec and text_sec and text_sec["rawsize"] < 0x4000:
                start = coff_off + data_sec["rawptr"]
                blob = data[start:start + data_sec["rawsize"]]
                try:
                    out, used = lzo1x_decompress(blob)
                    entry["status"] = "djp-unpacked"
                    entry["out_size"] = len(out)
                    payload = out
                except Exception as exc:  # noqa: BLE001
                    entry["status"] = "djp FAILED: %s" % exc
                    report.append(entry)
                    continue
            else:
                payload = data[coff_off:]
                entry["status"] = "plain-coff"
                entry["out_size"] = len(payload)
            odir = os.path.join(OUT, version)
            os.makedirs(odir, exist_ok=True)
            dest = os.path.join(odir, os.path.splitext(fn)[0] + ".coff")
            with open(dest, "wb") as fh:
                fh.write(payload)
            entry["out"] = dest
            report.append(entry)
    with open("/workspace/unpacked/report.json", "w") as fh:
        json.dump(report, fh, indent=1)
    for e in report:
        print("%-12s %-12s %-16s out=%s" % (e["version"], e["file"], e["status"], e.get("out_size", "-")))


if __name__ == "__main__":
    main()
