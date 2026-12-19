#!/usr/bin/env python3
"""actions_dispatch.py - THE FALLBACK LANE: run the worker on GitHub Actions.

  actions_dispatch.py [--repo boolforge/ags2_decomp] [--workflow worker-lane.yml]
                      [--ref pre250] [--lane ci] [--version 2.06] [--max-drafts 40]
                      [--wait 180]

Dispatches workflow_dispatch with the GitHub token from GITHUB_TOKEN (or the pool's
session.env). It reports which repo secrets exist (NAMES only) so the caller knows
whether the drafting stage will have keys, prints the run URL, and NEVER fails the
provisioning: a missing workflow or a refused dispatch is reported with the manual URL.

If the fork has no worker workflow, it falls back to dispatching megadaemon's
'ag-sweep.yml' (which already holds the 24 LLM keys as Actions secrets).
"""
import argparse, json, os, sys, time, urllib.error, urllib.request

API = 'https://api.github.com'


def token():
    t = os.environ.get('GITHUB_TOKEN', '')
    if t:
        return t
    p = '/workspace/.pool/session.env'
    if os.path.exists(p):
        for line in open(p):
            if line.startswith('GITHUB_TOKEN='):
                return line.strip().split('=', 1)[1]
    return ''


def call(method, path, tok, body=None):
    h = {'Authorization': 'Bearer ' + tok, 'User-Agent': 'ags2-lanes-probe',
         'Accept': 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28'}
    data = None
    if body is not None:
        data = json.dumps(body).encode()
        h['Content-Type'] = 'application/json'
    r = urllib.request.Request(API + path, data=data, headers=h, method=method)
    try:
        with urllib.request.urlopen(r, timeout=45) as resp:
            raw = resp.read().decode('utf-8', 'replace')
            return resp.status, (json.loads(raw) if raw.strip() else {})
    except urllib.error.HTTPError as e:
        raw = e.read().decode('utf-8', 'replace')
        try:
            return e.code, json.loads(raw)
        except Exception:
            return e.code, {'_raw': raw[:200]}
    except Exception as e:
        return -1, {'error': type(e).__name__, 'message': str(e)[:160]}


def log(*a):
    print('[actions]', *a, flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--repo', default='boolforge/ags2_decomp')
    ap.add_argument('--workflow', default='worker-lane.yml')
    ap.add_argument('--ref', default='pre250')
    ap.add_argument('--lane', default='ci')
    ap.add_argument('--version', default='2.06')
    ap.add_argument('--max-drafts', default='40')
    ap.add_argument('--wait', type=int, default=0)
    a = ap.parse_args()
    tok = token()
    if not tok:
        log('no GITHUB_TOKEN (env or pool): cannot dispatch; open the Actions page manually:')
        log('   https://github.com/%s/actions' % a.repo)
        return 0

    # NOTE: GET /actions/workflows only lists workflows of the DEFAULT branch; a workflow
    # that exists only on pre250 must be checked with the contents API at that ref.
    st, wf = call('GET', '/repos/%s/contents/.github/workflows/%s?ref=%s' % (a.repo, a.workflow, a.ref), tok)
    repo, workflow, ref = a.repo, a.workflow, a.ref
    inputs = {'lane': a.lane, 'version': a.version, 'max_drafts': a.max_drafts}
    if st != 200:
        log('workflow %s is not on %s@%s (contents API HTTP %s)' % (a.workflow, a.repo, a.ref, st))
        # second choice: the megadaemon drafting pool (it holds the 24 LLM keys)
        st2, wf2 = call('GET', '/repos/boolforge/megadaemon/contents/.github/workflows/ags-sweep.yml?ref=main', tok)
        if st2 == 200:
            repo, workflow, ref = 'boolforge/megadaemon', 'ags-sweep.yml', 'main'
            inputs = {'version': a.version, 'budget': a.max_drafts, 'workers': '4', 'build': 'no'}
            log('falling back to %s / %s @ %s' % (repo, workflow, ref))
        else:
            log('no dispatchable workflow; open https://github.com/%s/actions manually' % a.repo)
            return 0

    st, sec = call('GET', '/repos/%s/actions/secrets' % repo, tok)
    names = [s['name'] for s in sec.get('secrets', [])] if st == 200 and isinstance(sec, dict) else []
    lane_keys = [n for n in names if n in ('MEGADAEMON_LLM_GROQ', 'MEGADAEMON_LLM_COHERE', 'MEGADAEMON_LLM_GEMINI', 'MEGADAEMON_LLM_NVIDIA')]
    log('%s has %d repo secrets; usable drafting keys present: %s' % (repo, len(names), ', '.join(lane_keys) or 'NONE'))
    if not lane_keys:
        log('NOTE: the drafting stage will be SKIPPED on the worker (sweep still runs).')
        log('      to give it keys: repo Settings -> Secrets and variables -> Actions -> New repository secret')
        log('      (names: MEGADAEMON_LLM_GROQ, MEGADAEMON_LLM_COHERE, MEGADAEMON_LLM_GEMINI)')

    st, r = call('POST', '/repos/%s/actions/workflows/%s/dispatches' % (repo, workflow),
                 tok, {'ref': ref, 'inputs': inputs})
    log('dispatch %s@%s -> HTTP %s %s' % (workflow, ref, st, str(r)[:120] if st >= 300 else ''))
    if st != 204:
        log('dispatch refused; open https://github.com/%s/actions manually' % repo)
        return 0
    run_url = 'https://github.com/%s/actions' % repo
    for _ in range(10):
        time.sleep(3)
        st, runs = call('GET', '/repos/%s/actions/runs?event=workflow_dispatch&per_page=5' % repo, tok)
        if st == 200 and runs.get('workflow_runs'):
            run = runs['workflow_runs'][0]
            run_url = run.get('html_url', run_url)
            log('run: %s (status %s)' % (run_url, run.get('status')))
            if a.wait <= 0:
                break
            waited = 0
            while waited < a.wait and run.get('status') != 'completed':
                time.sleep(15)
                waited += 15
                st2, rj = call('GET', '/repos/%s/actions/runs/%s' % (repo, run['id']), tok)
                if st2 == 200:
                    run = rj
            log('final: status=%s conclusion=%s %s' % (run.get('status'), run.get('conclusion'), run_url))
            break
    print('RUN_URL=' + run_url)
    return 0


if __name__ == '__main__':
    sys.exit(main())
