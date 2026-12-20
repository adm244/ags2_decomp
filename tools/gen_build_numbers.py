#!/usr/bin/env python3
"""Generate research/build_numbers.json, research/build_numbers.md and the
per-tree orig/BUILD.md files from the binaries we hold.

    python3 tools/gen_build_numbers.py            # measure, write JSON + MD + BUILD.md
    python3 tools/gen_build_numbers.py --check    # verify the committed files

The build numbers and compile dates are measured by tools/measure_builds.py:
they are read out of the binaries themselves ("ACI version X.YY.ZZZ" and
"Compiled on <date> at <time>"), never from a file or directory name.

The release label of each measured build is a separate fact: it comes from the
published AGS release history (the VERSION and sub-release headers of the
official CHANGES.TXT files, catalogued in research/version_deltas.md, and the
dated announcements recorded in research/version_history.md). A build whose
number matches no published release is labelled "patch build" and is never
given a release name.
"""

from __future__ import annotations

import argparse
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import measure_builds as MB  # noqa: E402

NOT_MEASURED = "\u2014 (not measured)"

# Measured build -> (release label, kind). The label is the published release
# the build belongs to; the kind is "base release", "sub-release" or
# "patch build". A build with no published release name is a patch build.
RELEASE = {
    "2.00.028": ("2.00", "base release"),
    "2.01.031": ("2.01", "base release"),
    "2.02.035": ("2.02", "base release"),
    "2.03.039": ("2.03", "base release"),
    "2.04.042": ("2.04", "base release"),
    "2.05.046": ("2.05 SR-2", "sub-release"),
    "2.06.053": ("2.06", "base release"),
    "2.06.054": ("2.06 SR-1", "sub-release"),
    "2.07.064": ("2.07", "base release"),
    "2.07.069": ("2.07 SR-2", "sub-release"),
    "2.07.070": ("2.07 SR-3", "sub-release"),
    "2.07.073": ("2.07 SR-4", "sub-release"),
    "2.10.087": ("2.10", "base release"),
    "2.10.088": ("2.10", "base release"),
    "2.11.089": ("2.11", "base release"),
    "2.11.090": ("2.11 SR-2", "sub-release"),
    "2.12.097": ("2.12", "base release"),
    "2.14.110": ("2.14", "base release"),
    "2.14.115": ("2.14 SR-3", "sub-release"),
    "2.14.118": ("2.14 SR-4", "sub-release (candidate)"),
    "2.14.119": ("2.14 SR-5", "sub-release"),
    "2.15.124": ("2.15", "base release"),
    "2.15.130": ("2.15 SR-2", "sub-release"),
    "2.15.132": ("2.15 SR-3", "sub-release"),
    "2.20.154": ("2.20", "base release"),
    "2.21.158": ("2.21 line", "patch build"),
    "2.21.162": ("2.21 line", "patch build"),
    "2.21.167": ("2.21 line", "patch build"),
    "2.21.168": ("2.21", "base release"),
    "2.22.171": ("2.22 line", "patch build"),
    "2.22.174": ("2.22 line", "patch build"),
    "2.22.181": ("2.22", "base release"),
    "2.30.216": ("2.30 line", "patch build"),
    "2.30.221": ("2.30", "base release"),
    "2.30.225": ("2.30 line", "patch build"),
    "2.30.226": ("2.30 line", "patch build"),
    "2.31.246": ("2.31", "base release"),
    "2.40.261": ("2.4 line", "patch build"),
    "2.40.265": ("2.4 line", "patch build"),
    "2.40.282": ("2.4 line", "patch build"),
    "2.40.291": ("2.4 line", "patch build"),
    "2.40.297": ("2.4 line", "patch build"),
    "2.40.299": ("2.4 line", "patch build"),
    "2.40.311": ("2.4", "base release"),
    "2.40.317": ("2.4 line", "patch build"),
    "2.40.320": ("2.4 line", "patch build"),
    "2.40.321": ("2.4a", "sub-release"),
    "2.40.325": ("2.4b", "sub-release"),
    "2.41.332": ("2.4x line", "patch build"),
    "2.41.350": ("2.4x line", "patch build"),
    "2.50.385": ("2.5 line", "patch build"),
    "2.50.388": ("2.5 line", "patch build"),
    "2.50.390": ("2.5", "base release"),
    "2.50.395": ("2.5b", "sub-release"),
    "2.51.440": ("2.51a", "sub-release"),
    "2.52.455": ("2.52", "base release"),
    "2.53.466": ("2.53", "base release (candidate)"),
    "2.54.498": ("2.54 line", "patch build"),
    "2.54.513": ("2.54 line", "patch build"),
    "2.54.522": ("2.54", "base release"),
    "2.55.560": ("2.55", "base release"),
    "2.56.627": ("2.56d", "sub-release"),
    "2.60.694": ("2.6", "base release"),
    "2.61.747": ("2.61", "base release"),
    "2.62.772": ("2.62", "base release"),
    "2.70.845": ("2.7 line", "patch build"),
    "2.70.864": ("2.7", "base release"),
    "2.71.872": ("2.7x line", "patch build"),
    "2.71.894": ("2.71", "base release"),
    "2.72.915": ("2.72 line", "patch build"),
    "2.72.920": ("2.72", "base release"),
    "3.00.1000": ("AGS 3.0.0", "base release"),
    "3.01.1018": ("AGS 3.0.1", "base release"),
    "3.12.1074": ("AGS 3.1.2 SP1", "base release"),
    "3.20.1110": ("AGS 3.2.0", "base release"),
    "3.21.1115": ("AGS 3.2.1", "base release"),
}

