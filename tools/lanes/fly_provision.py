#!/usr/bin/env python3
"""fly_provision.py - boot a Fly.io worker machine from a Fly API token.

  fly_provision.py --token-file /workspace/secrets_in/fly_token --startup tools/lanes/worker_startup.sh \
      [--env-file /workspace/.pool/worker.env] [--app ags2-worker] [--region iad] [--dry-run]

REST only (no flyctl): api.machines.dev/v1 with 'Authorization: Bearer <token>'.
The token is read from the file in-process: it never appears in argv or in the output.
"""
import argparse, json, os, random, string, sys, urllib.error, urllib.request

API = 'https://api.machines.dev/v1'
RAW = 'https://raw.githubusercontent.com/boolforge/ags2_decomp/pre250/tools/lanes/worker_startup.sh'


def call(method, url, token, body=None):
    h = {'Authorization': 'Bearer ' + token, 'User-Agent': 'ags2-lanes', 'Accept': 'application/json'}
    data = None
    if body is not None:
        data = json.dumps(body).encode()
        h['Content-Type'] = 'application/json'
    r = urllib.request.Request(url, data=data, headers=h, method=method)
    try:
        with urllib.request.urlopen(r, timeout=60) as resp:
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
    print('[fly]', *a, flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--token-file', required=True)
    ap.add_argument('--startup', required=True)
    ap.add_argument('--env-file', default='')
    ap.add_argument('--app', default='')
    ap.add_argument('--region', default='iad')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--out', default='')
    a = ap.parse_args()
    if not os.path.exists(a.token_file):
        log('no fly token at', a.token_file)
        return 2
    token = open(a.token_file).read().strip()
    if not token:
        log('empty fly token')
        return 2
    app = a.app or ('ags2-worker-' + ''.join(random.choice(string.ascii_lowercase + string.digits) for _ in range(6)))
    env = {'WORKER_LANE': 'fly', 'WORKER_REPO': '/workspace/ags2_decomp'}
    if a.env_file and os.path.exists(a.env_file):
        for line in open(a.env_file):
            if '=' in line and not line.startswith('#'):
                k, v = line.strip().split('=', 1)
                env[k] = v
        log('env from', a.env_file, '(values not printed; %d keys)' % len(env))
    if a.dry_run:
        log('DRY RUN: would create app %s in %s and start a machine' % (app, a.region))
        return 0
    st, j = call('POST', API + '/apps', token, {'app_name': app, 'org_slug': 'personal'})
    log('create app %s -> HTTP %s' % (app, st))
    if st not in (200, 201, 409):
        log('app create failed:', str(j)[:200])
        return 3
    cmd = ('bash -c "apt-get update -qq && apt-get install -y -qq git python3 binutils ca-certificates curl unzip >/dev/null; '
           'mkdir -p /workspace && curl -fsSL ' + RAW + ' -o /root/worker_startup.sh && bash /root/worker_startup.sh"')
    body = {'name': 'worker-' + ''.join(random.choice(string.ascii_lowercase) for _ in range(5)),
            'region': a.region,
            'config': {'image': 'debian:bookworm-slim', 'env': env,
                       'init': {'cmd': ['/bin/sh', '-c', cmd]},
                       'guest': {'cpu_kind': 'shared', 'cpus': 1, 'memory_mb': 512},
                       'auto_destroy': True, 'restart': {'policy': 'no'}}}
    st, j = call('POST', API + '/apps/%s/machines' % app, token, body)
    log('create machine -> HTTP %s %s' % (st, str(j.get('id', j))[:80]))
    if st not in (200, 201):
        log('machine create failed:', str(j)[:240])
        return 4
    log('machine %s in %s; watch: https://fly.io/apps/%s/machines' % (j.get('id'), a.region, app))
    if a.out:
        json.dump({'app': app, 'machine': j.get('id'), 'region': a.region}, open(a.out, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main())
