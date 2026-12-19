#!/usr/bin/env python3
"""Transfer function symbols between two AGS engine builds.

Both binaries are disassembled with objdump and every instruction is
normalised so that layout differences do not defeat matching:
  * an address inside .text      -> T   (code reference, layout dependent)
  * an address outside .text     -> G   (global in .data/.bss)
  * immediates below 0x1000      -> kept verbatim

Base functions (name;start;end) are located in the target as a contiguous run
of normalised instructions.  Unmatched base functions are then searched again
with a prefix probe to find where they moved, and scored by similarity so that
"modified" functions can be paired with their new counterpart.

Usage:
  symtransfer.py <base.coff> <base_symbols.txt> <target.coff> <out_symbols.txt> [report.json]
"""
import difflib
import json
import re
import subprocess
import sys
from collections import defaultdict


def sections(path):
    out = subprocess.run(["objdump", "-h", path], capture_output=True, text=True).stdout
    res = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            res[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
    return res


INSTR_RE = re.compile(r"^\s*([0-9a-f]+):\s+(.*)$")
HEX_RE = re.compile(r"\b(0x)?([0-9a-f]{2,8})\b")


def disassemble(path):
    cmd = ["objdump", "-d", "--no-show-raw-insn", "--disassembler-options=intel", path]
    out = subprocess.run(cmd, capture_output=True, text=True).stdout
    ins = []
    for line in out.splitlines():
        m = INSTR_RE.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        text = re.sub(r"<[^>]*>", "", m.group(2))
        text = re.sub(r"\s+", " ", text).strip()
        if text:
            ins.append((addr, text))
    return ins


def normalise(text, text_vma, text_size):
    def repl(m):
        raw = m.group(2)
        try:
            val = int(raw, 16)
        except ValueError:
            return m.group(0)
        if len(raw) < 4 and not m.group(1):
            return m.group(0)
        if val < 0x1000:
            return m.group(0)
        if text_vma <= val < text_vma + text_size:
            return "T"
        return "G"
    return HEX_RE.sub(repl, text)


def disassemble_range(path, start, end):
    """Disassemble exactly one function range (like diff_symbol.sh does)."""
    cmd = ["objdump", "-d", "--no-show-raw-insn", "--disassembler-options=intel",
           "--start-address=%d" % start, "--stop-address=%d" % (end + 1), path]
    out = subprocess.run(cmd, capture_output=True, text=True).stdout
    ins = []
    for line in out.splitlines():
        m = INSTR_RE.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        text = re.sub(r"<[^>]*>", "", m.group(2))
        text = re.sub(r"\s+", " ", text).strip()
        if text:
            ins.append((addr, text))
    return ins


def build_stream(path):
    secs = sections(path)
    tsize, tvma, _ = secs[".text"]
    ins = disassemble(path)
    return [(a, normalise(t, tvma, tsize)) for a, t in ins], tvma, tsize


def main():
    base_path, sym_path, tgt_path, out_path = sys.argv[1:5]
    report_path = sys.argv[5] if len(sys.argv) > 5 else None

    base_stream, _btvma, _btsz = build_stream(base_path)
    tgt_stream, _ttvma, _ttsz = build_stream(tgt_path)
    base_index = {a: i for i, (a, _n) in enumerate(base_stream)}
    tgt_norms = [n for _a, n in tgt_stream]

    pair_index = defaultdict(list)
    for i in range(len(tgt_norms) - 1):
        pair_index[(tgt_norms[i], tgt_norms[i + 1])].append(i)

    symbols = []
    for line in open(sym_path):
        line = line.strip()
        if line and ";" in line:
            name, s, e = line.split(";")[:3]
            symbols.append((name, int(s), int(e)))

    results = []
    transferred = []
    for name, start, end in symbols:
        if start in base_index:
            i = base_index[start]
            seq = []
            while i < len(base_stream) and base_stream[i][0] <= end:
                seq.append(base_stream[i][1])
                i += 1
        else:
            rng = disassemble_range(base_path, start, end)
            seq = [normalise(t, _btvma, _btsz) for _a, t in rng]
        if not seq:
            results.append(dict(name=name, start=start, end=end, status="empty"))
            continue

        key = (seq[0], seq[1]) if len(seq) > 1 else (seq[0], None)
        cands = [p for p in pair_index.get(key, []) if tgt_norms[p:p + len(seq)] == seq]
        if len(cands) == 1:
            p = cands[0]
            new_start = tgt_stream[p][0]
            new_end = tgt_stream[p + len(seq) - 1][0]
            transferred.append((name, new_start, new_end))
            results.append(dict(name=name, start=start, end=end, status="exact",
                                new_start=new_start, new_end=new_end, ninsn=len(seq)))
            continue
        if len(cands) > 1:
            p = cands[0]
            new_start = tgt_stream[p][0]
            new_end = tgt_stream[p + len(seq) - 1][0]
            transferred.append((name, new_start, new_end))
            results.append(dict(name=name, start=start, end=end, status="exact-ambiguous",
                                new_start=new_start, new_end=new_end, ninsn=len(seq),
                                candidates=len(cands)))
            continue

        # modified: probe with a short prefix to find where it moved
        probe = seq[:min(6, len(seq))]
        pkey = (probe[0], probe[1]) if len(probe) > 1 else (probe[0], None)
        best = None
        for p in pair_index.get(pkey, [])[:400]:
            window = tgt_norms[p:p + len(seq)]
            ratio = difflib.SequenceMatcher(None, seq, window).ratio()
            if best is None or ratio > best[0]:
                best = (ratio, p)
        if best and best[0] >= 0.55:
            ratio, p = best
            new_start = tgt_stream[p][0]
            new_end = tgt_stream[min(p + len(seq), len(tgt_stream)) - 1][0]
            results.append(dict(name=name, start=start, end=end, status="modified",
                                new_start=new_start, new_end=new_end, ninsn=len(seq),
                                similarity=round(ratio, 3)))
        else:
            results.append(dict(name=name, start=start, end=end, status="changed",
                                ninsn=len(seq),
                                best_similarity=round(best[0], 3) if best else None))

    with open(out_path, "w") as fh:
        for name, s, e in transferred:
            fh.write("%s;%d;%d\n" % (name, s, e))

    dist = defaultdict(int)
    for r in results:
        dist[r["status"]] += 1
    print("base symbols: %d" % len(symbols))
    for k in sorted(dist):
        print("   %-16s %d" % (k, dist[k]))
    print("transferred (exact+ambiguous): %d" % len(transferred))
    mods = [r for r in results if r["status"] == "modified"]
    if mods:
        print("modified functions (first 25):")
        for r in mods[:25]:
            print("   %-28s 0x%x -> 0x%x  sim=%.2f  (%d insns)"
                  % (r["name"], r["start"], r["new_start"], r["similarity"], r["ninsn"]))
    chg = [r for r in results if r["status"] == "changed"]
    if chg:
        print("unmatched (first 25):")
        for r in chg[:25]:
            print("   %-28s 0x%x (%d insns) best_sim=%s"
                  % (r["name"], r["start"], r["ninsn"], r.get("best_similarity")))
    if report_path:
        with open(report_path, "w") as fh:
            json.dump(results, fh, indent=1)


if __name__ == "__main__":
    main()
