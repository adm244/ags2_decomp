#!/usr/bin/env python3
# For each export name, find the function pointer registered with it.
# Pattern in setup_script_exports():  push <fnptr> ; push <name string> ; call scAdd_External_Symbol
#
# Usage: export_addrs.py <coff> <name> [<name> ...]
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
    path = sys.argv[1]
    names = sys.argv[2:]
    data = open(path, 'rb').read()
    secs = sections(path)
    dsize, dvma, doff = secs['.data']
    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn',
                          '--disassembler-options=intel', path],
                         capture_output=True, text=True).stdout
    lines = [l for l in out.splitlines() if re.match(r'^\s*[0-9a-f]+:', l)]
    addrs = {}
    for name in names:
        i = data.find(name.encode() + b'\x00')
        if i < 0:
            print('%-24s string not found' % name)
            continue
        vma = dvma + (i - doff)
        pat = re.compile(r'0x%x\b' % vma)
        hits = [k for k, l in enumerate(lines) if pat.search(l)]
        if not hits:
            print('%-24s no xref' % name)
            continue
        k = hits[0]
        # the function pointer is pushed in the instruction(s) just before
        fn = None
        for j in range(k - 1, max(0, k - 4), -1):
            m = re.search(r'push\s+0x([0-9a-f]+)', lines[j])
            if m:
                fn = int(m.group(1), 16)
                break
        addrs[name] = fn
        print('%-24s string@0x%-8x fn=%s' % (name, vma, hex(fn) if fn else '?'))
    with open('/workspace/work/sym/export_addrs_%s.txt' % path.split('/')[-2], 'w') as fh:
        for n, a in addrs.items():
            fh.write('%s %s\n' % (n, hex(a) if a else '?'))


if __name__ == '__main__':
    main()