# Notes that belong to a measured build, not to a file.
KIND_NOTE = {
    "2.14.118": "compiled 2001-02-08, one day after the published 2.14 SR-4 date "
    "(2001-02-07): a date match, not a string in the binary",
    "2.53.466": "compiled 2002-12-17; the published 2.53 changelog is dated January "
    "2003, so the base release attribution is a candidate, not a measurement",
    "2.51.440": "engine build of the ags_251a package; the editor build in the same "
    "package reports 2.51.290",
    "2.56.627": "archive name ags_256d.zip; the changelog lists 2.56a and 2.56b only",
    "2.10.087": "the Win32 demo engine shipped inside the 2.10 base package",
    "2.10.088": "the DOS engine of the 2.10 base package",
    "2.06.053": "the Win32 demo engine shipped inside the 2.06 base package",
}

# Version label -> the directory that holds the binaries of that version, taken
# from tools/status_report.py so that the label and the directory never drift
# apart. The label is the name we publish; the build number is what the
# binary says.
import status_report as SR  # noqa: E402

BIN_DIR = {label: bindir for label, bindir, _tree in SR.VERSIONS}
LABEL_BY_BIN_DIR = {v: k for k, v in BIN_DIR.items()}

# Repo tree -> the version label we publish for it.
TREE_LABEL = {
    "ags200": "2.00", "ags201": "2.01", "ags202": "2.02", "ags203": "2.03",
    "ags204": "2.04", "ags205": "2.05", "ags206": "2.06", "ags207": "2.07",
    "ags210": "2.10", "ags211": "2.11", "ags212": "2.12", "ags214": "2.14",
    "ags215": "2.15", "ags220": "2.20", "ags221": "2.21", "ags222": "2.22",
    "ags230": "2.30", "ags231": "2.31", "ags240": "2.40", "ags250": "2.50",
    "ags251": "2.51", "ags252": "2.52", "ags254": "2.54", "ags255": "2.55",
    "ags256": "2.56", "ags261": "2.61", "ags262": "2.62", "ags270": "2.70",
    "ags271": "2.71", "ags272": "2.72",
}

