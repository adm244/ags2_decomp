#!/usr/bin/env python3
"""Builds version_deltas.json / version_deltas.md from hand-authored claim specs.

Every claim carries a verbatim 'quote' taken from the changelog.  The builder
locates that quote inside the relevant archive's CHANGES.TXT and records the
1-based line number, emitting citations of the form <archive>/<DOCS|docs>/CHANGES.TXT:<line>.
If a quote cannot be found the build fails loudly, so no citation can be invented.
"""
import json, os, re, sys

ROOT = "/workspace"
ARC = os.path.join(ROOT, "ref/re-notes/ags-archives")
OUT = os.path.join(ROOT, "research")

sys.path.insert(0, os.path.join(OUT, "spec"))
import spec_a, spec_b, spec_c  # noqa: E402

SPECS = spec_a.SPECS + spec_b.SPECS + spec_c.SPECS


def changelog_path(archive):
    for sub in ("DOCS", "docs", "Docs"):
        p = os.path.join(ARC, archive, sub, "CHANGES.TXT")
        if os.path.exists(p):
            return p, f"{archive}/{sub}/CHANGES.TXT"
    raise FileNotFoundError(archive)


_cache = {}


def lines_of(archive):
    if archive not in _cache:
        p, rel = changelog_path(archive)
        with open(p, "r", encoding="latin-1") as f:
            _cache[archive] = (f.read().split("\n"), rel)
    return _cache[archive]


def cite(archive, quote, block):
    """Find 1-based line of quote inside block=(start,end) inclusive."""
    lines, rel = lines_of(archive)
    s, e = block
    hits = [i + 1 for i in range(s - 1, min(e, len(lines))) if quote in lines[i]]
    if not hits:
        # fall back: report error with context
        raise AssertionError(f"quote not found in {archive} lines {s}-{e}: {quote!r}")
    return {"quote": quote.strip(), "citation": f"{rel}:{hits[0]}"}


def build():
    data = {}
    for sp in SPECS:
        arch = sp["archive"]
        block = sp["block"]
        out = {
            "date": sp["date"],
            "zip": f"ags-archives/{arch}",
            "functions_added": [],
            "functions_modified": [],
            "functions_removed": [],
            "format_changes": [],
            "notes": sp.get("notes", ""),
            "changelog": cite_block_file(arch, block)[0],
            "changelog_entry": cite_block_file(arch, block)[1],
            "changelog_entry_line": block[0],
        }
        for item in sp.get("added", []):
            if isinstance(item, tuple):
                name, quote = item
            else:
                name, quote = item, item
            c = cite(arch, quote, block)
            out["functions_added"].append({"name": name, **c})
        for item in sp.get("modified", []):
            if isinstance(item, tuple):
                name, quote = item
            else:
                name, quote = item, item
            c = cite(arch, quote, block)
            out["functions_modified"].append({"name": name, **c})
        for item in sp.get("removed", []):
            if isinstance(item, tuple):
                name, quote = item
            else:
                name, quote = item, item
            c = cite(arch, quote, block)
            out["functions_removed"].append({"name": name, **c})
        for item in sp.get("format", []):
            change, quote = item
            c = cite(arch, quote, block)
            out["format_changes"].append({"change": change, **c})
        if sp.get("sub_releases"):
            subs = {}
            for name, ssp in sp["sub_releases"].items():
                sarch = ssp.get("archive", arch)
                sblock = ssp["block"]
                sob = {
                    "date": ssp["date"],
                    "functions_added": [],
                    "functions_modified": [],
                    "format_changes": [],
                    "notes": ssp.get("notes", ""),
                }
                for item in ssp.get("added", []):
                    nm, q = item if isinstance(item, tuple) else (item, item)
                    sob["functions_added"].append({"name": nm, **cite(sarch, q, sblock)})
                for item in ssp.get("modified", []):
                    nm, q = item if isinstance(item, tuple) else (item, item)
                    sob["functions_modified"].append({"name": nm, **cite(sarch, q, sblock)})
                for item in ssp.get("removed", []):
                    nm, q = item if isinstance(item, tuple) else (item, item)
                    sob.setdefault("functions_removed", []).append({"name": nm, **cite(sarch, q, sblock)})
                for change, q in ssp.get("format", []):
                    sob["format_changes"].append({"change": change, **cite(sarch, q, sblock)})
                subs[name] = sob
            out["sub_releases"] = subs
        if sp.get("decomp"):
            out["decomp_readme"] = sp["decomp"]
        data[sp["key"]] = out
    return data


def cite_block_file(archive, block):
    lines, rel = lines_of(archive)
    s = block[0]
    return rel, lines[s - 1].strip()


if __name__ == "__main__":
    data = build()
    with open(os.path.join(OUT, "version_deltas.json"), "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print("versions:", len(data))
    print("added:", sum(len(v["functions_added"]) for v in data.values()))
    print("modified:", sum(len(v["functions_modified"]) for v in data.values()))
    print("format:", sum(len(v["format_changes"]) for v in data.values()))
