#!/usr/bin/env python3
"""FULL-TREE MATCH SWEEP for AGS 2.06 (branch pre250).

For every symbol in ags206/orig/ac_symbols_resolved.txt (name;start;end, VMA
in ac.coff) compares the compiled function in /workspace/doswork/ags206/src/*.O
against the original ac.coff, using the same extraction / normalization /
padding rules as /workspace/tools/judge.py.

Both sides are disassembled FROM THE FUNCTION START ADDRESS (a linear full
.text disassembly goes out of sync at inline string literals).
Names that exist in several objects (static functions in different files) are
evaluated against EVERY object candidate; the best verdict wins.

Output: summary on stdout, optional --json / --tsv reports.
"""
import argparse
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
import judge as J  # noqa: E402

RESOLVED = '/workspace/ags2_decomp/ags206/orig/ac_symbols_resolved.txt'


def load_resolved():
    out = []
    for line in open(RESOLVED):
        line = line.strip()
        if not line or ';' not in line:
            continue
        p = line.split(';')
        if len(p) < 3:
            continue
        try:
            out.append((p[0], int(p[1]), int(p[2])))
        except ValueError:
            continue
    return out


TVMA, TEND = J.target_text_bounds()

# ---- target side: disassembly from the function start (cached per start) ----
_tgt_cache = {}


def orig_from(start, hint=0):
    """Disassemble the original from start; return (insns, end)."""
    if start in _tgt_cache:
        insns, end = _tgt_cache[start]
        if end is not None:
            return insns, end
    window = max(0x2000, (hint or 0) * 2 + 0x200)
    insns = []
    end = None
    for _ in range(7):
        stop = min(TEND, start + window)
        out = J.run(['objdump', '-d', '--disassembler-options=intel',
                     '--section=.text', '--start-address=%d' % start,
                     '--stop-address=%d' % stop, J.ORIG]).stdout
        insns = J.parse_objdump_insns(out)
        end = J.object_code_end(insns, start)
        if end is None:
            break
        if end < stop - 16 or stop >= TEND:
            break
        window *= 2
    _tgt_cache[start] = (insns, end)
    return insns, end


def extract_target(start, end):
    insns, _ = orig_from(start, end - start)
    sub = [i for i in insns if start <= i['addr'] <= end]
    return [J.make_item(i['addr'], i['bytes'], i['text'],
                        J.normalize_target_text(i['text'])) for i in sub]


# ---- object side: disassembly from the symbol offset (cached) ----
_obj_cache = {}


def extract_object(objpath, off, end):
    key = (objpath, off, end)
    if key not in _obj_cache:
        out = J.run(['objdump', '-dr', '--disassembler-options=intel',
                     '--section=.text', '--start-address=%d' % off,
                     '--stop-address=%d' % end, objpath]).stdout
        insns = J.parse_objdump_insns(out)
        notes = []
        code_end = J.object_code_end(insns, off)
        if code_end is not None:
            dropped = [i for i in insns if i['addr'] >= code_end]
            if dropped:
                notes.append('%d trailing non-code instructions ignored' % len(dropped))
            insns = [i for i in insns if i['addr'] < code_end]
        items = [J.make_item(i['addr'], i['bytes'], i['text'],
                             J.normalize_object_text(i['text'], i, objpath, notes))
                 for i in insns]
        _obj_cache[key] = (items, notes)
    return _obj_cache[key]


def compare_one(name, start, end, cand):
    """Compare against one object candidate. Returns result dict."""
    objpath, sym, sec, off = cand
    res = {'object': os.path.basename(objpath), 'object_symbol': sym,
           'object_offset': off}
    obj_end = J.find_obj_end(objpath, off)
    if obj_end is None:
        obj_end = off + 0x8000
    obj, notes = extract_object(objpath, off, obj_end)
    if notes:
        res['obj_notes'] = notes
    tgt = extract_target(start, end)
    if not tgt:
        res.update(status='error', error='no target instructions')
        return res
    if not obj:
        res.update(status='error', error='no object instructions')
        return res

    t_lead, t_body, t_trail = J.trim_pads(tgt)
    o_lead, o_body, o_trail = J.trim_pads(obj)
    t_strict = J.strip_pads(t_body)
    o_strict = J.strip_pads(o_body)

    res['target_insns'] = len(t_strict)
    res['object_insns'] = len(o_strict)
    res['target_bytes'] = sum(i['nbytes'] for i in tgt)
    res['object_bytes'] = sum(i['nbytes'] for i in obj)
    def _pk(k):
        return k if isinstance(k, str) else ('%s/%dB' % k)
    pad = {
        'target_infn': {_pk(k): v for k, v in J.pad_summary(t_body).items()},
        'object_infn': {_pk(k): v for k, v in J.pad_summary(o_body).items()},
        'target_leading': sum(i['nbytes'] for i in t_lead),
        'object_leading': sum(i['nbytes'] for i in o_lead),
        'target_trailing': sum(i['nbytes'] for i in t_trail),
        'object_trailing': sum(i['nbytes'] for i in o_trail),
    }
    pad['encoding_differs'] = (pad['target_infn'] != pad['object_infn'])

    def pad_gaps(body):
        gaps = {}
        si = 0
        for it in body:
            if it['pad']:
                gaps[si] = gaps.get(si, 0) + it['nbytes']
            else:
                si += 1
        return gaps
    tg, og = pad_gaps(t_body), pad_gaps(o_body)
    pad['gap_layout_same'] = (tg == og)
    res['padding'] = pad

    first_diff = None
    n = min(len(t_strict), len(o_strict))
    for k in range(n):
        if t_strict[k][1]['norm'] != o_strict[k][1]['norm']:
            first_diff = k
            break
    if first_diff is None and len(t_strict) != len(o_strict):
        first_diff = n

    if first_diff is None:
        res['status'] = 'match'
        res['padding_diff'] = (not pad['gap_layout_same']) or pad['encoding_differs']
        return res

    res['status'] = 'mismatch'
    res['first_diff_index'] = first_diff
    if first_diff < len(t_strict) and first_diff < len(o_strict):
        ti = t_strict[first_diff][1]
        oi = o_strict[first_diff][1]
        res['first_diff'] = {
            'target': {'addr': ti['addr'], 'text': ti['text'], 'norm': ti['norm']},
            'object': {'addr': oi['addr'], 'text': oi['text'], 'norm': oi['norm']},
        }
    elif first_diff < len(t_strict):
        ti = t_strict[first_diff][1]
        res['first_diff'] = {'target': {'addr': ti['addr'], 'text': ti['text'], 'norm': ti['norm']},
                             'object': None,
                             'note': 'original has more instructions (%d vs %d)' % (len(t_strict), len(o_strict))}
    else:
        oi = o_strict[first_diff][1]
        res['first_diff'] = {'target': None,
                             'object': {'addr': oi['addr'], 'text': oi['text'], 'norm': oi['norm']},
                             'note': 'built has more instructions (%d vs %d)' % (len(t_strict), len(o_strict))}
    return res


