#!/usr/bin/env python3
"""DOSBox-free COFF disassembler and cross-version function auditor.

Uses llvm-objdump on a temporary pruned copy of <version>/orig/ac.coff (via
tools/fix_coff.py logic), never mutating original binaries. Resolves decimal
or 0x-hex symbol VMAs from ac_symbols_resolved.txt / ac_symbols.txt, annotates
direct call targets and .data C-string references, detects duplicate symbol
names, and diffs normalized instruction streams across versions.

Examples:
    python3 tools/disasm_coff.py ags207 SetMusicMasterVolume
    python3 tools/disasm_coff.py ags207 0x12fb0 0x12fec
    python3 tools/disasm_coff.py --duplicates ags207
    python3 tools/disasm_coff.py --diff ags206 ags207 FileReadInt
"""

from __future__ import annotations

import argparse
import difflib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fix_coff import prune_sections

INSN_RE = re.compile(r"^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2}\s+)+\t?(.*)$")
CALL_RE = re.compile(r"\bcall\s+0x([0-9a-f]+)")
IMM_ADDR_RE = re.compile(r"(?:push|,|\[)\s*0x([0-9a-f]{4,7})\b")


def norm_ver(ver: str) -> str:
    s = ver.strip().lower()
    if s.startswith("ags") and s[3:].isdigit():
        return s
    digits = "".join(ch for ch in s if ch.isdigit())
    return "ags" + digits if digits else s


def find_objdump() -> str:
    for cand in ("llvm-objdump", "objdump"):
        path = shutil.which(cand)
        if path:
            return path
    raise SystemExit("error: neither llvm-objdump nor objdump found on PATH")


def make_pruned_copy(src: str, tmpdir: str, tag: str) -> str:
    """Copy orig/ac.coff and prune truncated trailing sections into tmpdir."""
    dst = os.path.join(tmpdir, f"{tag}.coff")
    shutil.copy2(src, dst)
    prune_sections(dst)
    return dst


def load_sections(path: str):
    data = open(path, "rb").read()
    _m, nsecs, _ts, _sym, _nsym, opt_sz, _fl = struct.unpack_from("<HHIIIHH", data, 0)
    secs = []
    sec_off = 20 + opt_sz
    for i in range(nsecs):
        name, vs, va, rsz, rptr = struct.unpack_from("<8sIIII", data, sec_off + i * 40)
        secs.append((name.rstrip(b"\0").decode("ascii", "replace"), va, vs, rptr, rsz))
    return data, secs


def read_cstr(data: bytes, secs, va: int, max_len: int = 72) -> str | None:
    for _name, sva, _svs, rptr, rsz in secs:
        if rptr and sva <= va < sva + rsz:
            off = rptr + (va - sva)
            raw = data[off : off + max_len].split(b"\0", 1)[0]
            if len(raw) >= 2 and all(32 <= b < 127 or b in (9, 10, 13) for b in raw):
                return repr(raw.decode("ascii"))
    return None


def text_bounds(secs) -> tuple[int, int]:
    for name, va, _vs, _rptr, rsz in secs:
        if name == ".text":
            return va, va + rsz
    return 0, 0