# The image every tree is anchored to, taken from orig/ac_symbols_report.json.
# Trees whose orig/ holds the image itself use their own copy.
TREE_IMAGE = {
    "ags200": "ags200/orig/ac.coff", "ags201": "ags201/orig/ac.coff",
    "ags202": "ags202/orig/ac.coff", "ags203": "ags203/orig/ac.coff",
    "ags204": "ags204/orig/ac.coff", "ags205": "ags205/orig/ac.coff",
    "ags206": "ags206/orig/ac.coff", "ags207": "ags207/orig/ac.coff",
    "ags210": "ags210/orig/ac.coff", "ags211": "ags211/orig/ac.coff",
    "ags212": "ags212/orig/ac.coff", "ags214": "unpacked/ags-214-sr5/acdos.coff",
    "ags215": "unpacked/ags-215-sr3/acdos.coff", "ags220": "ags220/orig/ac.coff",
    "ags221": "ags221/orig/ac.coff", "ags222": "ags222/orig/ac.coff",
    "ags230": "unpacked/ags-23/acdos.coff", "ags231": "unpacked/ags-231/acdos.coff",
    "ags240": "unpacked/ags-24b/acdos.coff", "ags250": "ags250/orig/ac.coff",
    "ags251": "unpacked/ags-251a/acdos.coff", "ags252": "unpacked/ags-252/acdos.coff",
    "ags254": "unpacked/ags-254/acdos.coff", "ags255": "unpacked/ags-255/acwin.exe",
    "ags256": "unpacked/ags-256d/acdos.coff", "ags261": "unpacked/ags-261/acdos.coff",
    "ags262": "unpacked/ags-262/acdos.coff", "ags270": "unpacked/ags-27/acwin.exe",
    "ags271": "unpacked/ags-271/acwin.exe", "ags272": "bin/ags-272/acwin.exe",
}

DEFAULT_ROOTS = [
    "/workspace/bin",
    "/workspace/unpacked",
    "/workspace/unpacked_pe",
    os.path.join(ROOT, "recovered"),
    os.path.join(ROOT, "ags*", "orig"),
]


def rel(path):
    """Path as it is written in the report: repo-relative or absolute."""
    if path.startswith(ROOT + os.sep):
        return path[len(ROOT) + 1 :].replace(os.sep, "/")
    return path


def group_of(path):
    if path.startswith("/workspace/bin/"):
        return "bin"
    if path.startswith("/workspace/unpacked_pe/"):
        return "unpacked_pe"
    if path.startswith("/workspace/unpacked/"):
        return "unpacked"
    if rel(path).startswith("recovered/"):
        return "recovered"
    return "orig"


def dir_of(path):
    if path.startswith("/workspace/unpacked_pe/"):
        return os.path.basename(path).split("__")[0]
    return os.path.basename(os.path.dirname(path))


def file_of(path):
    if path.startswith("/workspace/unpacked_pe/"):
        return os.path.basename(path).split("__", 1)[1]
    return os.path.basename(path)


def label_for(path, build):
    group = group_of(path)
    if group in ("bin", "unpacked", "unpacked_pe"):
        return LABEL_BY_BIN_DIR.get(dir_of(path))
    if group == "recovered":
        if build:
            return ".".join(build.split(".")[:2])
        return None
    return TREE_LABEL.get(rel(path).split("/")[0])


def collect(roots):
    files = []
    for pattern in roots:
        for root in sorted(glob.glob(pattern)):
            if not os.path.exists(root):
                continue
            for dirpath, dirnames, filenames in os.walk(root):
                dirnames[:] = sorted(d for d in dirnames if d != ".git")
                for fn in sorted(filenames):
                    full = os.path.join(dirpath, fn)
                    if fn.lower().endswith((".exe", ".coff")):
                        files.append(full)
    records = []
    for path in files:
        rec = MB.measure(path)
        if "error" in rec:
            continue
        build = rec["build"]
        release, kind = RELEASE.get(build, (None, None))
        records.append({
            "path": path,
            "group": group_of(path),
            "directory": dir_of(path),
            "file": file_of(path),
            "version_label": label_for(path, build),
            "build": build,
            "compiled": rec["compiled"][0] if rec["compiled"] else None,
            "release": release,
            "kind": kind,
            "bytes": rec["bytes"],
            "sha256": rec["sha256"],
            "container": rec["container"],
            "pe_timestamp": rec["pe_timestamp"],
            "note": rec.get("note"),
        })
    records.sort(key=lambda r: (r["group"], r["directory"], r["file"]))
    return records


