#!/usr/bin/env python3
"""Crawl a PUBLIC Google Drive folder tree via the embeddedfolderview listing.

Usage: drive_crawl.py <folder_id> [max_depth]
Prints a tree and writes <folder_id>.tree.json next to the cwd.
"""
import html
import json
import re
import sys
import urllib.request

UA = "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120 Safari/537.36"


def fetch(folder_id):
    url = "https://drive.google.com/embeddedfolderview?id=%s#list" % folder_id
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=60) as r:
        return r.read().decode("utf-8", "replace")


ENTRY_RE = re.compile(
    r'<div class="flip-entry" id="entry-([^"]+)".*?'
    r'<a href="([^"]+)".*?'
    r'<div class="flip-entry-title">(.*?)</div>',
    re.S,
)


def parse(page):
    out = []
    for entry_id, href, title in ENTRY_RE.findall(page):
        title = html.unescape(re.sub(r"<[^>]+>", "", title)).strip()
        kind = "folder" if "/drive/folders/" in href else "file"
        fid = entry_id
        out.append({"id": fid, "kind": kind, "title": title, "href": href})
    return out


def crawl(folder_id, depth, max_depth, seen):
    if folder_id in seen or depth > max_depth:
        return []
    seen.add(folder_id)
    try:
        page = fetch(folder_id)
    except Exception as exc:  # noqa: BLE001
        return [{"id": folder_id, "kind": "error", "title": "ERROR %s" % exc, "href": ""}]
    items = parse(page)
    for it in items:
        if it["kind"] == "folder":
            it["children"] = crawl(it["id"], depth + 1, max_depth, seen)
    return items


def render(items, indent=0):
    lines = []
    for it in items:
        mark = "/" if it["kind"] == "folder" else " "
        lines.append("%s%s%s  [%s]" % ("  " * indent, it["title"], mark, it["id"]))
        if it.get("children"):
            lines.extend(render(it["children"], indent + 1))
    return lines


def main():
    root = sys.argv[1]
    max_depth = int(sys.argv[2]) if len(sys.argv) > 2 else 2
    tree = crawl(root, 0, max_depth, set())
    with open("%s.tree.json" % root, "w") as fh:
        json.dump(tree, fh, indent=1)
    print("\n".join(render(tree)))


if __name__ == "__main__":
    main()
