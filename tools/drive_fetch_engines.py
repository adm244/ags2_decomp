#!/usr/bin/env python3
"""Download AGS engine executables from the public 'ags-engines' Drive folder.

Reads the tree JSON produced by drive_crawl.py and downloads every engine
executable (ac.exe / acdos.exe / acwin.exe, any case) into
/workspace/bin/<version>/.  Idempotent: existing non-empty files are skipped.
"""
import json
import os
import re
import sys
import urllib.request

UA = "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120 Safari/537.36"
TREE = "/workspace/1XPz3y6YywwNQ1Q0oEDqFJjFlnyWCjDub.tree.json"
OUT = "/workspace/bin"
ENGINE_RE = re.compile(r"^ac(dos|win)?\.exe$", re.I)


def download(fid, dest):
    urls = [
        "https://drive.google.com/uc?export=download&id=%s" % fid,
        "https://drive.usercontent.google.com/download?id=%s&export=download&confirm=t" % fid,
    ]
    last = None
    for url in urls:
        try:
            req = urllib.request.Request(url, headers={"User-Agent": UA})
            with urllib.request.urlopen(req, timeout=120) as r:
                data = r.read()
            if data[:2] == b"MZ" or data[:4] == b"\x7fELF" or len(data) > 10000:
                with open(dest, "wb") as fh:
                    fh.write(data)
                return len(data)
            last = "unexpected payload (%d bytes, starts %r)" % (len(data), data[:16])
        except Exception as exc:  # noqa: BLE001
            last = str(exc)
    raise RuntimeError(last)


def main():
    tree = json.load(open(TREE))
    only = set(sys.argv[1:])
    report = []
    for folder in tree:
        title = folder["title"]
        if not (title.lower().startswith("ags-2") or title.lower().startswith("ac-")):
            continue
        if only and title not in only:
            continue
        for f in folder.get("children", []):
            if f["kind"] != "file" or not ENGINE_RE.match(f["title"]):
                continue
            dest_dir = os.path.join(OUT, title)
            os.makedirs(dest_dir, exist_ok=True)
            dest = os.path.join(dest_dir, f["title"].lower())
            if os.path.exists(dest) and os.path.getsize(dest) > 10000:
                report.append((title, f["title"], "cached", os.path.getsize(dest)))
                continue
            try:
                size = download(f["id"], dest)
                report.append((title, f["title"], "ok", size))
            except Exception as exc:  # noqa: BLE001
                report.append((title, f["title"], "FAIL %s" % exc, 0))
    for r in report:
        print("%-12s %-12s %-8s %d" % r)
    print("total files: %d" % len(report))


if __name__ == "__main__":
    main()
