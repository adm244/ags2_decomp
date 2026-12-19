#!/usr/bin/env python3
"""fetch_objects.py - put the DJGPP .O objects where judge_local.py looks for them.

    fetch_objects.py --artifact engine-objs-ags206 --dest /workspace/doswork/ags206/src
    fetch_objects.py --archive /path/or/url.zip --dest /workspace/doswork/ags206/src

The artifact route uses GITHUB_TOKEN from the environment (header only, never argv)
and the latest successful artifact of that name in boolforge/ags2_decomp.
"""
import argparse, io, json, os, sys, urllib.request, urllib.error, zipfile

REPO = os.environ.get('WORKER_GH_REPO', 'boolforge/ags2_decomp')


def api(url, token):
    req = urllib.request.Request(url, headers={
        'Authorization': 'Bearer ' + token, 'User-Agent': 'ags2-worker',
        'Accept': 'application/vnd.github+json'})
    return urllib.request.urlopen(req, timeout=60)


def put_zip(data, dest):
    os.makedirs(dest, exist_ok=True)
    n = 0
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for name in z.namelist():
            base = os.path.basename(name)
            if not base.lower().endswith('.o'):
                continue
            with open(os.path.join(dest, base), 'wb') as fh:
                fh.write(z.read(name))
            n += 1
    return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--artifact', default='')
    ap.add_argument('--archive', default='')
    ap.add_argument('--dest', required=True)
    a = ap.parse_args()
    if a.archive:
        if a.archive.startswith('https://'):
            with urllib.request.urlopen(a.archive, timeout=120) as r:
                data = r.read()
        else:
            data = open(a.archive, 'rb').read()
        n = put_zip(data, a.dest)
        print('objects written: %d -> %s' % (n, a.dest))
        return 0 if n else 1
    token = os.environ.get('GITHUB_TOKEN', '')
    if not token:
        print('no GITHUB_TOKEN: cannot fetch the artifact')
        return 2
    try:
        with api('https://api.github.com/repos/%s/actions/artifacts?name=%s&per_page=1' % (REPO, a.artifact), token) as r:
            j = json.load(r)
        arts = [x for x in j.get('artifacts', []) if not x.get('expired')]
        if not arts:
            print('no live artifact named %s in %s' % (a.artifact, REPO))
            return 3
        art = arts[0]
        with api(art['archive_download_url'], token) as r:
            data = r.read()
        n = put_zip(data, a.dest)
        print('objects written: %d -> %s (artifact %s)' % (n, a.dest, a.artifact))
        return 0 if n else 1
    except urllib.error.HTTPError as e:
        print('artifact fetch HTTP %d' % e.code)
        return 4
    except Exception as e:
        print('artifact fetch error: %s' % str(e)[:160])
        return 5


if __name__ == '__main__':
    sys.exit(main())
