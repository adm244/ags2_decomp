#!/usr/bin/env python3
"""Run the parasite over a batch of functions, concurrently, and save drafts.

Usage: parasite_batch.py <coff> <symbols.txt> <outdir> [count] [workers]
"""
import concurrent.futures as cf
import json
import os
import sys
import time

# THE REPO TOOLS MUST WIN over /workspace/tools (TRAPS 48): the stale copy in the workspace
# shadowed the judge of the repository (the shift1 fold was not applied in the local sweeps).
_HERE = os.path.dirname(os.path.abspath(__file__))
for _p in (_HERE, os.path.join(os.path.dirname(_HERE), 'tools')):
    if _p not in sys.path:
        sys.path.insert(0, _p)
if '/workspace/tools' not in sys.path:
    sys.path.append('/workspace/tools')
import parasite


def load_symbols(path):
    out = []
    with open(path) as fh:
        for line in fh:
            p = line.strip().split(';')
            if len(p) != 3:
                continue
            try:
                s, e = int(p[1]), int(p[2])
            except ValueError:
                continue
            if e > s:
                out.append((p[0], s, e))
    return out


def main():
    coff, symfile, outdir = sys.argv[1], sys.argv[2], sys.argv[3]
    count = int(sys.argv[4]) if len(sys.argv) > 4 else 20
    workers = int(sys.argv[5]) if len(sys.argv) > 5 else 8
    os.makedirs(outdir, exist_ok=True)

    syms = load_symbols(symfile)
    syms = [s for s in syms if 16 <= (s[2] - s[1]) <= 1200][:count]
    print('batch: %d functions, %d workers, model=%s'
          % (len(syms), workers, parasite.MODEL))

    t0 = time.time()
    results = []

    def job(item):
        name, s, e = item
        c, dt, code, strs = parasite.draft(coff, name, s, e, parasite.MODEL)
        return name, c, dt, code, len(strs)

    with cf.ThreadPoolExecutor(max_workers=workers) as ex:
        for name, c, dt, code, ns in ex.map(job, syms):
            ok = code == 200 and c
            results.append((name, ok, dt, ns))
            if ok:
                with open(os.path.join(outdir, name + '.c'), 'w') as fh:
                    fh.write(c + '\n')
            print('  %-30s %s http=%s t=%.2fs strings=%d'
                  % (name, 'OK ' if ok else 'ERR', code, dt, ns))

    el = time.time() - t0
    good = sum(1 for r in results if r[1])
    print('\n%d/%d ok in %.1fs wall, %d workers -> %.1f bodies/min'
          % (good, len(results), el, workers, good * 60.0 / max(el, 0.001)))
    lat = sorted(r[2] for r in results)
    if lat:
        print('latency: median %.2fs  worst %.2fs' % (lat[len(lat) // 2], lat[-1]))


if __name__ == '__main__':
    main()
