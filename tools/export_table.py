#!/usr/bin/env python3
# Extract the script-export name order from an engine binary.
#
# setup_script_exports() registers each name with scAdd_External_Symbol(), and
# the compiler emits those string literals into .data in source order, so the
# order of first occurrence in the image reproduces the export table.
#
# Usage: export_table.py <coff> <out.txt> [--all]
import re
import sys


def main():
    path, out = sys.argv[1], sys.argv[2]
    show_all = '--all' in sys.argv
    data = open(path, 'rb').read()
    hits = []
    for m in re.finditer(rb'[A-Za-z_][A-Za-z0-9_]{2,31}\x00', data):
        name = m.group(0)[:-1].decode('latin1')
        hits.append((m.start(), name))
    hits.sort()
    # keep first occurrence of each name
    seen = set()
    ordered = []
    for off, name in hits:
        if name in seen:
            continue
        seen.add(name)
        ordered.append((off, name))
    with open(out, 'w') as fh:
        for off, name in ordered:
            fh.write('%s\n' % name)
    print('%s: %d candidate names -> %s' % (path, len(ordered), out))


if __name__ == '__main__':
    main()
