#!/usr/bin/env python3
"""Turn a symtransfer report into a clean symbol list.

* collisions (several base functions mapping to the same target address) are
  resolved by keeping the strongest match and demoting the rest
* output is sorted by address, in the repo's `name;start;end` format
"""
import json
import sys
from collections import defaultdict


def main():
    report = json.load(open(sys.argv[1]))
    out_path = sys.argv[2]

    by_addr = defaultdict(list)
    for r in report:
        if r["status"] in ("exact", "exact-ambiguous", "modified"):
            by_addr[r["new_start"]].append(r)

    keep = []
    demoted = []
    for addr, group in by_addr.items():
        if len(group) == 1:
            keep.append(group[0])
            continue
        def strength(r):
            exact = 1 if r["status"].startswith("exact") else 0
            return (exact, r.get("similarity", 1.0), r.get("ninsn", 0))
        group.sort(key=strength, reverse=True)
        keep.append(group[0])
        demoted.extend(group[1:])

    keep.sort(key=lambda r: r["new_start"])
    with open(out_path, "w") as fh:
        for r in keep:
            fh.write("%s;%d;%d\n" % (r["name"], r["new_start"], r["new_end"]))

    print("kept %d symbols -> %s" % (len(keep), out_path))
    print("demoted by collision: %d" % len(demoted))
    for r in demoted[:15]:
        print("   %-28s (was %s at 0x%x)" % (r["name"], r["status"], r["new_start"]))
    unresolved = [r for r in report if r["status"] == "changed"] + demoted
    print("unresolved (need RE): %d" % len(unresolved))
    for r in sorted(unresolved, key=lambda x: x["start"])[:60]:
        print("   %-30s 2.05@0x%-7x %s insns" % (r["name"], r["start"], r.get("ninsn")))


if __name__ == "__main__":
    main()