def version_summary(records):
    """One row per published version label: the builds we hold for it."""
    out = {}
    for r in records:
        if not r["version_label"] or not r["build"]:
            continue
        out.setdefault(r["version_label"], {}).setdefault(r["build"], r)
    return out


def render_md(data):
    records = data["binaries"]
    lines = []
    add = lines.append
    add("# Measured build numbers of every AGS engine binary we hold")
    add("")
    add("Date: %s (UTC). Generated by `tools/gen_build_numbers.py` from"
        % data["generated"])
    add("`tools/measure_builds.py`; the machine-readable data is")
    add("`research/build_numbers.json`.")
    add("")
    add("Method: every build number in this document was read out of the binary")
    add("itself, from the `ACI version X.YY.ZZZ` string of the image, and never")
    add("from a file name or a directory name. The compile date is the")
    add("`Compiled on <date> at <time>` string of the same image. The three")
    add("container shapes are handled by the measuring tool: DJP-wrapped")
    add("DJGPP-COFF DOS engines (LZO1X-unpacked before reading), plain DJGPP-COFF")
    add("images, and Win32 PE images (UPX-unpacked before reading when the packed")
    add("image hides the strings). The release label of a build is a separate")
    add("fact and comes from the published AGS release history, not from the")
    add("binary.")
    add("")
    add("The version directory names are kept as they are: the target lists, the")
    add("sweeps and the CI job depend on them. What each directory really holds")
    add("is stated in section 1 and recorded in the `orig/BUILD.md` file of every")
    add("tree.")
    add("")
    add("## 1. The version directories, and what they really hold")
    add("")
    add("| directory | source | published label | measured build | release | kind |")
    add("|---|---|---|---|---|---|")
    summary = data["versions"]
    for label in sorted(summary, key=lambda s: [int(x) for x in re.findall(r"[0-9]+", s)]):
        builds = summary[label]
        for build in sorted(builds):
            r = builds[build]
            add(
                "| %s | %s | %s | %s | %s | %s |"
                % (
                    r["directory"],
                    r["group"],
                    label,
                    build,
                    r["release"] or NOT_MEASURED,
                    r["kind"] or NOT_MEASURED,
                )
            )
    add("")
    add("A version directory can hold more than one build (the Win32 and the DOS")
    add("engine of the same package carry different build numbers) and the")
    add("`recovered/` trees hold one directory per build.")
    add("")
    add("## 2. Every binary, one row each")
    add("")
    groups = [
        ("bin", "2.1 The archive images (`/workspace/bin/<dir>/`)"),
        ("unpacked", "2.2 The unpacked DOS images (`/workspace/unpacked/<dir>/`)"),
        ("unpacked_pe", "2.3 The unpacked Win32 images (`/workspace/unpacked_pe/`)"),
        ("orig", "2.4 The engine copies of the trees of this repository "
                 "(`<tree>/orig/`)"),
        ("recovered", "2.5 The recovered builds (`recovered/<build>/`)"),
    ]
    for group, title in groups:
        rows = [r for r in records if r["group"] == group]
        if not rows:
            continue
        add("### " + title)
        add("")
        add(
            "| directory | file | measured build | compile date | release | kind "
            "| sha256 | notes |"
        )
        add("|---|---|---|---|---|---|---|---|")
        for r in rows:
            notes = r["note"] or ""
            if r["build"] in KIND_NOTE:
                notes = (notes + "; " if notes else "") + KIND_NOTE[r["build"]]
            if not r["compiled"] and r["pe_timestamp"]:
                notes = (
                    (notes + "; " if notes else "")
                    + "no \"Compiled on\" string in the image; PE linker timestamp "
                    + r["pe_timestamp"]
                )
            add(
                "| %s | %s | %s | %s | %s | %s | `%s` | %s |"
                % (
                    r["directory"],
                    r["file"],
                    r["build"] or NOT_MEASURED,
                    r["compiled"] or NOT_MEASURED,
                    r["release"] or NOT_MEASURED,
                    r["kind"] or NOT_MEASURED,
                    r["sha256"],
                    notes.replace("|", "/"),
                )
            )
        add("")
    add("## 3. What the measurements correct")
    add("")
    for line in data["corrections"]:
        add("- " + line)
    add("")
    return "\n".join(lines) + "\n"


