#!/usr/bin/env python3
"""Fetch whole folders from the public 'ags-engines' Drive tree (any file type).

    python3 fetch_folders.py <folder> [<folder> ...]

Parses /workspace/drive_tree.txt (name + id per line) and downloads every file of
the named folders into /workspace/dl/extra/<folder>/. Idempotent.
"""
import os, re, sys, urllib.request

UA = 'Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120 Safari/537.36'
TREE = '/workspace/drive_tree.txt'
OUT = '/workspace/dl/extra'

def download(fid, dest):
    if os.path.exists(dest) and os.path.getsize(dest) > 0:
        return 'skip'
    urls = ['https://drive.google.com/uc?export=download&id=%s' % fid,
            'https://drive.usercontent.google.com/download?id=%s&export=download&confirm=t' % fid]
    last = None
    for url in urls:
        try:
            req = urllib.request.Request(url, headers={'User-Agent': UA})
            with urllib.request.urlopen(req, timeout=180) as r:
                data = r.read()
            if data[:15].lower().startswith(b'<!doctype html') or b'accounts.google.com' in data[:400]:
                last = 'html-login'
                continue
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with open(dest, 'wb') as fh:
                fh.write(data)
            return 'ok %d' % len(data)
        except Exception as e:
            last = type(e).__name__ + ': ' + str(e)[:60]
    return 'FAIL ' + str(last)

def main():
    want = set(sys.argv[1:])
    folders, cur = {}, None
    for line in open(TREE):
        line = line.rstrip('\n')
        m = re.match(r'^([^ ].*?)/\s+\[([^\]]+)\]', line)
        if m:
            cur = m.group(1)
            folders[cur] = {'id': m.group(2), 'files': []}
            continue
        m = re.match(r'^\s+(\S.*?)\s+\[([^\]]+)\]', line)
        if m and cur:
            folders[cur]['files'].append((m.group(1), m.group(2)))
    for name in sorted(want):
        d = folders.get(name)
        if not d:
            print('ABSENT', name); continue
        ok = fail = skip = 0
        for fn, fid in d['files']:
            safe = re.sub(r'[^A-Za-z0-9._-]', '_', fn)
            r = download(fid, os.path.join(OUT, name, safe))
            if r.startswith('ok'): ok += 1
            elif r == 'skip': skip += 1
            else:
                fail += 1
                print('  ', name, fn, r)
        print('%-32s ok=%d skip=%d fail=%d' % (name, ok, skip, fail))

if __name__ == '__main__':
    main()
