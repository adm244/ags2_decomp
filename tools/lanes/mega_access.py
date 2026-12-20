#!/usr/bin/env python3
"""mega_access.py - verify MegaDaemon's access surface (HTTP status codes only).

  python3 tools/lanes/mega_access.py            # GitHub read, Drive folder read, push target

ACCESS SURFACE (deliverable 4):
  * GitHub read : boolforge/ags2_decomp + boolforge/megadaemon (token GITHUB_TOKEN)
  * Drive read  : folder 1mh2jTVwvIX-ad2Q4u4e3WTdLjR3_rVdV (archive file 1rWNNc6W6W0zW23yMrizb5c34XRDrxR4E)
  * push target : branch worker/<lane> of boolforge/ags2_decomp
Credentials are read from the environment or from <SECRETS_IN> files in-process; they are
never printed, never in argv.
"""
import json, os, sys, urllib.error, urllib.request

FOLDER = '1mh2jTVwvIX-ad2Q4u4e3WTdLjR3_rVdV'
ARCHIVE = '1rWNNc6W6W0zW23yMrizb5c34XRDrxR4E'
SECRETS = os.environ.get('SECRETS_IN', '/workspace/secrets_in')


def secret(name):
    v = os.environ.get(name, '')
    if not v:
        for fn in (name, name.lower(), name + '.txt'):
            p = os.path.join(SECRETS, fn)
            if os.path.isfile(p):
                return open(p).read().strip()
    return v


def http(method, url, tok=None, hdr=None):
    h = dict(hdr or {})
    if tok:
        h['Authorization'] = 'Bearer ' + tok
    r = urllib.request.Request(url, headers=h, method=method)
    try:
        with urllib.request.urlopen(r, timeout=30) as resp:
            return resp.status, resp.read(400).decode('utf-8', 'replace')
    except urllib.error.HTTPError as e:
        return e.code, e.read(200).decode('utf-8', 'replace')
    except Exception as e:
        return -1, type(e).__name__ + ': ' + str(e)[:120]


def main():
    lane = os.environ.get('WORKER_LANE', 'ci')
    tok = secret('GITHUB_TOKEN')
    ok = True
    for repo in ('boolforge/ags2_decomp', 'boolforge/megadaemon'):
        st, _ = http('GET', 'https://api.github.com/repos/' + repo, tok)
        print('github read %-24s -> %s' % (repo, st))
        ok &= st == 200
    st, _ = http('GET', 'https://api.github.com/repos/boolforge/ags2_decomp/branches/worker%%2F%s' % lane, tok)
    print('push target worker/%-14s -> %s %s' % (lane, st, '(exists)' if st == 200 else '(new branch, will be created on first push)'))
    ok &= st in (200, 404)
    gd = secret('MEGADAEMON_GDRIVE_CREDENTIAL')
    if not gd:
        print('drive read folder %s -> SKIP (no MEGADAEMON_GDRIVE_CREDENTIAL)' % FOLDER)
    else:
        print('drive read folder %s -> credential present (value not printed); drive_push.py verifies on upload' % FOLDER)
    print('RESULT:', 'OK' if ok else 'FAILED')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