def judge_one(name, start, end):
    res = {'name': name, 'start': start, 'end': end}
    cands = J.find_object_symbol(name)
    if not cands:
        res['status'] = 'not_in_objects'
        return res
    # measure target end by reachability (like judge.py)
    insns, meas = orig_from(start, end - start)
    if meas is not None and meas != end + 1:
        res['table_end'] = end
        res['measured_end'] = meas - 1
        end = meas - 1
    best = None
    tried = []
    for cand in cands:
        r = compare_one(name, start, end, cand)
        tried.append({'object': r.get('object'), 'status': r.get('status')})
        if best is None:
            best = r
        else:
            def rank(x):
                return (0 if x.get('status') == 'match' else 1,
                        x.get('first_diff_index', 10 ** 9),
                        x.get('object', ''))
            if rank(r) < rank(best):
                best = r
        if best.get('status') == 'match':
            break
    res.update(best)
    res['name'] = name
    res['start'] = start
    res['end'] = end
    if len(cands) > 1:
        res['object_candidates'] = tried
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=None)
    ap.add_argument('--tsv', default=None)
    ap.add_argument('--only', default=None)
    ap.add_argument('--quiet', action='store_true')
    args = ap.parse_args()

    syms = load_resolved()
    if args.only:
        syms = [s for s in syms if s[0] == args.only]
    t0 = time.time()
    results = []
    for (name, s, e) in syms:
        try:
            r = judge_one(name, s, e)
        except Exception as ex:
            r = {'name': name, 'start': s, 'end': e, 'status': 'error',
                 'error': '%s: %s' % (type(ex).__name__, ex)}
        results.append(r)
        if not args.quiet and r['status'] != 'match':
            st = r['status']
            if st == 'mismatch':
                fd = r.get('first_diff') or {}
                print('MISMATCH %-28s @%-4s T:%s | O:%s' % (
                    name, r.get('first_diff_index'),
                    ((fd.get('target') or {}).get('text') or '-')[:36],
                    ((fd.get('object') or {}).get('text') or '-')[:36]))
            else:
                print('%-14s %s %s' % (st, name, r.get('error', '')))
    elapsed = time.time() - t0

    from collections import Counter
    cnt = Counter(r['status'] for r in results)
    total = len(results)
    n_match = cnt.get('match', 0)
    insn_t = sum(r.get('target_insns', 0) for r in results if r['status'] in ('match', 'mismatch'))
    insn_m = sum(r.get('target_insns', 0) for r in results if r['status'] == 'match')
    n_eng = cnt.get('match', 0) + cnt.get('mismatch', 0)
    print('')
    print('=== SWEEP RESULT (%d symbols, %.1fs) ===' % (total, elapsed))
    for k in sorted(cnt):
        print('  %-16s %d' % (k, cnt[k]))
    print('  engine functions (in objects): %d' % n_eng)
    print('  functions matched: %d/%d = %.2f%%' % (n_match, n_eng, 100.0 * n_match / n_eng if n_eng else 0))
    if insn_t:
        print('  instructions in matched functions: %d/%d = %.2f%%'
              % (insn_m, insn_t, 100.0 * insn_m / insn_t))

    if args.json:
        json.dump({'generated': time.strftime('%Y-%m-%d %H:%M:%S'),
                   'total': total, 'counts': dict(cnt),
                   'engine_functions': n_eng,
                   'functions_matched': n_match,
                   'insn_total': insn_t, 'insn_matched': insn_m,
                   'results': results}, open(args.json, 'w'), indent=1)
    if args.tsv:
        with open(args.tsv, 'w') as fh:
            fh.write('name\tstatus\ttarget_insns\tobject_insns\tfirst_diff\ttarget_text\tobject_text\tnote\n')
            for r in results:
                fd = r.get('first_diff') or {}
                tt = (fd.get('target') or {}).get('text', '')
                ot = (fd.get('object') or {}).get('text', '')
                note = fd.get('note', '') or r.get('error', '')
                fh.write('%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                    r['name'], r['status'], r.get('target_insns', ''),
                    r.get('object_insns', ''), r.get('first_diff_index', ''),
                    tt.replace('\t', ' '), ot.replace('\t', ' '), note.replace('\t', ' ')))


if __name__ == '__main__':
    main()
