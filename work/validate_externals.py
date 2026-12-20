#!/usr/bin/env python3
"""Validate tools/resolve_externals.py on the 2.05 ground truth.

Hides a random subset of the 348 known 2.05 symbols, runs the resolver on the
2.05 image with only the remaining symbols marked known, and measures:
  * recovery rate   - hidden call targets given the CORRECT name
  * false positives - ACCEPTED resolutions that are demonstrably wrong:
        (a) a hidden target given the wrong name, or
        (b) a target given the name of a known 2.05 symbol whose address it is not
      (resolutions of genuinely unknown targets whose name is not one of the 348
      are counted separately as "unverifiable")
  * breakdown by whether the hidden function exists in the candidate object
    (AC.O) at all - this separates "resolver missed it" from "no candidate data".

Usage:
  validate_externals.py [--hidden 80] [--seeds 205,206,207] [--all]
"""
import argparse
import collections
import json
import os
import random
import subprocess
import sys

ROOT = "/workspace"
IMG = ROOT + "/ags2_decomp/ags205/orig/ac.coff"
SYMS = ROOT + "/ags2_decomp/ags205/orig/ac_symbols.txt"
OBJ = ROOT + "/work/ags205/obj/AC.O"
TOOL = ROOT + "/tools/resolve_externals.py"
OUT = ROOT + "/work/val"
sys.path.insert(0, ROOT + "/tools")


def load_syms(path):
    out = []
    for line in open(path):
        line = line.strip()
        if line and ";" in line:
            p = line.split(";")
            out.append((p[0], int(p[1]), int(p[2])))
    return out


def display_name(symbol):
    s = symbol[1:] if symbol.startswith("_") else symbol
    i = s.find("__", 1)
    if i > 0:
        s = s[:i]
    return s


def candidate_display_names(obj=OBJ):
    """Display names of the functions that exist in the candidate object."""
    import resolve_externals as R
    data = open(obj, "rb").read()
    secs, syms = R.parse_coff(data)
    text_idx = next(i for i, s in enumerate(secs, 1) if s["name"] == ".text")
    names = set()
    for s in syms:
        if s and s["sec"] == text_idx and s["scl"] in (2, 3, 6):
            if s["name"] in R.PSEUDO_SYMBOLS or s["name"].startswith("."):
                continue
            names.add(R.display_name(s["name"]))
    return names