def load_symbols(ver: str):
    syms: dict[str, list[tuple[int, int]]] = defaultdict(list)
    by_addr: dict[int, str] = {}
    chosen = None
    for fn in ("ac_symbols_resolved.txt", "ac_symbols.txt"):
        p = os.path.join(ROOT, ver, "orig", fn)
        if os.path.exists(p):
            chosen = p
            break
    if not chosen:
        return syms, by_addr, None
    with open(chosen, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            line = line.strip()
            if not line or line.startswith("#") or line.count(";") < 2:
                continue
            parts = line.split(";")
            name = parts[0].strip()
            try:
                start = int(parts[1], 0)
                end = int(parts[2], 0)
            except ValueError:
                continue
            syms[name].append((start, end))
            by_addr[start] = name
    return syms, by_addr, chosen


def disasm_range(objdump: str, coff: str, data: bytes, secs, by_addr: dict[int, str],
                 start: int, end: int) -> list[str]:
    cmd = [
        objdump, "-d", "-M", "intel",
        f"--start-address={hex(start)}",
        f"--stop-address={hex(end + 1)}",
        coff,
    ]
    out = subprocess.check_output(cmd, text=True, stderr=subprocess.DEVNULL)
    lines = []
    for line in out.splitlines():
        if not re.match(r"^\s+[0-9a-f]+:", line):
            continue
        ann = []
        mc = CALL_RE.search(line)
        if mc:
            tgt = int(mc.group(1), 16)
            if tgt in by_addr:
                ann.append(f"<{by_addr[tgt]}>")
        for mi in IMM_ADDR_RE.finditer(line):
            addr = int(mi.group(1), 16)
            cs = read_cstr(data, secs, addr)
            if cs and cs not in ann:
                ann.append(cs)
        if ann:
            line = f"{line}  ; {' '.join(ann)}"
        lines.append(line)
    return lines


def normalize_insn(line: str, tlo: int, thi: int) -> str:
    # Strip annotations and address/bytes prefix.
    body = line.split(";", 1)[0]
    m = INSN_RE.match(body)
    if not m:
        return body.strip()
    inst = re.sub(r"\s+<[^>]+>", "", m.group(2)).strip()
    inst = re.sub(r"\s+", " ", inst)

    def repl(match: re.Match) -> str:
        val = int(match.group(0), 16)
        if tlo <= val < thi:
            return "T"
        if val >= 0x1000:
            return "G"
        return match.group(0)

    return re.sub(r"0x[0-9a-f]+", repl, inst)


def cmd_duplicates(args: argparse.Namespace) -> int:
    ver = norm_ver(args.version)
    syms, _by_addr, src = load_symbols(ver)
    if not src:
        print(f"error: no symbol file for {ver}", file=sys.stderr)
        return 2
    dups = sorted((name, ranges) for name, ranges in syms.items() if len(ranges) > 1)
    print(f"{os.path.relpath(src, ROOT)}: {len(dups)} duplicate symbol name(s)")
    for name, ranges in dups:
        fmt = ", ".join(f"{hex(s)}..{hex(e)} ({e - s}B)" for s, e in ranges)
        print(f"  {name:28s} ({len(ranges)}x): {fmt}")
    return 0


def cmd_diff(args: argparse.Namespace) -> int:
    v1, v2 = norm_ver(args.ver1), norm_ver(args.ver2)
    sym = args.symbol
    syms1, by1, _ = load_symbols(v1)
    syms2, by2, _ = load_symbols(v2)
    r1 = syms1.get(sym)
    r2 = syms2.get(sym)
    if not r1 or not r2:
        print(f"error: {sym} missing in {v1 if not r1 else v2}", file=sys.stderr)
        return 2
    objdump = find_objdump()
    with tempfile.TemporaryDirectory(prefix="ags_dis_") as tmp:
        c1 = make_pruned_copy(os.path.join(ROOT, v1, "orig", "ac.coff"), tmp, v1)
        c2 = make_pruned_copy(os.path.join(ROOT, v2, "orig", "ac.coff"), tmp, v2)
        d1, s1 = load_sections(c1)
        d2, s2 = load_sections(c2)
        t1 = text_bounds(s1)
        t2 = text_bounds(s2)
        a1 = [normalize_insn(x, *t1) for x in disasm_range(objdump, c1, d1, s1, by1, *r1[0])]
        a2 = [normalize_insn(x, *t2) for x in disasm_range(objdump, c2, d2, s2, by2, *r2[0])]
    if a1 == a2:
        print(f"IDENTICAL (normalized): {sym} ({len(a1)} insns) {v1}={hex(r1[0][0])} {v2}={hex(r2[0][0])}")
        return 0
    for line in difflib.unified_diff(a1, a2, fromfile=f"{v1}:{sym}", tofile=f"{v2}:{sym}", lineterm=""):
        print(line)
    return 1


def cmd_disasm(args: argparse.Namespace) -> int:
    ver = norm_ver(args.version)
    coff_src = os.path.join(ROOT, ver, "orig", "ac.coff")
    if not os.path.exists(coff_src):
        print(f"error: {coff_src} not found", file=sys.stderr)
        return 2
    syms, by_addr, _ = load_symbols(ver)
    if args.target.startswith("0x") or args.target.isdigit():
        if args.end is None:
            print("error: end address required when disassembling by address", file=sys.stderr)
            return 2
        ranges = [(int(args.target, 0), int(args.end, 0))]
        label = f"{hex(ranges[0][0])}..{hex(ranges[0][1])}"
    else:
        ranges = syms.get(args.target)
        if not ranges:
            print(f"error: symbol '{args.target}' not found in {ver}", file=sys.stderr)
            return 2
        label = args.target
    objdump = find_objdump()
    with tempfile.TemporaryDirectory(prefix="ags_dis_") as tmp:
        coff = make_pruned_copy(coff_src, tmp, ver)
        data, secs = load_sections(coff)
        for idx, (s, e) in enumerate(ranges):
            suffix = f" [#{idx}]" if len(ranges) > 1 else ""
            print(f"=== {ver} {label}{suffix} {hex(s)}..{hex(e)} ({e - s}B) ===")
            for line in disasm_range(objdump, coff, data, secs, by_addr, s, e):
                print(line)
    return 0


def main() -> int:
    if len(sys.argv) >= 2 and sys.argv[1] == "--duplicates":
        p = argparse.ArgumentParser()
        p.add_argument("--duplicates", action="store_true")
        p.add_argument("version")
        return cmd_duplicates(p.parse_args())
    if len(sys.argv) >= 2 and sys.argv[1] == "--diff":
        p = argparse.ArgumentParser()
        p.add_argument("--diff", action="store_true")
        p.add_argument("ver1")
        p.add_argument("ver2")
        p.add_argument("symbol")
        return cmd_diff(p.parse_args())
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("version", help="version directory or number (e.g. ags207 or 2.07)")
    p.add_argument("target", help="symbol name or start address (0x... or decimal)")
    p.add_argument("end", nargs="?", help="end address when target is an address")
    return cmd_disasm(p.parse_args())


if __name__ == "__main__":
    raise SystemExit(main())
