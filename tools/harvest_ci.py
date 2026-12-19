#!/usr/bin/env python3
"""harvest_ci.py - download the artefacts of a CI sweep run and merge the drafts.

The CI matrix (boolforge/megadaemon, .github/workflows/ags-sweep.yml) runs one
runner per (version, shard) and uploads the drafts as an artefact. This script
downloads every artefact of a run, unpacks it under
work/parasite/ci/<version>-<shard>/ and reports how many drafts each shard
produced.

The token comes from the environment (GH_TOKEN), from the file given with
--token-file, or from a curl config with --curl-config (the read-only token of
this session). No value is ever printed.

usage:
  python3 tools/harvest_ci.py --run 50489181243 --curl-config /workspace/.secrets/gh_ro.conf
"""
import argparse
import io
import json
import os
import subprocess
import sys
import zipfile

REPO = 'boolforge/megadaemon'
API = 'https://api.github.com'


def api(path, token, raw=False, cfg=None):
    cmd = ['curl', '-sS', '-L', '--max-time', '180']
    if cfg:
        cmd += ['--config', cfg]
    else:
        cmd += ['-H', 'Authorization: token ' + token,
                '-H', 'Accept: application/vnd.github+json',
                '-H', 'User-Agent: ags2-parasite']
    cmd.append(API + path)
    out = subprocess.run(cmd, capture_output=True)
    data = out.stdout
    if raw:
        return data
    return json.loads(data.decode())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--run', required=True, help='the workflow run id')
    ap.add_argument('--dest', default=os.path.join(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))), 'work', 'parasite', 'ci'))
    ap.add_argument('--token-file', default='')
    ap.add_argument('--curl-config', default='')
    ap.add_argument('--token-env', default='GH_TOKEN')
    a = ap.parse_args()

    token = os.environ.get(a.token_env, '')
    if not token and a.token_file:
        with open(a.token_file) as fh:
            token = fh.read().strip()
    if not token and not a.curl_config:
        print('no token and no curl config', file=sys.stderr)
        return 2

    run = api('/repos/%s/actions/runs/%s' % (REPO, a.run), token, cfg=a.curl_config)
    print('run %s %s %s' % (a.run, run['status'], run['conclusion']))
    arts = api('/repos/%s/actions/runs/%s/artifacts' % (REPO, a.run), token,
               cfg=a.curl_config)['artifacts']
    total = 0
    for art in arts:
        name = art['name']
        dest = os.path.join(a.dest, name)
        os.makedirs(dest, exist_ok=True)
        blob = api('/repos/%s/actions/artifacts/%s/zip' % (REPO, art['id']), token,
                   raw=True, cfg=a.curl_config)
        with zipfile.ZipFile(io.BytesIO(blob)) as z:
            z.extractall(dest)
        cf = [f for f in os.listdir(dest) if f.endswith('.c')]
        total += len(cf)
        print('%-22s %6d B  %2d drafts' % (name, art['size_in_bytes'], len(cf)))
    print('total %d drafts in %s' % (total, a.dest))
    return 0


if __name__ == '__main__':
    sys.exit(main())
