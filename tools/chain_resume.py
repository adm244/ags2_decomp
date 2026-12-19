#!/usr/bin/env python3
# Resume the symbol-transfer chain: chain_resume.py <base_coff> <base_syms> <v1> [v2 ...]
import json
import os
import subprocess
import sys

ROOT = '/workspace'
OUT = os.path.join(ROOT, 'work', 'sym')
os.makedirs(OUT, exist_ok=True)

base_coff = sys.argv[1]
base_syms = sys.argv[2]
versions = sys.argv[3:]

for v in versions:
    tgt = os.path.join(ROOT, 'unpacked', v, 'ac.coff')
    if not os.path.exists(tgt):
        tgt = os.path.join(ROOT, 'unpacked', v, 'acdos.coff')
    if not os.path.exists(tgt):
        print('MISSING', v)
        continue
    raw = os.path.join(OUT, v + '_raw.txt')
    rep = os.path.join(OUT, v + '_report.json')
    fin = os.path.join(OUT, v + '_symbols.txt')
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools/symtransfer.py'),
                    base_coff, base_syms, tgt, raw, rep],
                   stdout=open(os.path.join(OUT, v + '_log.txt'), 'w'),
                   stderr=subprocess.STDOUT, check=False)
    if not os.path.exists(rep):
        print('FAILED', v, '- see', os.path.join(OUT, v + '_log.txt'))
        break
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools/finalize_symbols.py'), rep, fin],
                   stdout=open(os.path.join(OUT, v + '_final.txt'), 'w'),
                   stderr=subprocess.STDOUT, check=False)
    results = json.load(open(rep))
    counts = {}
    for r in results:
        counts[r['status']] = counts.get(r['status'], 0) + 1
    kept = sum(1 for line in open(fin) if line.strip())
    print('%-12s base=%-4d kept=%-4d %s' % (v, len(results), kept, counts))
    base_coff = tgt
    base_syms = fin
print('DONE')
