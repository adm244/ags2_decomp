#!/usr/bin/env python3
"""Fetch a folder RECURSIVELY from the public Drive tree.

    python3 fetch_folders_recursive.py <folder>

drive_tree.txt indents by two spaces per level; the first pass treated
subdirectory entries as files and got HTTP 404 for all 29 of them. This walks
the tree properly and downloads every FILE, preserving the directory layout.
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
            return 'ok'
        except Exception as e:
            last = type(e).__name__ + ': ' + str(e)[:50]
    return 'FAIL ' + str(last)

def main():
    root = sys.argv[1]
    stack = {}
    inside = False
    ok = fail = skip = 0
    for line in open(TREE):
        raw = line.rstrip('\n')
        if not raw.strip():
            continue
        indent = len(raw) - len(raw.lstrip(' '))
        depth = indent // 2
        m = re.match(r'^\s*(\S.*?)\s+\[([^\]]+)\]', raw)
        if not m:
            continue
        name, fid = m.group(1), m.group(2)
        isdir = name.endswith('/')
        name = name.rstrip('/')
        if depth == 0:
            inside = (name == root)
            stack[0] = name
            continue
        if not inside:
            continue
        stack[depth] = name
        for k in list(stack):
            if k > depth:
                del stack[k]
        if isdir:
            continue
        parts = [stack[k] for k in sorted(stack) if k <= depth]
        dest = os.path.join(OUT, *parts)
        safe = re.sub(r'[^A-Za-z0-9._-]', '_', name)
        r = download(fid, os.path.join(dest, safe))
        if r == 'ok': ok += 1
        elif r == 'skip': skip += 1
        else:
            fail += 1
            print('  ', '/'.join(parts), r)
    print('%-34s ok=%d skip=%d fail=%d' % (root, ok, skip, fail))

if __name__ == '__main__':
    main()
