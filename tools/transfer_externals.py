#!/usr/bin/env python3
"""transfer_externals.py - resolve the external calls of a version from the
report of the version it was anchored to.

WHY: the anchored symbol tables of a version are TRANSFERRED from its base
(2.10/2.11/2.12 from 2.07, 2.21/2.22 from 2.20), but the externals report
(the names of the calls that leave the engine: fopen, malloc, ...) is not
transferred: MEASURED, the addresses of the callees move INDEPENDENTLY of
their callers (0 of the 337 external targets of 2.20 land on a target of
2.21), so an address transfer does not work.

WHAT THIS TOOL DOES: it transfers the NAME of every external call by the
SIGNATURE of the callee, exactly like tools/symtransfer.py transfers the
symbols: the body of the callee is read in the base image, it is normalised
the same way (an address inside .text is T, another one is G, the
immediates below 0x1000 are verbatim) and it is searched in the target
image. The same normalisation on both sides makes the layout differences
irrelevant.

Usage:
  transfer_externals.py --base 2.07 --base-report work/parasite/2.07/externals_report.json \
                          --target 2.10 --out work/parasite/2.10/externals_report.json
"""
import argparse
import collections
import difflib
import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, 'tools'))
import symtransfer as ST   # noqa: E402  (the normalisation is the SAME one)

IMAGES = {
    '2.06': 'ags206/orig/ac.coff',
    '2.07': 'ags207/orig/ac.coff',
    '2.10': 'ags210/orig/ac.coff',
    '2.11': 'ags211/orig/ac.coff',
    '2.12': 'ags212/orig/ac.coff',
    '2.20': 'ags220/orig/ac.coff',
    '2.21': 'ags221/orig/ac.coff',
    '2.22': 'ags222/orig/ac.coff',
    '2.50': 'ags250/orig/ac.coff',
}


def body_at(stream, index, limit=40):
    """the normalised body of the function that starts at stream[index]"""
    seq = []
    j = index
    while j < len(stream) and len(seq) < limit:
        seq.append(stream[j][1])
        if stream[j][1].startswith('ret'):
            break
        j += 1
    return seq


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--base', required=True)
    ap.add_argument('--base-report', required=True)
    ap.add_argument('--target', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--min-ratio', type=float, default=0.80)
    ap.add_argument('--min-insns', type=int, default=3)
    a = ap.parse_args()

    base_path = os.path.join(REPO, IMAGES[a.base])
    tgt_path = os.path.join(REPO, IMAGES[a.target])
    base_stream, _bv, _bs = ST.build_stream(base_path)
    tgt_stream, _tv, _ts = ST.build_stream(tgt_path)
    base_index = {addr: i for i, (addr, _n) in enumerate(base_stream)}
    tgt_norms = [n for _addr, n in tgt_stream]

    # the index of the target: the first FOUR normalised instructions
    pair_index = collections.defaultdict(list)
    for i in range(len(tgt_norms) - 3):
        pair_index[(tgt_norms[i], tgt_norms[i + 1], tgt_norms[i + 2], tgt_norms[i + 3])].append(i)

    with open(a.base_report) as fh:
        base_rep = json.load(fh)

    out = []
    stats = collections.Counter()
    for t in base_rep.get('targets', []):
        name = t.get('resolved_name')
        if not name:
            continue
        addr = int(t['target'])
        i = base_index.get(addr)
        if i is None:
            stats['not_in_the_base_image'] += 1
            continue
        seq = body_at(base_stream, i)
        if len(seq) < a.min_insns:
            stats['too_short'] += 1
            continue
        key = tuple(seq[:4])
        cands = pair_index.get(key, [])
        best = None
        best_ratio = 0.0
        for p in cands:
            window = tgt_norms[p:p + len(seq)]
            if len(window) < a.min_insns:
                continue
            ratio = difflib.SequenceMatcher(None, seq, window).ratio()
            if ratio > best_ratio:
                best_ratio = ratio
                best = p
        if best is None or best_ratio < a.min_ratio:
            stats['no_match'] += 1
            continue
        new_addr = tgt_stream[best][0]
        stats['transferred'] += 1
        out.append({
            'target': new_addr,
            'resolved_name': name,
            'confidence': round(best_ratio, 3),
            'status': 'transferred',
            'method': 'the signature of the callee, normalised like symtransfer',
            'base_target': addr,
            'base_version': a.base,
            'base_confidence': t.get('confidence'),
        })

    doc = {
        'version': a.target,
        'base_version': a.base,
        'method': 'the signature of the callee is matched between the base and the '
                  'target image with the normalisation of tools/symtransfer.py '
                  '(the addresses of the callees move independently of their callers, '
                  'so an address transfer does not work: MEASURED, 0 of 337)',
        'stats': dict(stats),
        'targets': out,
    }
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w') as fh:
        json.dump(doc, fh, indent=1)
    print('%s: %d externals transferred from %s (%s)' % (
        a.target, len(out), a.base, dict(stats)))
    names = collections.Counter(x['resolved_name'] for x in out)
    print('   the most frequent:', names.most_common(8))


if __name__ == '__main__':
    main()
