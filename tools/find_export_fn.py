#!/usr/bin/env python3
# Locate the implementation of a script export in an engine image.
#
# setup_script_exports() calls scAdd_External_Symbol(name, fnptr).  The name is
# a string literal in .data and the pointer is pushed as an immediate right
# before the call, so: string offset -> VMA -> code xref -> nearby immediate.
#
# Usage: find_export_fn.py <coff> <ExportName> [context_insns]
import re
import struct
import subprocess
import sys


def sections(path):
    out = subprocess.run(['objdump', '-h', path], capture_output=True, text=True).stdout
    res = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            res[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
    return res


def main():
    path, name = sys.argv[1], sys.argv[2]
    ctx = int(sys.argv[3]) if len(sys.argv) > 3 else 14
    data = open(path, 'rb').read()
    secs = sections(path)
    dsize, dvma, doff = secs['.data']
    tsize, tvma, toff = secs['.text']

    needle = name.encode() + b'\x00'
    i = data.find(needle)
    if i < 0:
        raise SystemExit('string not found: ' + name)
    vma = dvma + (i - doff)
    print('string %s at file 0x%x -> VMA 0x%x' % (name, i, vma))

    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn',
                          '--disassembler-options=intel', path],
                         capture_output=True, text=True).stdout
    lines = [l for l in out.splitlines() if re.match(r'^\s*[0-9a-f]+:', l)]
    pat = re.compile(r'0x%x\b' % vma)
    hits = [k for k, l in enumerate(lines) if pat.search(l)]
    print('xrefs in .text: %d' % len(hits))
    for k in hits[:4]:
        lo = max(0, k - ctx)
        hi = min(len(lines), k + 4)
        print('--- context around xref ---')
        for l in lines[lo:hi]:
            print(l)


if __name__ == '__main__':
    main()
