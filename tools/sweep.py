#!/usr/bin/env python3
"""FULL-TREE MATCH SWEEP for any AGS 2.x tree (generic path-only driver).

Generalises tools/sweep207.py: repoints the oracle (tools/judge.py) at
<repo>/<version> and sweeps every symbol of the ANCHORED symbol table
<repo>/<version>/orig/ac_symbols.txt (name;start;end, decimal).

Both sides are disassembled FROM THE FUNCTION START ADDRESS (a linear .text
disassembly desynchronises on data inside .text).

Paths are flags or env vars (see tools/judge.py):
  --repo-root  AGS_REPO_ROOT   --version  AGS_VERSION
  --doswork    AGS_DOSWORK     --toolchain AGS_TOOLCHAIN
  --objects    AGS_OBJECTS

Usage:
  python3 tools/sweep.py --version 2.07 --build \
      --json work/sweep_207.json --tsv work/sweep_207.tsv \
      --targets research/targets_207.json --version-name 2.07
"""
import argparse
import json
import os
import sys
import time

_HERE = os.path.dirname(os.path.abspath(__file__))
for _p in ('/workspace/tools', os.path.join(os.path.dirname(_HERE), 'tools'), _HERE):
    if _p not in sys.path:
        sys.path.insert(0, _p)
import judge as J  # noqa: E402

RESOLVED = None
TVMA = TEND = None
_tgt_cache = {}
_obj_cache = {}


def load_symbols(path=None):
    out = []
    for line in open(path or RESOLVED):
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


def write_targets(path, sw, version_name, all_targets=False, syms=None, note=None):
    """research/targets_<ver>.json in the exact schema of targets_207.json."""
    counts = sw.get('counts', {})
    targets = []
    if all_targets:
        for (name, s, e) in (syms or []):
            targets.append({'name': name, 'start': str(s), 'end': str(e)})
    else:
        for r in sw.get('results', []):
            if r.get('status') != 'mismatch':
                continue
            fd = r.get('first_diff') or {}
            tgt = fd.get('target')
            obj = fd.get('object')
            targets.append({
                'name': r['name'],
                'start': str(r['start']),
                'end': str(r['end']),
                'target_insns': r.get('target_insns'),
                'object_insns': r.get('object_insns'),
                'first_diff': {
                    'target': ({'addr': tgt.get('addr'), 'text': tgt.get('text'), 'norm': tgt.get('norm')}
                               if tgt else None),
                    'object': ({'addr': obj.get('addr'), 'text': obj.get('text'), 'norm': obj.get('norm')}
                               if obj else None),
                },
                'note': '',
            })
    # the functions whose object was NOT built are UNMEASURED. They MUST stay
    # in the list: a target list that silently drops them would tell the
    # drafter that they are fine (policy 2: nobody drafts what already
    # matches - but an unmeasured function is NOT a match).
    for r in sw.get('results', []):
        if r.get('status') not in ('not_in_objects', 'error'):
            continue
        targets.append({
            'name': r['name'],
            'start': str(r['start']),
            'end': str(r['end']),
            'note': 'unmeasured: the object is missing (' + str(r.get('error', ''))[:120] + ')',
        })
    out = {
        'version': version_name,
        'generated_from': sw.get('generated_from', 'sweep'),
        'engine_functions': sw.get('engine_functions', 0),
        'matched': counts.get('match', 0),
        'mismatched': counts.get('mismatch', 0),
        'insn_total': sw.get('insn_total', 0),
        'insn_matched': sw.get('insn_matched', 0),
        'counts': dict(counts),
    }
    if note:
        out['note'] = note
    out['targets'] = targets
    json.dump(out, open(path, 'w'), indent=1)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=None)
    ap.add_argument('--tsv', default=None)
    ap.add_argument('--only', default=None)
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--repo-root', default=None, help='ags2_decomp checkout (env AGS_REPO_ROOT)')
    ap.add_argument('--version', default=None, help='engine tree, e.g. ags207 or 2.07 (env AGS_VERSION)')
    ap.add_argument('--doswork', default=None, help='DOSBox work dir (env AGS_DOSWORK)')
    ap.add_argument('--toolchain', default=None, help='DJGPP 2.8.1 tree (env AGS_TOOLCHAIN)')
    ap.add_argument('--objects', default=None, help='built objects dir (env AGS_OBJECTS)')
    ap.add_argument('--dosbox', default=None, help='DOSBox executable (env AGS_DOSBOX)')
    ap.add_argument('--dos-conf', default=None, help='base dosbox.conf (env AGS_DOS_CONF)')
    ap.add_argument('--symbols', default=None, help='symbol table (default <repo>/<ver>/orig/ac_symbols.txt)')
    ap.add_argument('--build', action='store_true', help='compile the engine before sweeping')
    ap.add_argument('--rebuild', action='store_true', help='delete the objects and compile before sweeping')
    ap.add_argument('--targets', default=None, help='write the mismatch list (research/targets schema)')
    ap.add_argument('--version-name', default=None, help="version string, e.g. 2.07")
    ap.add_argument('--all-targets', action='store_true',
                    help='with --targets: list every symbol as a target (0 matched / no objects)')
    ap.add_argument('--note', default=None, help='with --targets: extra top-level note field')
    args = ap.parse_args()

    J.configure(repo_root=args.repo_root, version=args.version, doswork=args.doswork,
                toolchain=args.toolchain, objects=args.objects,
                dosbox=args.dosbox, dos_conf=args.dos_conf)
    global RESOLVED, TVMA, TEND
    if args.symbols:
        RESOLVED = args.symbols
    else:
        # 2.06 has the anchored + resolved table; later trees only ac_symbols.txt
        _res = os.path.join(J.REPO, J.VER, 'orig', 'ac_symbols_resolved.txt')
        RESOLVED = _res if os.path.exists(_res) else os.path.join(J.REPO, J.VER, 'orig', 'ac_symbols.txt')
    TVMA, TEND = J.target_text_bounds()

    if args.build or args.rebuild:
        ran, log = J.build_engine(force=args.rebuild, verbose=True)
        errs = [l for l in log.splitlines()
                if 'error' in l.lower() or 'undefined reference' in l or 'cannot' in l.lower()]
        print('[build] ran=%s log=%d bytes errors=%d' % (ran, len(log), len(errs)))
        for l in errs[:80]:
            print('[build] ' + l)
        J.clear_caches()
        _obj_cache.clear()

    syms = load_symbols()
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

    if args.targets:
        vname = args.version_name or (J.VER[3:4] + '.' + J.VER[4:6] if len(J.VER) >= 4 else J.VER)
        _gf = 'sweep'
        if args.json:
            try:
                _gf = os.path.relpath(os.path.realpath(args.json),
                                      os.path.realpath(J.REPO))
            except Exception:
                _gf = args.json
        sw = {'generated_from': _gf,
              'counts': dict(cnt), 'engine_functions': n_eng, 'insn_total': insn_t,
              'insn_matched': insn_m, 'results': results}
        out = write_targets(args.targets, sw, vname, all_targets=args.all_targets,
                            syms=syms, note=args.note)
        print('[targets] %s: %d target(s), note=%r' % (args.targets, len(out['targets']), args.note))


if __name__ == '__main__':
    main()
