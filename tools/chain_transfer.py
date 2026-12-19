#!/usr/bin/env python3
# Chain symbol transfer across every AGS DOS version, starting from the
# repo's completed 2.05 symbol list.  Produces per-version symbol lists and a
# summary of how much of the previous version survives.
import json
import os
import subprocess
import sys

ROOT = '/workspace'
OUT = os.path.join(ROOT, 'work', 'sym')
os.makedirs(OUT, exist_ok=True)

VERSIONS = ['ags-206', 'ags-207', 'ags-210', 'ags-211', 'ags-212', 'ags-214-sr5',
            'ags-215-sr3', 'ags-22', 'ags-221', 'ags-222', 'ags-23', 'ags-231',
            'ags-24b', 'ags-25', 'ags-251a', 'ags-252', 'ags-254', 'ags-256d',
            'ags-261', 'ags-262']

base_coff = os.path.join(ROOT, 'ags2_decomp/ags205/orig/ac.coff')
base_syms = os.path.join(ROOT, 'ags2_decomp/ags205/orig/ac_symbols.txt')
summary = []

for v in VERSIONS:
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
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools/finalize_symbols.py'), rep, fin],
                   stdout=open(os.path.join(OUT, v + '_final.txt'), 'w'),
                   stderr=subprocess.STDOUT, check=False)
    results = json.load(open(rep))
    counts = {}
    for r in results:
        counts[r['status']] = counts.get(r['status'], 0) + 1
    kept = sum(1 for line in open(fin) if line.strip())
    line = '%-12s base=%-4d kept=%-4d %s' % (v, len(results), kept, counts)
    print(line)
    summary.append(dict(version=v, base_symbols=len(results), kept=kept, counts=counts))
    base_coff = tgt
    base_syms = fin

with open(os.path.join(OUT, 'chain_summary.json'), 'w') as fh:
    json.dump(summary, fh, indent=1)
print('DONE')
