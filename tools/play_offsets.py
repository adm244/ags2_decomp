#!/usr/bin/env python3
# Map every play(GameState)-relative access in an AGS engine image.
#
# play is a global object; GCC 2.8.1 emits either
#     mov  eax, dword [0xc24e8+0x10c]        (absolute, offset = addr - play)
# or
#     mov  edx, 0xc24e8 ; mov [eax+edx+0x10c], ecx   (base reg + disp)
# so we harvest (a) absolute addresses inside [play, play+SPAN) and
# (b) displacements from instructions that follow a load of play.
#
# Usage: play_offsets.py <coff> <play_addr> [span]
import collections
import re
import subprocess
import sys


def main():
    path = sys.argv[1]
    play = int(sys.argv[2], 16)
    span = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x400
    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn',
                          '--disassembler-options=intel', path],
                         capture_output=True, text=True).stdout
    abs_hits = collections.Counter()
    base_hits = collections.Counter()
    sites = collections.defaultdict(list)
    loaded = set()
    cur = None
    for line in out.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\s+(.*)$', line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        ins = m.group(2).strip()
        # track registers that were just loaded with play
        mm = re.match(r'mov\s+(\w+),\s*0x([0-9a-f]+)$', ins)
        if mm and int(mm.group(2), 16) == play:
            loaded.add(mm.group(1))
        else:
            for reg in list(loaded):
                if not re.search(r'\b' + reg + r'\b', ins):
                    loaded.discard(reg)
        # (a) absolute addresses in the play window
        for h in re.findall(r'0x([0-9a-f]+)', ins):
            v = int(h, 16)
            if play <= v < play + span:
                off = v - play
                abs_hits[off] += 1
                sites[off].append(addr)
        # (b) base-register + displacement
        if loaded:
            for disp in re.findall(r'\+0x([0-9a-f]+)\]', ins):
                d = int(disp, 16)
                if d < span:
                    base_hits[d] += 1
                    sites[d].append(addr)
    offs = sorted(set(abs_hits) | set(base_hits))
    print('%s  play=0x%x  span=0x%x' % (path, play, span))
    print('offset  abs  base  first-sites')
    for o in offs:
        ss = sites[o][:4]
        print('0x%03x   %-4d %-4d  %s' % (o, abs_hits[o], base_hits[o],
                                         ' '.join('0x%x' % s for s in ss)))


if __name__ == '__main__':
    main()