def run_one(seed, hidden_n, all_hidden=False, image=IMG, symfile=SYMS, obj=OBJ, prefix="205"):
    syms = load_syms(symfile)
    rng = random.Random(seed)
    idxs = list(range(len(syms)))
    hidden_idx = set(idxs) if all_hidden else set(rng.sample(idxs, hidden_n))
    hidden = [syms[i] for i in sorted(hidden_idx)]
    masked = [syms[i] for i in range(len(syms)) if i not in hidden_idx]

    os.makedirs(OUT, exist_ok=True)
    tag = "%s_%s" % (prefix, "all" if all_hidden else "n%d_s%d" % (hidden_n, seed))
    masked_path = os.path.join(OUT, "masked_%s.txt" % tag)
    report_path = os.path.join(OUT, "report_%s.json" % tag)
    added_path = os.path.join(OUT, "added_%s.txt" % tag)
    with open(masked_path, "w") as fh:
        for n, s, e in masked:
            fh.write("%s;%d;%d\n" % (n, s, e))

    cmd = [sys.executable, TOOL, "--image", image, "--symbols", masked_path,
           "--candidate", obj, "--report", report_path,
           "--out-symbols", added_path, "--quiet"]
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode != 0:
        print(p.stdout)
        print(p.stderr)
        raise SystemExit("resolver failed")
    print("\n=== validation %s ===" % tag)
    print("$ " + " ".join(cmd))
    print(p.stdout.rstrip())

    rep = json.load(open(report_path))
    hidden_by_start = {s: n for n, s, e in hidden}
    hidden_ranges = [(s, e, n) for n, s, e in hidden]
    known_by_start = {s: n for n, s, e in syms}

    cand_names = candidate_display_names(obj)
    known_name_starts = collections.defaultdict(set)
    for n, s, e in masked:
        known_name_starts[n].add(s)

    stats = collections.Counter()
    per_hidden = []
    accepted = [t for t in rep["targets"] if t["status"] == "resolved"]
    below = [t for t in rep["targets"] if t["status"] == "candidate"]

    def true_range_name(tgt):
        for s, e, n in hidden_ranges:
            if s <= tgt <= e:
                return n
        return None

    for t in rep["targets"]:
        tgt = t["target"]
        hid = hidden_by_start.get(tgt)
        if hid is not None:
            rec = dict(target=tgt, truth=hid, in_candidate=(hid in cand_names),
                       status=t["status"], resolved_name=t["resolved_name"],
                       confidence=t["confidence"], evidence=None)
            if t["status"] == "resolved":
                ok = (t["resolved_name"] == hid)
                stats["hidden_targets"] += 1
                stats["hidden_resolved"] += 1
                stats["hidden_correct" if ok else "hidden_wrong"] += 1
                if rec["in_candidate"]:
                    stats["hidden_in_cand"] += 1
                    stats["hidden_in_cand_correct" if ok else "hidden_in_cand_wrong"] += 1
                else:
                    stats["hidden_not_in_cand"] += 1
                rec["correct"] = ok
            elif t["status"] == "candidate":
                stats["hidden_targets"] += 1
                stats["hidden_below_threshold"] += 1
                if rec["in_candidate"]:
                    stats["hidden_in_cand"] += 1
                    stats["hidden_in_cand_below"] += 1
                else:
                    stats["hidden_not_in_cand"] += 1
                rec["correct"] = False
            else:
                stats["hidden_targets"] += 1
                stats["hidden_unresolved"] += 1
                if rec["in_candidate"]:
                    stats["hidden_in_cand"] += 1
                    stats["hidden_in_cand_unresolved"] += 1
                else:
                    stats["hidden_not_in_cand"] += 1
                rec["correct"] = False
            per_hidden.append(rec)
        else:
            # target is not the start of a hidden symbol
            stats["other_targets"] += 1
            if true_range_name(tgt):
                stats["hidden_interior_targets"] += 1
            if t["status"] != "unresolved":
                stats["other_emitted"] += 1
                rn = t["resolved_name"]
                if t["status"] == "resolved":
                    stats["accepted_other"] += 1
                    starts = known_name_starts.get(rn)
                    if starts and tgt not in starts:
                        stats["accepted_other_wrong_name_collision"] += 1
                    else:
                        stats["accepted_other_unverifiable"] += 1
                else:
                    starts = known_name_starts.get(rn)
                    if starts and tgt not in starts:
                        stats["below_other_wrong_name_collision"] += 1
                    else:
                        stats["below_other_unverifiable"] += 1

    stats["accepted_total"] = len(accepted)
    stats["below_total"] = len(below)
    wrong_total = stats["hidden_wrong"] + stats["accepted_other_wrong_name_collision"]
    stats["accepted_wrong"] = wrong_total
    stats["accepted_unverifiable"] = stats["accepted_other_unverifiable"]

    ht = stats["hidden_targets"]
    if ht:
        print("hidden symbols with a call target: %d" % ht)
        print("  present in candidate object AC.O: %d, absent: %d"
              % (stats["hidden_in_cand"], stats["hidden_not_in_cand"]))
        print("  RECOVERED (accepted, exact name): %d" % stats["hidden_correct"])
        print("    of which in-candidate: %d / %d = %.1f%%"
              % (stats["hidden_in_cand_correct"], stats["hidden_in_cand"],
                 100.0 * stats["hidden_in_cand_correct"] / max(1, stats["hidden_in_cand"])))
        print("  below threshold (named but score < min): %d" % stats["hidden_below_threshold"])
        print("  unresolved: %d" % stats["hidden_unresolved"])
        print("  WRONG name accepted: %d" % stats["hidden_wrong"])
        print("  RECOVERY RATE over hidden call targets: %d / %d = %.1f%%"
              % (stats["hidden_correct"], ht, 100.0 * stats["hidden_correct"] / ht))
    print("all accepted resolutions: %d" % stats["accepted_total"])
    print("  verifiably wrong (hidden target wrong name + name collision): %d"
          % stats["accepted_wrong"])
    print("  verifiably correct (hidden targets recovered): %d" % stats["hidden_correct"])
    print("  unverifiable (unknown target, name not a known 2.05 symbol): %d"
          % stats["accepted_unverifiable"])
    denom = stats["accepted_wrong"] + stats["hidden_correct"]
    print("  FALSE-POSITIVE RATE over verifiable accepted resolutions: %d / %d = %.2f%%"
          % (stats["accepted_wrong"], denom, 100.0 * stats["accepted_wrong"] / max(1, denom)))
    out = dict(tag=tag, seed=seed, hidden_n=hidden_n, all_hidden=all_hidden,
               image=image, symbols=symfile, candidate=obj,
               stats=dict(stats), per_hidden=per_hidden)
    json.dump(out, open(os.path.join(OUT, "summary_%s.json" % tag), "w"), indent=1)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--hidden", type=int, default=80)
    ap.add_argument("--seeds", default="205,206,207")
    ap.add_argument("--all", action="store_true", help="also run with every symbol hidden")
    ap.add_argument("--image", default=IMG)
    ap.add_argument("--symbols", default=SYMS)
    ap.add_argument("--obj", default=OBJ)
    ap.add_argument("--prefix", default="205")
    args = ap.parse_args()
    nsym = len(load_syms(args.symbols))
    for s in args.seeds.split(","):
        run_one(int(s), min(args.hidden, nsym), image=args.image, symfile=args.symbols,
                obj=args.obj, prefix=args.prefix)
    if args.all:
        run_one(0, nsym, all_hidden=True, image=args.image, symfile=args.symbols,
                obj=args.obj, prefix=args.prefix)


if __name__ == "__main__":
    main()