def build_md(tree, data):
    """The orig/BUILD.md of one tree: what image the tree is anchored to."""
    label = TREE_LABEL[tree]
    image = TREE_IMAGE[tree]
    row = data["by_path"].get(image)
    own = [
        r
        for r in data["binaries"]
        if r["group"] == "orig" and rel(r["path"]).startswith(tree + "/")
    ]
    lines = []
    add = lines.append
    add("# " + tree + ": the build this tree is anchored to")
    add("")
    add("Measured, not named. The directory name is the version line we publish")
    add("(%s); the build number below was read out of the image itself." % label)
    add("")
    if row:
        add("- measured build: **%s**"
            % (row["build"] if row["build"] else NOT_MEASURED))
        add("- release: **%s** (%s)"
            % (row["release"] or NOT_MEASURED, row["kind"] or NOT_MEASURED))
        add("- compile date: %s" % (row["compiled"] or NOT_MEASURED))
        add("- image: `%s`" % image)
        add("- sha256: `%s`" % row["sha256"])
        add("- bytes: %d" % row["bytes"])
        if row["build"] in KIND_NOTE:
            add("- note: %s" % KIND_NOTE[row["build"]])
    else:
        add("- measured build: **%s**" % NOT_MEASURED)
        add("- image: `%s`" % image)
    add("")
    if own:
        add("The engine copies kept in this directory:")
        add("")
        add("| file | measured build | compile date | sha256 |")
        add("|---|---|---|---|")
        for r in own:
            add(
                "| %s | %s | %s | `%s` |"
                % (
                    r["file"],
                    r["build"] or NOT_MEASURED,
                    r["compiled"] or NOT_MEASURED,
                    r["sha256"],
                )
            )
        add("")
    else:
        add("This directory holds no engine binary; the symbols were taken from")
        add("the image named above.")
        add("")
    add("The full measurement is `research/build_numbers.md`; the")
    add("machine-readable data is `research/build_numbers.json`.")
    add("")
    return "\n".join(lines) + "\n"


CORRECTIONS = [
    "`bin/ags-205` holds build 2.05.046 (compiled 2000-02-17): that is **2.05 SR-2**, "
    "not the 2.05 base release. The base 2.05 (2000-02-13) is not in the collection.",
    "`bin/ags-206` holds build 2.06.054 (compiled 2000-03-09): that is **2.06 SR-1**. "
    "The base 2.06 is held only as the Win32 demo engine "
    "`recovered/2.06.053/ACWIN.EXE` (build 2.06.053, compiled 2000-03-07).",
    "`bin/ags-207` holds build 2.07.073 (compiled 2000-05-19): that is **2.07 SR-4**. "
    "The base 2.07 is build 2.07.064, held as `recovered/2.07.064/ac.exe`.",
    "`bin/ags-211` holds build 2.11.089 (compiled 2000-07-23): that is the **2.11 "
    "base** release. The sub-release 2.11 SR-2 is build 2.11.090, held as "
    "`recovered/2.11.090/ac.exe`.",
    "`bin/ags-214-sr5` holds build 2.14.119 (2.14 SR-5) and `bin/ags-215-sr3` "
    "holds build 2.15.132 (2.15 SR-3); the trees `ags214` and `ags215` are "
    "anchored to those two images, not to the base releases of their lines.",
    "`bin/ags-24b` holds build 2.40.325 (2.4b), `bin/ags-256d` holds build "
    "2.56.627 (2.56d) and `bin/ags-251a` holds build 2.51.440 (2.51a): the label "
    "of a directory is not always a base release.",
    "`bin/ags-25` holds build 2.50.390, the **2.5 base** release; 2.50.395 "
    "(`recovered/2.50.395/isn.exe`) is 2.5b.",
    "The trees `ags250`..`ags272` are anchored to the 2.50 base engine, to 2.51a, "
    "2.52, 2.54, 2.55, 2.56d, 2.61, 2.62, 2.7, 2.71 and 2.72 respectively.",
]


