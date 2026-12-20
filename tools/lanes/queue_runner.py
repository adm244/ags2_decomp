#!/usr/bin/env python3
"""queue_runner.py - consume the MISMATCHING-ONLY work queue, one job per function.

  python3 tools/lanes/queue_runner.py --lane gcp --repo /workspace/ags2_decomp --limit 16
  python3 tools/lanes/queue_runner.py --lane gcp --daemon-loop        # keep consuming

For each batch (12-16 jobs, ~32 s per ac.cpp build):
  1. write the batch as a --targets file the drafter understands
  2. draft with work/parasite/draft_shard.py, resolved-callee context + the three flags
     (raw_addresses, untyped_var_locals, invented_identifiers)
  3. gate = tools/lanes/gate_draft.py (DJGPP compile + exact normalized instruction match)
  4. record every job's verdict in work/lanes/<lane>/queue_state.json; NEVER write src/ here
  5. push the results to worker/<lane> of boolforge/ags2_decomp (explicit paths, fetch+merge, no force)

Credentials are read from the environment only (GITHUB_TOKEN, MEGADAEMON_LLM_*); they
never appear in argv or logs.
"""
import argparse, json, os, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
LANES = ['groq', 'nvidia', 'cohere', 'gemini']


def log(*a):
    print('[queue %s]' % time.strftime('%H:%M:%S', time.gmtime()), *a, flush=True)


def load_queue(repo, path=''):
    for p in (path, os.path.join(repo, 'research', 'work_queue.json'),
              '/workspace/research/work_queue.json'):
        if p and os.path.exists(p):
            return json.load(open(p))
    raise SystemExit('work_queue.json not found (run tools/lanes/build_queue.py)')


def load_state(path):
    if os.path.exists(path):
        try:
            return json.load(open(path))
        except Exception:
            pass
    return {'done': {}, 'batches': {}}


def save_state(path, st):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + '.tmp'
    json.dump(st, open(tmp, 'w'), indent=1)
    os.replace(tmp, path)


def run(cmd, env=None, timeout=1800):
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, timeout=timeout)
    return r.returncode, (r.stdout or '') + (r.stderr or '')


def push(repo, lane):
    tok = os.environ.get('GITHUB_TOKEN', '')
    if not tok:
        log('no GITHUB_TOKEN: results stay local in work/lanes/%s' % lane)
        return
    repo_url = 'https://github.com/boolforge/ags2_decomp.git'
    br = 'worker/%s' % lane
    subprocess.run(['git', 'config', 'user.name', 'ags2-worker'], cwd=repo)
    subprocess.run(['git', 'config', 'user.email', 'worker@boolforge.local'], cwd=repo)
    subprocess.run(['git', 'switch', '-C', br], cwd=repo, capture_output=True)
    subprocess.run(['git', 'add', '--', 'work/lanes/%s' % lane], cwd=repo)
    if subprocess.run(['git', 'diff', '--cached', '--quiet'], cwd=repo).returncode == 0:
        log('nothing new to commit')
        return
    subprocess.run(['git', 'commit', '-m', 'worker(%s): queue batches + gate verdicts' % lane], cwd=repo, capture_output=True)
    subprocess.run(['git', 'fetch', repo_url, br], cwd=repo, capture_output=True)
    subprocess.run(['git', 'merge', 'FETCH_HEAD', '--no-edit'], cwd=repo, capture_output=True)
    helper = "!f() { echo username=x-access-token; echo password=$GITHUB_TOKEN; }; f"
    r = subprocess.run(['git', '-c', 'credential.helper=' + helper, 'push', repo_url, 'HEAD:refs/heads/' + br],
                       cwd=repo, capture_output=True, text=True)
    log('push %s: %s' % (br, 'ok' if r.returncode == 0 else 'failed (non-fatal)'))


