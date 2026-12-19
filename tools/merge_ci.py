#!/usr/bin/env python3
"""merge_ci.py - harvest the artefacts of a CI sweep run and merge the drafts.

Downloads the artefacts ags-sweep-<version>-<shard> of one or more runs of
boolforge/megadaemon (the 12-runner matrix) and merges the drafts into
work/parasite/<version>/<shard>/.

POLICY 2 (NOW.md): nobody drafts a function that already matches. The drafts
of 2.07 of the FIRST matrix were made with --all (the workflow looked for a
list under a name that did not exist), so they are filtered: only the
functions of research/targets_<version>.json are kept. The drafts of the
versions without a list are kept as candidates.

usage:
  python3 tools/merge_ci.py --run 50489181243 --run 50487323170 \\
      --curl-config /workspace/.secrets/gh_ro.conf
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
    return data if raw else json.loads(data.decode())


def target_names(repo_root, version):
    """the mismatch list of a version (research/targets_<ver>.json)."""
    for name in ('targets_%s.json' % version, 'targets_%s.json' % version.replace('.', '')):
        p = os.path.join(repo_root, 'research', name)
        if os.path.exists(p):
            d = json.load(open(p))
            ts = d.get('targets', d) if isinstance(d, dict) else d
            return set(t['name'] for t in ts), p
    return None, None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--run', action='append', default=[], help='the workflow run id (repeatable)')
    ap.add_argument('--repo-root', default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    ap.add_argument('--token-file', default='')
    ap.add_argument('--curl-config', default='')
    ap.add_argument('--token-env', default='GH_TOKEN')
    ap.add_argument('--dest-root', default='')
    ap.add_argument('--filter', default='2.07', help='the versions whose drafts are filtered by their list')
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()

    token = os.environ.get(a.token_env, '')
    if not token and a.token_file:
        token = open(a.token_file).read().strip()
    if not token and not a.curl_config:
        print('no token and no curl config', file=sys.stderr)
        return 2

    root = os.path.abspath(a.repo_root)
    dest_root = a.dest_root or os.path.join(root, 'work', 'parasite')
    filt = set(x for x in a.filter.split(',') if x)
    summary = {}
    for run_id in a.run:
        run = api('/repos/%s/actions/runs/%s' % (REPO, run_id), token, cfg=a.curl_config)
        print('run %s %s %s' % (run_id, run['status'], run['conclusion']))
        arts = api('/repos/%s/actions/runs/%s/artifacts' % (REPO, run_id), token, cfg=a.curl_config)['artifacts']
        for art in arts:
            name = art['name']
            if not name.startswith('ags-sweep-'):
                continue
            tail = name[len('ags-sweep-'):]
            if '-' in tail:
                ver, shard = tail.rsplit('-', 1)
            else:
                ver, shard = tail, '0'
            dest = os.path.join(dest_root, ver, shard)
            blob = api('/repos/%s/actions/artifacts/%s/zip' % (REPO, art['id']), token, raw=True, cfg=a.curl_config)
            with zipfile.ZipFile(io.BytesIO(blob)) as z:
                z.extractall('/tmp/merge_ci_tmp')
            keep, drop = 0, 0
            names, listpath = target_names(root, ver)
            if ver in filt and names is not None:
                for f in sorted(os.listdir('/tmp/merge_ci_tmp')):
                    if f.endswith('.c') and f[:-2] not in names:
                        os.remove(os.path.join('/tmp/merge_ci_tmp', f))
                        drop += 1
            if not a.dry_run:
                os.makedirs(dest, exist_ok=True)
                for f in sorted(os.listdir('/tmp/merge_ci_tmp')):
                    src = os.path.join('/tmp/merge_ci_tmp', f)
                    if not os.path.isfile(src):
                        continue
                    shutil_copy(src, os.path.join(dest, f))
                    if f.endswith('.c'):
                        keep += 1
            else:
                keep = len([f for f in os.listdir('/tmp/merge_ci_tmp') if f.endswith('.c')])
            summary.setdefault((ver, shard), [0, 0, 0])
            summary[(ver, shard)][0] += keep
            summary[(ver, shard)][1] += drop
            summary[(ver, shard)][2] += 1
            print('  %-22s -> work/parasite/%s/%s : %d drafts kept, %d dropped%s'
                  % (name, ver, shard, keep, drop,
                     (' (the list is ' + os.path.basename(listpath) + ')' if (ver in filt and names) else '')))
            for f in os.listdir('/tmp/merge_ci_tmp'):
                p = os.path.join('/tmp/merge_ci_tmp', f)
                if os.path.isfile(p):
                    os.remove(p)
    print('')
    print('%-8s %-7s %6s %6s %6s' % ('version', 'shard', 'kept', 'dropped', 'runs'))
    for (ver, shard) in sorted(summary):
        k, d, r = summary[(ver, shard)]
        print('%-8s %-7s %6d %6d %6d' % (ver, shard, k, d, r))
    tot = sum(v[0] for v in summary.values())
    print('TOTAL %d drafts merged' % tot)
    return 0


def shutil_copy(src, dst):
    import shutil
    shutil.copy(src, dst)


if __name__ == '__main__':
    sys.exit(main())