def main(argv=None):
    ap = argparse.ArgumentParser(description="generate the build number report")
    ap.add_argument("--roots", nargs="*", default=DEFAULT_ROOTS)
    ap.add_argument("--json", default=os.path.join(ROOT, "research", "build_numbers.json"))
    ap.add_argument("--md", default=os.path.join(ROOT, "research", "build_numbers.md"))
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args(argv)

    records = collect(args.roots)
    by_path = {}
    for r in records:
        by_path[r["path"]] = r
        by_path.setdefault(rel(r["path"]), r)
        # also keyed by the path inside /workspace, so that the tree images
        # ("unpacked/ags-214-sr5/acdos.coff", "bin/ags-272/acwin.exe") resolve
        for prefix in ("/workspace/", ROOT + "/"):
            if r["path"].startswith(prefix):
                by_path.setdefault(r["path"][len(prefix):], r)
    data = {
        "generated": "2026-12-20",
        "tool": "tools/gen_build_numbers.py",
        "roots": list(args.roots),
        "corrections": CORRECTIONS,
        "binaries": records,
    }
    summary = version_summary(records)
    data["versions"] = {
        label: {
            b: {
                "directory": r["directory"],
                "group": r["group"],
                "release": r["release"],
                "kind": r["kind"],
            }
            for b, r in builds.items()
        }
        for label, builds in summary.items()
    }
    data["by_path"] = by_path

    # One record per published version label: the build of the binaries of the
    # directory that the status report shows for that label.
    version_builds = {}
    for label, bindir, _tree in SR.VERSIONS:
        rows = [
            r for r in records
            if r["group"] == "bin" and r["directory"] == bindir
        ]
        if not rows:
            continue
        r = rows[0]
        version_builds[label] = {
            "build": r["build"],
            "release": r["release"],
            "kind": r["kind"],
            "directory": r["directory"],
            "file": r["file"],
            "compiled": r["compiled"],
            "sha256": r["sha256"],
            "bytes": r["bytes"],
            "container": r["container"],
        }
    data["version_builds"] = version_builds

    json_text = json.dumps(
        {k: v for k, v in data.items() if k != "by_path"}, indent=1, sort_keys=True
    ) + "\n"
    md_text = render_md(data)

    if args.check:
        ok = True
        for path, want in ((args.json, json_text), (args.md, md_text)):
            if not os.path.isfile(path):
                print("FAIL: %s is missing" % path)
                ok = False
                continue
            with open(path, encoding="utf-8") as fh:
                got = fh.read()
            if got != want:
                print("FAIL: %s differs from the generated content" % path)
                ok = False
        for tree in sorted(TREE_LABEL):
            path = os.path.join(ROOT, tree, "orig", "BUILD.md")
            want = build_md(tree, data)
            if not os.path.isfile(path):
                print("FAIL: %s is missing" % path)
                ok = False
                continue
            with open(path, encoding="utf-8") as fh:
                got = fh.read()
            if got != want:
                print("FAIL: %s differs from the generated content" % path)
                ok = False
        print("OK" if ok else "FAILED")
        return 0 if ok else 1

    with open(args.json, "w", encoding="utf-8") as fh:
        fh.write(json_text)
    with open(args.md, "w", encoding="utf-8") as fh:
        fh.write(md_text)
    for tree in sorted(TREE_LABEL):
        path = os.path.join(ROOT, tree, "orig", "BUILD.md")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(build_md(tree, data))
    print(
        "wrote %s, %s and %d orig/BUILD.md files (%d binaries)"
        % (
            os.path.relpath(args.json, ROOT),
            os.path.relpath(args.md, ROOT),
            len(TREE_LABEL),
            len(records),
        )
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
