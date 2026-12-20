#!/usr/bin/env python3
"""gate_draft.py - the ONLY entry point of a draft into src/.

  python3 tools/lanes/gate_draft.py --version 2.06 --dirs work/lanes/L/drafts/x --only-names a,b --json out.json

Gate = DJGPP compile (one DOSBox at a time, ~32 s per ac.cpp) + EXACT normalized
instruction match against the original ac.coff. 2.06 and 2.07 reuse the existing
accept_loop.py / sweep206.py / sweep207.py; nothing is reimplemented here.

2.20 / 2.50: BLOCKED (2.20: SCOM3/AGSScript not reconstructed -> does not build;
2.50: build not verified). The gate returns 'blocked' and lands NOTHING.
"""
import argparse, json, os, sys

REPO = '/workspace/ags2_decomp'
TOOLS = '/workspace/tools'
OUT = {'2.06': dict(src=REPO + '/ags206/src', tree='/workspace/doswork/acc206', build=None),
       '2.07': dict(src=REPO + '/ags207/src', tree='/workspace/doswork/ags207', build='/workspace/doswork/run_sw207.py')}


def gate_accept_loop(ver, dirs, names, json_out):
    sys.path.insert(0, TOOLS)
    sys.path.insert(0, REPO + '/tools')
    import accept_loop as A
    cfg = OUT[ver]
    D = '/workspace/doswork/ags%s' % ('206' if ver == '2.06' else '207')
    if ver == '2.07':
        import sweep207 as S207
        A.S = S207
        A.DENAME = 'ags207'
    A.REPO_SRC = cfg['src']
    A.ACC_TREE = cfg['tree']
    A.ACC_SRC = os.path.join(A.ACC_TREE, 'src')
    A.BUILD_SRC = A.ACC_SRC
    if ver == '2.07':
        import subprocess
        def run_make(target='ac.o', timeout=600):
            import time
            t0 = time.time()
            r = subprocess.run([sys.executable, cfg['build']], capture_output=True, text=True, timeout=timeout)
            log = (r.stdout or '') + (r.stderr or '')
            ok = ('error' not in log.lower().split('\n')[0:0]) and ('Error' not in log) and ('done_marker=True' in log)
            return ok, log, time.time() - t0
        A.run_make = run_make
    argv = ['gate_draft', '--dirs'] + list(dirs)
    if names:
        argv += ['--only-names', ','.join(names)]
    if json_out:
        argv += ['--json', json_out]
    old = sys.argv
    sys.argv = argv
    try:
        A.main()
    finally:
        sys.argv = old


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--version', required=True)
    ap.add_argument('--dirs', nargs='+', required=True)
    ap.add_argument('--only-names', default='')
    ap.add_argument('--json', default=None)
    a = ap.parse_args()
    names = [n for n in a.only_names.split(',') if n]
    if a.version in OUT:
        gate_accept_loop(a.version, a.dirs, names, a.json)
        return 0
    reason = ('2.20 does not build (SCOM3/AGSScript layer not reconstructed)' if a.version == '2.20'
              else '2.50 build not verified')
    doc = {'version': a.version, 'status': 'blocked', 'reason': reason,
           'landed': [], 'note': 'gate refused: nothing enters src/ without compile + exact normalized match'}
    if a.json:
        json.dump(doc, open(a.json, 'w'), indent=1)
    print('GATE %s: BLOCKED - %s' % (a.version, reason))
    return 3


if __name__ == '__main__':
    sys.exit(main())
