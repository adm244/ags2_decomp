#!/usr/bin/env python3
"""Generate STATUS_MEASURED.md from the measured JSON files and guard it against drift.

Every number in STATUS_MEASURED.md is read from a measured sweep or target JSON file in
this repository. The tool discovers every JSON file with sweep or target shape,
selects one authoritative source per version (a runner-measured gate file wins
over a local target list, which wins over a local sweep; inside one kind the
newest measurement wins), renders the per-version table, and verifies the
arithmetic identities the data supports.

    python3 tools/status_report.py           # regenerate STATUS_MEASURED.md
    python3 tools/status_report.py --check   # guard STATUS_MEASURED.md and the data

Only files tracked in git drive the table, so the committed document is
reproducible from the committed revision. Untracked scratch files are read and
reported on stdout, never used for a table cell.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STATUS_PATH = os.path.join(ROOT, "STATUS_MEASURED.md")
# The measured build number of every binary we hold. The build number was read
# out of the binary itself (see research/build_numbers.md); the version label of
# a directory is only the name we publish.
BUILD_DATA_PATH = os.path.join(ROOT, "research", "build_numbers.json")
NOT_MEASURED = "\u2014 (not measured)"
DEFAULT_BIN_ROOT = "/workspace/bin"

# label, binary directory under --bin-root, source tree directory in this repo
VERSIONS = (
    ("2.00", "ags-200x", "ags200"),
    ("2.01", "ags-201", "ags201"),
    ("2.02", "ags-202", "ags202"),
    ("2.03", "ags-203", "ags203"),
    ("2.04", "ags-204", "ags204"),
    ("2.05", "ags-205", "ags205"),
    ("2.06", "ags-206", "ags206"),
    ("2.07", "ags-207", "ags207"),
    ("2.10", "ags-210", "ags210"),
    ("2.11", "ags-211", "ags211"),
    ("2.12", "ags-212", "ags212"),
    ("2.14 SR-5", "ags-214-sr5", None),
    ("2.15 SR-3", "ags-215-sr3", None),
    ("2.20", "ags-22", "ags220"),
    ("2.21", "ags-221", "ags221"),
    ("2.22", "ags-222", "ags222"),
    ("2.30", "ags-23", None),
    ("2.31", "ags-231", None),
    ("2.40b", "ags-24b", None),
    ("2.50", "ags-25", "ags250"),
    ("2.51a", "ags-251a", None),
    ("2.52", "ags-252", None),
    ("2.54", "ags-254", None),
    ("2.55", "ags-255", None),
    ("2.56d", "ags-256d", None),
    ("2.61", "ags-261", None),
    ("2.62", "ags-262", None),
    ("2.70", "ags-27", None),
    ("2.71", "ags-271", None),
    ("2.72", "ags-272", None),
)
VERSION_LABELS = tuple(v[0] for v in VERSIONS)
TREE_BY_VERSION = {label: tree for label, _bin, tree in VERSIONS}
BIN_DIR_BY_VERSION = {label: bindir for label, bindir, _tree in VERSIONS}

# work/sweep_baseline.json, work/sweep_final.json and work/sweep_final_verify.json
# carry no "version" field and no version digits in their names. They are the
# 2.06 baseline and closing series: research/targets_206.json declares
# generated_from = work/sweep_baseline.tsv, and sweep_final* holds the 597
# result names of sweep_baseline plus 3 entries (work/README.md lists
# sweep_baseline and sweep_final as one series).
SWEEP_VERSION_ALIASES = {
    "work/sweep_baseline.json": "2.06",
    "work/sweep_final.json": "2.06",
    "work/sweep_final_verify.json": "2.06",
}


# --------------------------------------------------------------------------
# discovery and parsing


def git_tracked():
    """Return the set of tracked repo-relative paths, or None if git is absent."""
    try:
        out = subprocess.run(
            ["git", "ls-files", "-z"], cwd=ROOT, capture_output=True, check=True
        ).stdout
    except Exception:
        return None
    return {p.decode("utf-8") for p in out.split(b"\0") if p}


def load_build_data():
    """Return {version label: measured build record} from the committed data.

    research/build_numbers.json holds one record per binary we hold. The build
    number in it was read out of the binary itself, so the table can state
    which build a row describes instead of implying a base release.
    """
    try:
        with open(BUILD_DATA_PATH, encoding="utf-8") as fh:
            data = json.load(fh)
    except Exception:
        return {}
    builds = data.get("version_builds")
    if not isinstance(builds, dict):
        return {}
    return builds


def classify(data):
    if not isinstance(data, dict):
        return None
    if isinstance(data.get("results"), list) and isinstance(data.get("counts"), dict):
        return "sweep"
    if isinstance(data.get("targets"), list):
        if any(k in data for k in ("engine_functions", "matched", "mismatched")):
            return "targets"
        if isinstance(data.get("counts"), dict):
            return "targets"
        if "version" in data:
            return "auxiliary"
    return None


def version_from_name(name):
    m = re.search(r"(?<!\d)(2\d{2})(?!\d)", name)
    if m:
        label = "2." + m.group(1)[1:]
        if label in VERSION_LABELS:
            return label
    return None


def discover_raw():
    tracked = git_tracked()
    raw = []
    for dirpath, dirnames, filenames in os.walk(ROOT):
        dirnames[:] = sorted(
            d for d in dirnames if d not in (".git", "__pycache__", "node_modules")
        )
        for fn in sorted(filenames):
            if not fn.endswith(".json"):
                continue
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, ROOT).replace(os.sep, "/")
            try:
                with open(full, encoding="utf-8") as fh:
                    data = json.load(fh)
            except Exception:
                continue
            kind = classify(data)
            if kind is None:
                continue
            raw.append(
                {
                    "path": rel,
                    "data": data,
                    "kind": kind,
                    "tracked": True if tracked is None else rel in tracked,
                }
            )
    return raw


def make_sweep(item):
    d = item["data"]
    path = item["path"]
    version = None
    v = d.get("version")
    if isinstance(v, str) and v.strip() in VERSION_LABELS:
        version = v.strip()
    if version is None:
        version = version_from_name(os.path.basename(path))
    if version is None:
        version = SWEEP_VERSION_ALIASES.get(path)

    results = d.get("results") if isinstance(d.get("results"), list) else []
    counts = d.get("counts") if isinstance(d.get("counts"), dict) else {}
    statuses = Counter()
    for row in results:
        if not isinstance(row, dict):
            statuses["?"] += 1
            continue
        status = row.get("status")
        if not status:
            status = "match" if "object" in row else "?"
        statuses[status] += 1

    has_match = "match" in counts
    matched = counts.get("match") if has_match else d.get("functions_matched")
    mismatched = counts.get("mismatch", 0) if has_match else None
    nio = counts.get("not_in_objects", 0) if has_match else None
    non_match = sum(
        1
        for row in results
        if isinstance(row, dict)
        and (row.get("status") or ("match" if "object" in row else "?")) != "match"
    )
    return {
        "path": path,
        "kind": "sweep",
        "tracked": item["tracked"],
        "version": version,
        "gate": False,
        "timestamp": d.get("generated") if isinstance(d.get("generated"), str) else None,
        "provenance": None,
        "provenance_present": False,
        "prov_rec": None,
        "engine": d.get("engine_functions"),
        "matched": matched,
        "mismatched": mismatched,
        "not_in_objects": nio,
        "targets_count": non_match if results else None,
        "targets_scope": "sweep rows not matched" if results else None,
        "insn_matched": d.get("insn_matched"),
        "insn_total": d.get("insn_total"),
        "total": d.get("total"),
        "rows": len(results),
        "array_counts": {
            "match": statuses.get("match", 0),
            "mismatch": statuses.get("mismatch", 0),
            "not_in_objects": statuses.get("not_in_objects", 0),
        },
        "array_unknown": {
            k: c
            for k, c in statuses.items()
            if k not in ("match", "mismatch", "not_in_objects")
        },
        "array_mismatch": None,
        "array_not_in_objects": None,
        "results": results,
        "note": d.get("note"),
    }


def make_target(item, sweeps_by_path, sweeps_by_stem):
    d = item["data"]
    path = item["path"]
    targets = d.get("targets") if isinstance(d.get("targets"), list) else []

    prov_path = None
    prov = None
    gf = d.get("generated_from")
    if isinstance(gf, str) and gf.strip():
        prov_path = gf.strip().replace("\\", "/")
        cand = (
            prov_path
            if prov_path.endswith(".json")
            else os.path.splitext(prov_path)[0] + ".json"
        )
        prov = sweeps_by_path.get(cand) or sweeps_by_stem.get(
            os.path.splitext(cand)[0]
        )

    version = None
    v = d.get("version")
    if isinstance(v, str) and v.strip() in VERSION_LABELS:
        version = v.strip()
    if version is None:
        version = version_from_name(os.path.basename(path))
    if version is None and prov is not None:
        version = prov.get("version")

    counts = d.get("counts") if isinstance(d.get("counts"), dict) else {}
    matched = d.get("matched")
    mismatched = d.get("mismatched")
    nio = counts.get("not_in_objects") if "not_in_objects" in counts else None

    list_mis = [
        t
        for t in targets
        if isinstance(t, dict) and ("first_diff" in t or "object_insns" in t)
    ]
    list_nio = [
        t
        for t in targets
        if isinstance(t, dict) and not ("first_diff" in t or "object_insns" in t)
    ]

    if matched is None and mismatched is None and not counts:
        scope = "auxiliary"
    elif mismatched is None:
        scope = "unknown"
    elif nio is None:
        scope = "mismatch-only" if len(list_nio) == 0 else "unknown"
    elif len(list_mis) == mismatched and len(list_nio) == nio:
        scope = "combined"
    elif len(list_mis) == mismatched and len(list_nio) == 0:
        scope = "mismatch-only"
    else:
        scope = "inconsistent"

    return {
        "path": path,
        "kind": "targets",
        "tracked": item["tracked"],
        "version": version,
        "gate": os.path.basename(path).startswith("targets_gate"),
        "timestamp": (prov.get("timestamp") if prov else None),
        "provenance": prov_path,
        "provenance_present": prov is not None,
        "prov_rec": prov,
        "engine": d.get("engine_functions"),
        "matched": matched,
        "mismatched": mismatched,
        "not_in_objects": nio,
        "targets_count": len(targets),
        "targets_scope": scope,
        "insn_matched": d.get("insn_matched"),
        "insn_total": d.get("insn_total"),
        "total": prov.get("total") if prov else d.get("total"),
        "rows": len(targets),
        "array_counts": None,
        "array_unknown": {},
        "array_mismatch": len(list_mis),
        "array_not_in_objects": len(list_nio),
        "targets": targets,
        "note": d.get("note"),
    }


def discover():
    raw = discover_raw()
    sweeps = [make_sweep(it) for it in raw if it["kind"] == "sweep"]
    sweeps_by_path = {r["path"]: r for r in sweeps}
    sweeps_by_stem = {os.path.splitext(r["path"])[0]: r for r in sweeps}
    others = [
        make_target(it, sweeps_by_path, sweeps_by_stem)
        for it in raw
        if it["kind"] != "sweep"
    ]
    return sweeps + others


# --------------------------------------------------------------------------
# selection, identities, recomputation


def authority_rank(r):
    """Higher tuple = more authoritative source for a table cell."""
    return (
        1 if r["tracked"] else 0,
        1 if r.get("gate") else 0,
        r.get("timestamp") or "",
        1 if r["kind"] == "targets" else 0,
        1 if r["path"].startswith("research/") else 0,
        1 if re.fullmatch(r"research/targets_\d+\.json", r["path"]) else 0,
    )


def num(x):
    return NOT_MEASURED if x is None else str(x)


def fmt_core(r):
    return "engine %s, matched %s, mismatched %s, not-in-objects %s" % (
        num(r.get("engine")),
        num(r.get("matched")),
        num(r.get("mismatched")),
        num(r.get("not_in_objects")),
    )


def core_diffs(a, b):
    out = []
    for key, label in (
        ("engine", "engine"),
        ("matched", "matched"),
        ("mismatched", "mismatched"),
        ("not_in_objects", "not-in-objects"),
    ):
        x, y = a.get(key), b.get(key)
        if x is not None and y is not None and x != y:
            out.append(f"{label} {x} vs {y}")
    return out


def divergence_diffs(chosen, other):
    out = []
    for key, label in (
        ("engine", "engine fns"),
        ("matched", "matched"),
        ("mismatched", "mismatched"),
        ("not_in_objects", "not-in-objects"),
        ("targets_count", "targets"),
        ("insn_matched", "insns matched"),
        ("insn_total", "insns total"),
    ):
        a, b = chosen.get(key), other.get(key)
        if a is not None and b is not None and a != b:
            out.append(f"{label} {a} vs {b}")
    return out


def anchors_for_record(r, by_version):
    if r.get("total") is not None:
        return r["total"], r["path"]
    prov = r.get("prov_rec")
    if prov is not None and prov.get("total") is not None:
        return prov["total"], prov["path"]
    sweeps = [
        x
        for x in by_version.get(r.get("version"), [])
        if x["kind"] == "sweep" and x["tracked"] and x.get("total") is not None
    ]
    if sweeps:
        newest = max(sweeps, key=lambda x: (x.get("timestamp") or "", x["path"]))
        return newest["total"], newest["path"]
    return None, None


def fallback_nio(r):
    """Not-in-objects of a target list, falling back to its generating sweep."""
    if r.get("not_in_objects") is not None:
        return r["not_in_objects"], "this file"
    prov = r.get("prov_rec")
    if prov is not None and prov.get("not_in_objects") is not None:
        return (
            prov["not_in_objects"],
            f"its generated_from sweep {prov['path']}",
        )
    return None, None


def identities(r, anchors_total):
    out = []

    if (
        r.get("engine") is not None
        and r.get("matched") is not None
        and r.get("mismatched") is not None
    ):
        lhs = r["matched"] + r["mismatched"]
        out.append(
            {
                "name": "matched + mismatched = engine functions",
                "left": f'{r["matched"]} + {r["mismatched"]} = {lhs}',
                "right": str(r["engine"]),
                "holds": lhs == r["engine"],
            }
        )
    else:
        out.append(
            {
                "name": "matched + mismatched = engine functions",
                "left": "not checkable",
                "right": num(r.get("engine")),
                "holds": None,
            }
        )

    nio, _nio_src = fallback_nio(r)
    if (
        r.get("matched") is not None
        and r.get("mismatched") is not None
        and nio is not None
        and anchors_total is not None
    ):
        lhs = r["matched"] + r["mismatched"] + nio
        out.append(
            {
                "name": "matched + mismatched + not-in-objects = anchors accounted",
                "left": f'{r["matched"]} + {r["mismatched"]} + {nio} = {lhs}',
                "right": str(anchors_total),
                "holds": lhs == anchors_total,
            }
        )
    else:
        out.append(
            {
                "name": "matched + mismatched + not-in-objects = anchors accounted",
                "left": "not checkable",
                "right": num(anchors_total),
                "holds": None,
            }
        )

    if (
        r.get("targets_count") is not None
        and r.get("mismatched") is not None
        and nio is not None
    ):
        rhs = r["mismatched"] + nio
        out.append(
            {
                "name": "targets = mismatched + not-in-objects",
                "left": str(r["targets_count"]),
                "right": f'{r["mismatched"]} + {nio} = {rhs}',
                "holds": r["targets_count"] == rhs,
            }
        )
    else:
        out.append(
            {
                "name": "targets = mismatched + not-in-objects",
                "left": num(r.get("targets_count")),
                "right": "not checkable",
                "holds": None,
            }
        )
    return out


def record_problems(r):
    """Recompute declared counters from the raw array; return failure messages."""
    probs = []
    if r["kind"] == "sweep":
        if r.get("array_unknown"):
            probs.append(
                f'{r["path"]}: results contain unrecognised status rows {r["array_unknown"]}'
            )
        declared = {
            "match": r.get("matched"),
            "mismatch": r.get("mismatched"),
            "not_in_objects": r.get("not_in_objects"),
        }
        arr = r.get("array_counts") or {}
        for key in ("match", "mismatch", "not_in_objects"):
            dval = declared[key]
            aval = arr.get(key, 0)
            if dval is not None and dval != aval:
                probs.append(
                    f'{r["path"]}: declared counts.{key} = {dval} but the results array '
                    f'has {aval} rows with status "{key}"'
                )
        if r.get("total") is not None and r.get("total") != r.get("rows"):
            probs.append(
                f'{r["path"]}: total = {r["total"]} but the results array has {r["rows"]} rows'
            )
        if (
            r.get("engine") is not None
            and r.get("matched") is not None
            and r.get("mismatched") is not None
            and r["matched"] + r["mismatched"] != r["engine"]
        ):
            probs.append(
                f'{r["path"]}: engine_functions = {r["engine"]} but matched + mismatched = '
                f'{r["matched"]} + {r["mismatched"]} = {r["matched"] + r["mismatched"]}'
            )
    elif r["kind"] == "targets" and r.get("targets_scope") != "auxiliary":
        scope = r.get("targets_scope")
        if scope == "inconsistent":
            probs.append(
                f'{r["path"]}: targets array has {r["array_mismatch"]} mismatching and '
                f'{r["array_not_in_objects"]} not-in-objects entries, but the counters say '
                f'mismatched = {num(r.get("mismatched"))} and '
                f'not_in_objects = {num(r.get("not_in_objects"))}'
            )
        else:
            if (
                r.get("mismatched") is not None
                and r.get("array_mismatch") != r["mismatched"]
            ):
                probs.append(
                    f'{r["path"]}: targets array has {r["array_mismatch"]} mismatching entries '
                    f'but mismatched = {r["mismatched"]}'
                )
            if (
                scope != "mismatch-only"
                and r.get("not_in_objects") is not None
                and r.get("array_not_in_objects") != r["not_in_objects"]
            ):
                probs.append(
                    f'{r["path"]}: targets array has {r["array_not_in_objects"]} not-in-objects '
                    f'entries but counts.not_in_objects = {r["not_in_objects"]}'
                )
            if (
                r.get("engine") is not None
                and r.get("matched") is not None
                and r.get("mismatched") is not None
                and r["matched"] + r["mismatched"] != r["engine"]
            ):
                probs.append(
                    f'{r["path"]}: engine_functions = {r["engine"]} but matched + mismatched = '
                    f'{r["matched"]} + {r["mismatched"]} = {r["matched"] + r["mismatched"]}'
                )
    return probs


def peer_conflicts(records):
    """Equal-authority files for one version claiming different numbers."""
    probs = []
    groups = {}
    for r in records:
        if not r["tracked"]:
            continue
        if r["kind"] == "targets" and r.get("targets_scope") == "auxiliary":
            continue
        tier = 0 if r.get("gate") else (1 if r["kind"] == "targets" else 2)
        key = (r["version"], tier, r.get("timestamp") or "")
        groups.setdefault(key, []).append(r)
    for (ver, _tier, _ts), group in sorted(groups.items()):
        if len(group) < 2:
            continue
        for i in range(len(group)):
            for j in range(i + 1, len(group)):
                a, b = group[i], group[j]
                diffs = core_diffs(a, b)
                if (
                    a["kind"] == "targets"
                    and b["kind"] == "targets"
                    and a.get("targets_count") is not None
                    and b.get("targets_count") is not None
                    and a["targets_count"] != b["targets_count"]
                ):
                    diffs.append(
                        f'targets {a["targets_count"]} vs {b["targets_count"]}'
                    )
                if diffs:
                    probs.append(
                        f"conflict: version {ver}: {a['path']} ({fmt_core(a)}) and "
                        f"{b['path']} ({fmt_core(b)}) have the same authority and disagree on "
                        + ", ".join(diffs)
                    )
    return probs


# --------------------------------------------------------------------------
# build evidence, binaries, source tree


def build_evidence(tracked_paths):
    """Map version -> {failed, source} from build transcripts and build notes."""
    out = {}
    workdir = os.path.join(ROOT, "work")
    if not os.path.isdir(workdir):
        return out
    for fn in sorted(os.listdir(workdir)):
        if not re.fullmatch(r"build_\d{3}\.log", fn):
            continue
        rel = "work/" + fn
        if tracked_paths is not None and rel not in tracked_paths:
            continue
        label = version_from_name(fn)
        if label is None:
            continue
        try:
            with open(os.path.join(workdir, fn), encoding="utf-8", errors="replace") as fh:
                text = fh.read()
        except Exception:
            continue
        m = re.search(r"\*\*\* \[([^\]]+)\] Error", text)
        out[label] = {
            "failed": m.group(1) if m else None,
            "source": rel,
        }

    notes = os.path.join(ROOT, "work", "BUILD_NOTES.md")
    if os.path.isfile(notes) and (
        tracked_paths is None or "work/BUILD_NOTES.md" in tracked_paths
    ):
        try:
            with open(notes, encoding="utf-8", errors="replace") as fh:
                text = fh.read()
        except Exception:
            text = ""
        built = re.search(r"AC\.EXE\s+[\d,]+\s*B", text) is not None
        for m in re.finditer(
            r"^#+\s*AGS\s+([0-9.]+)\b", text, flags=re.MULTILINE
        ):
            label = m.group(1)
            if label in VERSION_LABELS and built and label not in out:
                out[label] = {"failed": None, "source": "work/BUILD_NOTES.md"}
    return out


def any_built_objects(version, records, preferred=None):
    def has_objects(r):
        return (
            r["kind"] == "sweep"
            and r["tracked"]
            and r["version"] == version
            and any(
                isinstance(row, dict) and "object" in row
                for row in (r.get("results") or [])
            )
        )

    if preferred is not None and has_objects(preferred):
        return preferred["path"]
    cands = [r for r in records if has_objects(r)]
    if not cands:
        return None
    return max(cands, key=lambda r: (r.get("timestamp") or "", r["path"]))["path"]


def binaries_cell(version, bin_root):
    if not os.path.isdir(bin_root):
        return NOT_MEASURED
    bindir = BIN_DIR_BY_VERSION[version]
    p = os.path.join(bin_root, bindir)
    if not os.path.isdir(p):
        return "no"
    files = sorted(f for f in os.listdir(p) if os.path.isfile(os.path.join(p, f)))
    exes = [f for f in files if f.lower().endswith(".exe")] or files
    if not exes:
        return "no"
    return "yes \u2014 " + ", ".join(exes)


def build_cell_for(version, analysis):
    """The measured build of a version, with the release it belongs to."""
    rec = (analysis.get("builds") or {}).get(version)
    if not rec:
        return NOT_MEASURED
    build = rec.get("build") or NOT_MEASURED
    release = rec.get("release")
    if not release:
        return build
    return "%s (%s)" % (build, release)


def tree_cell(version):
    tree = TREE_BY_VERSION[version]
    if not tree:
        return "no"
    p = os.path.join(ROOT, tree)
    if not os.path.isdir(p):
        return "no"
    if os.path.isdir(os.path.join(p, "src")):
        return f"yes \u2014 {tree}/src"
    subdirs = sorted(d for d in os.listdir(p) if os.path.isdir(os.path.join(p, d)))
    if subdirs:
        return f"no (only {', '.join(subdirs[:3])}/)"
    return "no"


# --------------------------------------------------------------------------
# analysis and rendering


def analyze(bin_root):
    tracked = git_tracked()
    build_data = load_build_data()
    records = discover()
    unversioned = [r for r in records if not r.get("version")]
    versioned = [r for r in records if r.get("version")]

    by_version = {label: [] for label in VERSION_LABELS}
    for r in versioned:
        by_version.setdefault(r["version"], []).append(r)

    chosen = {}
    for label in VERSION_LABELS:
        cands = [r for r in by_version[label] if r["tracked"]]
        if cands:
            chosen[label] = max(cands, key=authority_rank)

    tracked_records = [
        r
        for r in versioned
        if r["tracked"]
        and not (r["kind"] == "targets" and r.get("targets_scope") == "auxiliary")
    ]
    auxiliary = [
        r
        for r in versioned
        if r["kind"] == "targets" and r.get("targets_scope") == "auxiliary"
    ]
    untracked_records = [r for r in versioned if not r["tracked"]]

    problems = []
    for r in tracked_records:
        problems.extend(record_problems(r))
    problems.extend(peer_conflicts(versioned))

    canon_identities = {}
    for label in VERSION_LABELS:
        c = chosen.get(label)
        if not c:
            continue
        anchors, anchors_src = anchors_for_record(c, by_version)
        ids = identities(c, anchors)
        canon_identities[label] = {
            "anchors": anchors,
            "anchors_src": anchors_src,
            "rows": ids,
        }
        for idc in ids:
            if idc["holds"] is False:
                problems.append(
                    f'identity does not hold: {label} {c["path"]}: {idc["name"]}: '
                    f'{idc["left"]} vs {idc["right"]}'
                )

    per_file = []
    not_hold = []
    for r in sorted(tracked_records, key=lambda x: (x["version"], x["path"])):
        anchors, anchors_src = anchors_for_record(r, by_version)
        ids = identities(r, anchors)
        per_file.append(
            {"rec": r, "anchors": anchors, "anchors_src": anchors_src, "ids": ids}
        )
        nio, nio_src = fallback_nio(r)
        if (
            r.get("targets_count") is not None
            and r.get("mismatched") is not None
            and nio is not None
        ):
            rhs = r["mismatched"] + nio
            if r["targets_count"] != rhs:
                not_hold.append(
                    {
                        "path": r["path"],
                        "version": r["version"],
                        "targets": r["targets_count"],
                        "mismatched": r["mismatched"],
                        "nio": nio,
                        "nio_src": nio_src,
                        "rhs": rhs,
                        "scope": r.get("targets_scope"),
                    }
                )

    return {
        "tracked": tracked,
        "records": records,
        "versioned": versioned,
        "unversioned": unversioned,
        "untracked": untracked_records,
        "auxiliary": auxiliary,
        "by_version": by_version,
        "chosen": chosen,
        "canon_identities": canon_identities,
        "per_file": per_file,
        "not_hold": not_hold,
        "problems": problems,
        "bin_root": bin_root,
        "builds": build_data,
    }


def chosen_reason(c):
    if c.get("gate"):
        s = (
            "runner-measured gate file (research/targets_gate_*.json): preferred over "
            "any local target list or sweep for the same version because a runner "
            "measurement cannot be shadowed by a stale local judge"
        )
        if c.get("provenance") and not c.get("provenance_present"):
            s += (
                f"; its generated_from `{c['provenance']}` is not present in this tree "
                "(the runner artifact is not committed)"
            )
        return s
    ts = c.get("timestamp")
    s = "newest tracked measurement for this version"
    if ts:
        s += f" (generated {ts})"
    if c.get("provenance"):
        s += f"; generated_from `{c['provenance']}`"
        if not c.get("provenance_present"):
            s += " (not present in this tree)"
    return s


def superseded_reason(chosen, other):
    parts = []
    if chosen.get("gate") and not other.get("gate"):
        parts.append("local file of lower authority than the runner-measured gate file")
    if other.get("targets_scope") == "mismatch-only":
        if other.get("not_in_objects") is None:
            parts.append(
                f"mismatch-only target list: it lists {other['targets_count']} mismatching "
                "entries and carries no not-in-objects counter"
            )
        else:
            parts.append(
                f"mismatch-only target list: it lists {other['targets_count']} mismatching "
                f"entries and omits the {other['not_in_objects']} not-in-objects declared "
                "in its counts"
            )
    if (
        other.get("timestamp")
        and chosen.get("timestamp")
        and other["timestamp"] < chosen["timestamp"]
    ):
        parts.append(f"older measurement (generated {other['timestamp']})")
    elif other.get("timestamp") and not chosen.get("timestamp"):
        parts.append(f"measurement generated {other['timestamp']}")
    if not parts:
        parts.append("lower authority than the chosen source")
    return "; ".join(parts)


def render(a):
    chosen = a["chosen"]
    by_version = a["by_version"]
    lines = []
    add = lines.append
    bt = chr(96)

    add("# AGS 2.x status")
    add("")
    add("> **This file is generated from the measured JSON files. Do not edit it by hand.**")
    add(">")
    add(f"> It is built by {bt}tools/status_report.py{bt} from the measured sweep and target")
    add(f"> JSON files committed in {bt}research/{bt} and {bt}work/{bt}. Regenerate it with:")
    add(">")
    add(f"> {bt}{bt}{bt}")
    add("> python3 tools/status_report.py")
    add(f"> {bt}{bt}{bt}")
    add(">")
    add(f"> {bt}python3 tools/status_report.py --check{bt} is the guard against drift. It")
    add("> recomputes this file from the data and exits non-zero if the committed")
    add("> content differs, if two files of the same authority claim different numbers")
    add("> for a version, or if a total does not equal the sum of its parts. Run it")
    add("> before committing a change to any measured JSON file.")
    add(">")
    add("> No number here is estimated, interpolated or carried over from a neighbouring")
    add(f"> version. A cell is written {bt}{NOT_MEASURED}{bt} when no file on disk")
    add("> carries that measurement.")
    add("")
    add("This file replaces the hand-written upstream progress table (RE/SR/IM")
    add("percentages); that table was a claim, not a measurement, and is not")
    add("reproduced here.")
    add("")
    add("## How to read the table")
    add("")
    add("- **build**: the build number measured out of the binary of that")
    add("  version, with the release it belongs to. The version column is the")
    add("  name of the directory we publish; the build column is what the")
    add("  binary says, read from its `ACI version X.YY.ZZZ` string. The")
    add("  measurement is in `research/build_numbers.json` and in")
    add("  `research/build_numbers.md`; a directory named 2.07 holds build")
    add("  2.07.073, which is 2.07 SR-4, not the base release.")
    add(f"- **binaries**: the executables present in {bt}{a['bin_root']}/<dir>{bt} where")
    add(f"  the report was generated ({bt}{a['bin_root']}{bt} missing -> {bt}{NOT_MEASURED}{bt}).")
    add(f"- **tree**: {bt}yes{bt} when the version has a source tree with {bt}src/{bt} in this")
    add("  repository.")
    add("- **builds**: build outcome from a build transcript or a measured build note;")
    add(f"  {bt}yes — objects built (no build transcript){bt} when the only evidence is the")
    add(f"  object symbols in a sweep; {bt}{NOT_MEASURED}{bt} otherwise.")
    add("- **engine fns**: engine functions found in the built objects.")
    add("- **matched / mismatched**: instruction-matched / differing engine functions.")
    add("- **not-in-objects**: named symbols with no compiled counterpart (unmeasured,")
    add("  not matched).")
    add("- **targets**: entries of the version target list (mismatched + not-in-objects);")
    add("  when no target list exists on disk, the number of measured sweep rows that")
    add("  are not matches, counted from that sweep's results.")
    add("- **numbers source** / **build source**: the exact file each number came from.")
    add("")
    add(f"Source preference: a runner-measured gate file ({bt}research/targets_gate_*.json{bt})")
    add(f"wins over a local target list ({bt}research/targets_*.json{bt}), which wins over a")
    add(f"local sweep ({bt}work/sweep_*.json{bt}), because a runner measurement cannot be")
    add("shadowed by a stale local judge; inside one kind the newest measurement wins.")
    add("Every sweep/target JSON in the tree is read; only files tracked in git drive")
    add("the table, so this document is reproducible from the committed revision")
    add("(untracked and unversioned files are listed on stdout only).")
    add("")
    add("## Per-version table")
    add("")
    add(
        "| Version | build | binaries | tree | builds | engine fns | matched "
        "| mismatched | not-in-objects | targets | numbers source | build source |"
    )
    add("|---|---|---|---|---|---|---|---|---|---|---|---|")

    build_ev = build_evidence(a["tracked"])
    for label in VERSION_LABELS:
        c = chosen.get(label)
        bcell = binaries_cell(label, a["bin_root"])
        tcell = tree_cell(label)

        if label in build_ev:
            ev = build_ev[label]
            if ev["failed"]:
                build_cell = f"no — {ev['failed']} fails"
                if any_built_objects(label, a["versioned"], c) is not None:
                    build_cell += " (partial objects built)"
            else:
                build_cell = "yes"
            build_src = ev["source"]
        else:
            sweep_ev = any_built_objects(label, a["versioned"], c)
            if sweep_ev:
                build_cell = "yes — objects built (no build transcript)"
                build_src = sweep_ev
            else:
                build_cell = NOT_MEASURED
                build_src = NOT_MEASURED

        if c:
            nums = [
                num(c.get("engine")),
                num(c.get("matched")),
                num(c.get("mismatched")),
                num(c.get("not_in_objects")),
                num(c.get("targets_count")),
            ]
            nsrc = c["path"]
        else:
            nums = [NOT_MEASURED] * 5
            nsrc = NOT_MEASURED
        add(
            "| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |"
            % (label, build_cell_for(label, a), bcell, tcell, build_cell, *nums,
               nsrc, build_src)
        )
    add("")

    measured = [label for label in VERSION_LABELS if label in chosen]
    add(
        "%d of %d versions have a tracked measurement."
        % (len(measured), len(VERSION_LABELS))
    )
    add("")

    add("## Build numbers")
    add("")
    add("The version label of a directory is a name we publish; the build")
    add("number is a measurement taken from the binary itself (the")
    add("`ACI version X.YY.ZZZ` string of the image). The table below is read")
    add("from `research/build_numbers.json`, which holds one record per")
    add("binary we hold, with its sha256 and its compile date.")
    add("")
    add("| Version | directory | measured build | release | kind | compiled | sha256 |")
    add("|---|---|---|---|---|---|---|")
    builds = a.get("builds") or {}
    for label in VERSION_LABELS:
        rec = builds.get(label)
        if not rec:
            add(
                "| %s | %s | %s | %s | %s | %s | %s |"
                % (
                    label,
                    BIN_DIR_BY_VERSION[label],
                    NOT_MEASURED,
                    NOT_MEASURED,
                    NOT_MEASURED,
                    NOT_MEASURED,
                    NOT_MEASURED,
                )
            )
            continue
        add(
            "| %s | %s | %s | %s | %s | %s | %s |"
            % (
                label,
                rec.get("directory") or NOT_MEASURED,
                rec.get("build") or NOT_MEASURED,
                rec.get("release") or NOT_MEASURED,
                rec.get("kind") or NOT_MEASURED,
                rec.get("compiled") or NOT_MEASURED,
                rec.get("sha256") or NOT_MEASURED,
            )
        )
    add("")
    add("The per-tree `orig/BUILD.md` files carry the same measurement for")
    add("every tree of this repository.")
    add("")
    add("## Sources and reconciliation")
    add("")
    add(
        "Every tracked file for a version is compared with the chosen source. "
        "A file that differs is recorded here with its exact numbers; a divergence "
        "is resolved by authority, never by editing a JSON file."
    )
    add("")
    for label in measured:
        c = chosen[label]
        add(f"### {label}")
        add("")
        add(f"- Chosen: {bt}{c['path']}{bt}.")
        add(f"- Why: {chosen_reason(c)}.")
        add(f"- Numbers: {fmt_core(c)}, targets {num(c.get('targets_count'))}.")
        others = sorted(
            [
                r
                for r in by_version[label]
                if r["tracked"]
                and r is not c
                and not (
                    r["kind"] == "targets" and r.get("targets_scope") == "auxiliary"
                )
            ],
            key=lambda r: r["path"],
        )
        agree = []
        superseded = []
        for r in others:
            diffs = divergence_diffs(c, r)
            if diffs:
                superseded.append((r, diffs))
            else:
                agree.append(r)
        if agree:
            add(
                "- Agreeing tracked files: "
                + ", ".join(f"{bt}{r['path']}{bt}" for r in agree)
                + "."
            )
        else:
            add("- Agreeing tracked files: none.")
        if superseded:
            add("- Superseded or divergent tracked files (recorded, not errors):")
            for r, diffs in superseded:
                add(
                    f"  - {bt}{r['path']}{bt}: {fmt_core(r)}, targets "
                    f"{num(r.get('targets_count'))}. Differences from the chosen source "
                    f"(chosen vs this file): " + ", ".join(diffs) + ". "
                    f"Reason: {superseded_reason(c, r)}."
                )
        else:
            add("- Superseded or divergent tracked files: none.")
        add("")

    unmeasured = [l for l in VERSION_LABELS if l not in chosen]
    if unmeasured:
        add(
            "No sweep or target file exists for the remaining %d versions; every "
            f"numeric cell for them is {bt}{NOT_MEASURED}{bt}." % len(unmeasured)
        )
        add("")

    add("## Identity checks")
    add("")
    add("Identities verified for each chosen source:")
    add("")
    add("1. matched + mismatched = engine functions")
    add("2. matched + mismatched + not-in-objects = anchors accounted (the sweep")
    add(f"   {bt}total{bt}, or the {bt}total{bt} of the sweep named in {bt}generated_from{bt}, or for a")
    add("   gate file whose runner sweep is not in the tree, the newest tracked sweep")
    add("   for that version)")
    add("3. targets = mismatched + not-in-objects")
    add("")
    add("### Chosen source")
    add("")
    add("| Version | identity | left side | right side | holds |")
    add("|---|---|---|---|---|")
    for label in measured:
        info = a["canon_identities"][label]
        for idc in info["rows"]:
            if idc["holds"] is None:
                holds = "not checkable"
            elif idc["holds"]:
                holds = "yes"
            else:
                holds = "NO"
            add(
                f"| {label} | {idc['name']} | {idc['left']} | {idc['right']} | {holds} |"
            )
    add("")
    add(
        "Anchors accounted per version: "
        + "; ".join(
            f"{label} {num(a['canon_identities'][label]['anchors'])} "
            f"({bt}{a['canon_identities'][label]['anchors_src']}{bt})"
            for label in measured
        )
        + "."
    )
    add("")

    add("### Identities that do not hold")
    add("")
    if a["not_hold"]:
        for n in a["not_hold"]:
            scope_txt = ""
            if n["scope"] == "mismatch-only":
                scope_txt = (
                    " Scope: mismatch-only target list (only the mismatching functions "
                    "are listed); this is a list-scope difference, not an arithmetic error."
                )
            add(
                f"- {n['version']} {bt}{n['path']}{bt}: targets = mismatched + not-in-objects "
                f"gives {n['targets']} vs {n['mismatched']} + {n['nio']} = {n['rhs']} "
                f"(not-in-objects {n['nio']} from {n['nio_src']}) — does not hold.{scope_txt}"
            )
    else:
        add(
            "- None. Every tracked file with all three numbers satisfies "
            "targets = mismatched + not-in-objects."
        )
    add("")
    for label in measured:
        c = chosen[label]
        for idc in a["canon_identities"][label]["rows"]:
            if idc["holds"] is False:
                add(
                    f"- CHOSEN SOURCE FAILURE {label} {bt}{c['path']}{bt}: {idc['name']}: "
                    f"{idc['left']} vs {idc['right']}."
                )
    add("")

    add("## Array recomputation")
    add("")
    bad = []
    for r in a["versioned"]:
        if not r["tracked"]:
            continue
        if r["kind"] == "targets" and r.get("targets_scope") == "auxiliary":
            continue
        probs = record_problems(r)
        if probs:
            bad.append((r, probs))
    total_files = len(
        [
            r
            for r in a["versioned"]
            if r["tracked"]
            and not (r["kind"] == "targets" and r.get("targets_scope") == "auxiliary")
        ]
    )
    if not bad:
        add(
            "The declared counters of every tracked measurement file were recomputed "
            f"from its raw array ({bt}results{bt} statuses for a sweep; {bt}first_diff{bt} / "
            f"{bt}object_insns{bt} presence for a target list): {total_files} of "
            f"{total_files} files agree, and no file declares a total that differs from "
            "the number of rows it carries."
        )
    else:
        add(
            f"{total_files - len(bad)} of {total_files} tracked measurement files agree "
            "with the recomputation from their raw arrays. Disagreements:"
        )
        for r, probs in bad:
            for p in probs:
                add(f"- {p}")
    add("")

    add("## All tracked files")
    add("")
    add(
        "Declared numbers and identity results for every tracked sweep/target file "
        f"(chosen or not). Anchors accounted is the sweep {bt}total{bt} of the file or of "
        f"the sweep named in its {bt}generated_from{bt}. When a target list carries no "
        f"not-in-objects counter, the identities use the not-in-objects of the sweep "
        f"named in its {bt}generated_from{bt}."
    )
    add("")
    add(
        "| File | Version | engine | matched | mismatched | not-in-objects | targets "
        "| targets scope | matched+mismatched=engine | sum=anchors | targets=mismatched+not-in-objects |"
    )
    add("|---|---|---|---|---|---|---|---|---|---|---|")
    for entry in a["per_file"]:
        r = entry["rec"]
        ids = entry["ids"]
        cells = []
        for idc in ids:
            if idc["holds"] is None:
                cells.append("not checkable")
            elif idc["holds"]:
                cells.append(f"yes ({idc['left']} = {idc['right']})")
            else:
                cells.append(f"NO ({idc['left']} != {idc['right']})")
        add(
            "| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |"
            % (
                r["path"],
                r["version"],
                num(r.get("engine")),
                num(r.get("matched")),
                num(r.get("mismatched")),
                num(r.get("not_in_objects")),
                num(r.get("targets_count")),
                r.get("targets_scope") or "—",
                cells[0],
                cells[1],
                cells[2],
            )
        )
    add("")

    add("## Files read but not used")
    add("")
    any_unused = False
    for r in sorted(a["auxiliary"] + a["unversioned"], key=lambda x: x["path"]):
        any_unused = True
        note = r.get("note")
        kind_txt = (
            "auxiliary target subset (no counters)"
            if r["kind"] == "targets"
            else "unversioned scratch"
        )
        extra = ""
        if r.get("targets") is not None:
            n_entries = len(r["targets"])
            extra = (
                f"; {n_entries} target "
                + ("entry" if n_entries == 1 else "entries")
            )
        if note:
            extra += f"; note: {note}"
        add(f"- {bt}{r['path']}{bt}: {kind_txt}{extra}.")
    if not any_unused:
        add("- None.")
    add("")

    return "\n".join(lines) + "\n"


# --------------------------------------------------------------------------
# entry point


def first_diff_line(a, b):
    la = a.splitlines()
    lb = b.splitlines()
    for i in range(max(len(la), len(lb))):
        x = la[i] if i < len(la) else "<end of file>"
        y = lb[i] if i < len(lb) else "<end of file>"
        if x != y:
            return i + 1, x, y
    return None, "", ""


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="Generate STATUS_MEASURED.md from measured sweep/target JSON, or check it."
    )
    ap.add_argument(
        "--check",
        action="store_true",
        help="verify the committed STATUS_MEASURED.md and the data without writing",
    )
    ap.add_argument(
        "--check-data-only",
        action="store_true",
        help="verify measured JSON consistency without requiring local engine binaries or comparing the rendered document",
    )
    ap.add_argument(
        "--bin-root",
        default=DEFAULT_BIN_ROOT,
        help="directory holding the per-version engine binaries (default %(default)s)",
    )
    args = ap.parse_args(argv)

    analysis = analyze(args.bin_root)
    text = render(analysis)
    problems = list(analysis["problems"])

    tracked_n = sum(1 for r in analysis["records"] if r["tracked"])
    untracked_n = sum(1 for r in analysis["records"] if not r["tracked"])
    measured_n = len(analysis["chosen"])

    if args.check_data_only:
        if problems:
            for p in problems:
                print("FAIL: " + p, file=sys.stderr)
            print(
                f"checked {tracked_n} tracked and {untracked_n} untracked sweep/target "
                f"files; {measured_n} versions measured",
                file=sys.stderr,
            )
            return 1
        print(
            f"OK: measured data is consistent ({len(VERSION_LABELS)} versions, "
            f"{measured_n} measured, {tracked_n} tracked sweep/target files)."
        )
        return 0

    if args.check:
        if not os.path.isdir(args.bin_root):
            problems.append(
                f"binaries root {args.bin_root} not found: the binaries cells are "
                f"{NOT_MEASURED} and differ from the committed report; re-run with "
                "--bin-root <dir>"
            )
        if not os.path.isfile(STATUS_PATH):
            problems.append(
                "STATUS_MEASURED.md is missing: run python3 tools/status_report.py and commit it"
            )
        else:
            with open(STATUS_PATH, encoding="utf-8") as fh:
                committed = fh.read()
            if committed != text:
                line_no, expected, found = first_diff_line(text, committed)
                problems.append(
                    f"STATUS_MEASURED.md differs from the generated report at line {line_no}: "
                    f"expected {expected!r}, found {found!r}. Run: "
                    "python3 tools/status_report.py"
                )

        if problems:
            for p in problems:
                print("FAIL: " + p, file=sys.stderr)
            print(
                f"checked {tracked_n} tracked and {untracked_n} untracked sweep/target "
                f"files; {measured_n} versions measured",
                file=sys.stderr,
            )
            return 1

        print(
            f"OK: STATUS_MEASURED.md is up to date and the data is consistent "
            f"({len(VERSION_LABELS)} versions, {measured_n} measured, "
            f"{tracked_n} tracked sweep/target files, {untracked_n} untracked ignored)."
        )
        if analysis["not_hold"]:
            print(
                "Recorded list-scope findings (documented in STATUS_MEASURED.md, not failures):"
            )
            for n in analysis["not_hold"]:
                print(
                    f"  - {n['version']} {n['path']}: targets {n['targets']} vs "
                    f"mismatched {n['mismatched']} + not-in-objects {n['nio']} = {n['rhs']} "
                    f"({n['scope']})"
                )
        for label in VERSION_LABELS:
            c = analysis["chosen"].get(label)
            if not c:
                continue
            info = analysis["canon_identities"][label]
            for idc in info["rows"]:
                if idc["holds"]:
                    print(
                        f"  holds: {label} {idc['name']}: {idc['left']} = {idc['right']}"
                    )
        return 0

    with open(STATUS_PATH, "w", encoding="utf-8") as fh:
        fh.write(text)
    print(
        f"wrote STATUS_MEASURED.md ({len(VERSION_LABELS)} versions, {measured_n} measured; "
        f"read {tracked_n} tracked and {untracked_n} untracked sweep/target files)"
    )
    for r in sorted(analysis["untracked"], key=lambda r: r["path"]):
        print(f"  untracked (not used): {r['path']} ({r['version']})")
    for r in sorted(analysis["unversioned"], key=lambda r: r["path"]):
        print(f"  unversioned (not used): {r['path']}")
    if analysis["not_hold"]:
        print("recorded list-scope findings (written into STATUS_MEASURED.md):")
        for n in analysis["not_hold"]:
            print(
                f"  - {n['version']} {n['path']}: targets {n['targets']} vs "
                f"mismatched {n['mismatched']} + not-in-objects {n['nio']} = {n['rhs']}"
            )
    if problems:
        for p in problems:
            print("FAIL: " + p, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
