#!/usr/bin/env python3
"""build_queue.py - build the MISMATCHING-ONLY work queue (one job per function).

  python3 tools/lanes/build_queue.py [--repo /workspace] [--out research/work_queue.json]

Inputs (already on disk, fetched from boolforge/ags2_decomp pre250; never regenerated here):
  research/targets_206.json                        16 mismatching 2.06 functions
  research/targets_207.json                        24 mismatching 2.07 functions
  work/parasite/2.20/ac_symbols_resolved.txt      full symbol list, 0 matched
  work/parasite/2.50/ac_symbols_resolved.txt      full symbol list, 0 matched

Every job carries the resolved-callee context file so the drafter prompt is built
from the SAME resolved names the gate expects. A job is one function; batches of 12
(a build is ~32 s of ac.cpp, so 12-16 drafts per build).

NOT in the queue: the 281 matched 2.06 functions and the 230 matched 2.07 functions.
"""
import argparse, json, os

VERS = [
    ('2.06', 'research/targets_206.json', None, 'mismatch'),
    ('2.07', 'research/targets_207.json', None, 'mismatch'),
    ('2.20', None, 'work/parasite/2.20/ac_symbols_resolved.txt', 'unmatched'),
    ('2.50', None, 'work/parasite/2.50/ac_symbols_resolved.txt', 'unmatched'),
]
# per-version resolved-callee context and gate state (measured 2026-12-19)
CTX = {
    '2.06': {'symbols': 'ags206/orig/ac_symbols_resolved.txt', 'externals': 'work/parasite/2.06/externals_report.json', 'gate': 'ok'},
    '2.07': {'symbols': 'work/parasite/2.07/ac_symbols_resolved.txt', 'externals': 'work/parasite/2.07/externals_report.json', 'gate': 'ok'},
    '2.20': {'symbols': 'work/parasite/2.20/ac_symbols_resolved.txt', 'externals': 'work/parasite/2.20/externals_report.json', 'gate': 'blocked: 2.20 does not build (SCOM3/AGSScript layer not reconstructed)'},
    '2.50': {'symbols': 'work/parasite/2.50/ac_symbols_resolved.txt', 'externals': 'work/parasite/2.50/externals_report.json', 'gate': 'unverified: 2.50 build not verified'},
}
BATCH = 12


def read_targets(path):
    d = json.load(open(path))
    return [(t['name'], int(t['start']), int(t['end'])) for t in d['targets']]


def read_symbols(path):
    out = []
    for line in open(path):
        line = line.strip()
        if not line or ';' not in line:
            continue
        p = line.split(';')
        try:
            out.append((p[0], int(p[1]), int(p[2])))
        except (ValueError, IndexError):
            continue
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--repo', default='/workspace')
    ap.add_argument('--out', default=None)
    ap.add_argument('--batch', type=int, default=BATCH)
    a = ap.parse_args()
    repo = a.repo
    jobs = []
    for ver, tgt, sym, reason in VERS:
        if tgt:
            fns = read_targets(os.path.join(repo, tgt))
        else:
            fns = read_symbols(os.path.join(repo, sym))
        seen = set()
        for name, st, en in fns:
            if name in seen:
                continue
            seen.add(name)
            jobs.append({
                'id': '%s:%s' % (ver, name),
                'version': ver,
                'name': name,
                'start': st,
                'end': en,
                'reason': reason,
                'context': CTX[ver],
                'gate': CTX[ver]['gate'],
            })
    bs = max(1, a.batch)
    n = 0
    per_ver = {}
    for i, j in enumerate(jobs):
        j['batch'] = i // bs
        n = j['batch'] + 1
        per_ver[j['version']] = per_ver.get(j['version'], 0) + 1
    out = a.out or os.path.join(repo, 'research', 'work_queue.json')
    doc = {
        'generated': '2026-12-19',
        'rule': 'MISMATCHING/UNMATCHED functions only; one job per function; gate = DJGPP compile + exact normalized instruction match',
        'batch_size': bs,
        'batches': n,
        'jobs': len(jobs),
        'per_version': per_ver,
        'first_batch_hint': 'a build is ~32 s per ac.cpp: 12-16 drafts per build',
        'queue': jobs,
    }
    with open(out, 'w') as fh:
        json.dump(doc, fh, indent=1)
    print('wrote %s: %d jobs (%s) in %d batches of %d' % (
        out, len(jobs), ', '.join('%s=%d' % kv for kv in sorted(per_ver.items())), n, bs))


if __name__ == '__main__':
    main()