def process_batch(a, repo, q, batch_idx, state, state_path):
    jobs = [j for j in q['queue'] if j['batch'] == batch_idx]
    todo = [j for j in jobs if j['id'] not in state['done']]
    if not todo:
        return 0
    ver = todo[0]['version']
    outdir = os.path.join(repo, 'work', 'lanes', a.lane, 'drafts', 'b%d' % batch_idx)
    tfile = os.path.join(outdir, 'targets.json')
    if not a.dry_run:
        os.makedirs(outdir, exist_ok=True)
        json.dump({'version': ver, 'batch': batch_idx,
                   'targets': [{'name': j['name'], 'start': j['start'], 'end': j['end']} for j in todo]},
                  open(tfile, 'w'), indent=1)
    drafter = os.path.join(repo, 'work', 'parasite', 'draft_shard.py')
    lanes = ','.join(l for l in (a.lanes or '').split(',') if l)
    if not lanes:
        lanes = ','.join(l for l in LANES if os.environ.get('MEGADAEMON_LLM_' + l.upper()))
    if not lanes and os.path.exists('/workspace/.pool/credentials.json'):
        import json as _j
        try:
            c = _j.load(open('/workspace/.pool/credentials.json'))
            lanes = ','.join(l for l in LANES if c.get('MEGADAEMON_LLM_' + l.upper()))
        except Exception:
            pass
    if not lanes:
        log('SKIP batch %d: no MEGADAEMON_LLM_* key in the environment' % batch_idx)
        return 0
    if a.dry_run:
        log('DRY batch %d (%s, %d jobs) -> %s lanes=%s' % (batch_idx, ver, len(todo), tfile, lanes))
        return len(todo)
    rc, out = run([sys.executable, drafter, '--version', ver, '--targets', tfile,
                   '--lanes', lanes, '--out', outdir, '--limit', str(len(todo))])
    open(os.path.join(outdir, 'draft.log'), 'w').write(out)
    log('batch %d draft rc=%d: %s' % (batch_idx, rc, out.strip().splitlines()[-1] if out.strip() else ''))
    res_path = os.path.join(outdir, 'results.json')
    results = json.load(open(res_path))['results'] if os.path.exists(res_path) else []
    by_name = {r.get('function'): r for r in results}
    names = [j['name'] for j in todo if os.path.exists(os.path.join(outdir, j['name'] + '.c'))]
    landed = []
    gated = {}
    if names:
        gjson = os.path.join(outdir, 'gate.json')
        rc, gout = run([sys.executable, os.path.join(HERE, 'gate_draft.py'), '--version', ver,
                        '--dirs', outdir, '--only-names', ','.join(names), '--json', gjson])
        open(os.path.join(outdir, 'gate.log'), 'w').write(gout)
        log('batch %d gate rc=%d' % (batch_idx, rc))
        if os.path.exists(gjson):
            g = json.load(open(gjson))
            for r in g.get('results', []):
                gated[r.get('name')] = r.get('status') or g.get('status')
            landed = g.get('landed', [])
    for j in todo:
        r = by_name.get(j['name'], {})
        state['done'][j['id']] = {
            'flags': r.get('flags', []),
            'parse': r.get('parse', 'none'),
            'draft': (j['name'] + '.c') if os.path.exists(os.path.join(outdir, j['name'] + '.c')) else None,
            'gate': gated.get(j['name'], 'not_gated'),
            'landed': (j['name'] + '.c') in [os.path.basename(p) for p in landed],
            'ts': time.strftime('%FT%TZ', time.gmtime()),
        }
    state['batches'][str(batch_idx)] = {'version': ver, 'jobs': len(todo), 'landed': len(landed)}
    save_state(state_path, state)
    push(repo, a.lane)
    return len(todo)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--repo', default='/workspace/ags2_decomp')
    ap.add_argument('--queue', default='')
    ap.add_argument('--lane', default=os.environ.get('WORKER_LANE', 'ci'))
    ap.add_argument('--limit', type=int, default=16, help='max functions drafted per run (12-16)')
    ap.add_argument('--lanes', default='')
    ap.add_argument('--batch', type=int, default=-1)
    ap.add_argument('--daemon-loop', action='store_true')
    ap.add_argument('--sleep', type=int, default=60)
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()
    q = load_queue(a.repo, a.queue)
    state_path = os.path.join(a.repo, 'work', 'lanes', a.lane, 'queue_state.json')
    state = load_state(state_path)
    done = 0
    while True:
        pending = [b for b in range(q['batches'])
                   if (a.batch < 0 or b == a.batch) and any(j['id'] not in state['done'] for j in q['queue'] if j['batch'] == b)]
        if not pending:
            log('queue exhausted (%d/%d jobs done)' % (len(state['done']), q['jobs']))
            return 0
        for b in pending:
            n = process_batch(a, a.repo, q, b, state, state_path)
            done += n
            if a.limit and done >= a.limit:
                log('limit %d reached' % a.limit)
                return 0
        if not a.daemon_loop:
            return 0
        time.sleep(a.sleep)


if __name__ == '__main__':
    sys.exit(main())
