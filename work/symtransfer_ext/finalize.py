#!/usr/bin/env python3
"""Turn the three xfer.py reports into the delivered files.

Also applies one post-fix: a transferred boundary inherited from the base list
whose last instruction is not ret/jmp/call (i.e. the base record stopped
mid-function) is re-derived with the validated end rule (last ret before the
next function prologue), when the corrected end lands on a ret/jmp.

Writes (per version):
  ags2_decomp/ags{ver}/orig/ac_symbols.txt          name;start;end (decimal VMAs)
  ags2_decomp/ags{ver}/orig/ac_symbols_report.json  per-name provenance + counts
"""
import json, hashlib, sys
from collections import Counter

sys.path.insert(0, "/workspace/tools")
sys.path.insert(0, "/workspace/work/symtransfer_ext")
import symtransfer as st
import xfer as X

ROOT = "/workspace"
WORK = ROOT + "/work/symtransfer_ext"
CHAIN = json.load(open(ROOT + "/research/export_chain.json"))["versions"]
VERS = [("207", "2.07", "ags207", "unpacked/ags-207/ac.coff"),
        ("220", "2.20", "ags220", "unpacked/ags-22/acdos.coff"),
        ("250", "2.50", "ags250", "unpacked/ags-25/acdos.coff")]
ALLOWED_END = ("ret", "jmp", "retf", "iret", "call")


def md5(p):
    h = hashlib.md5()
    with open(p, "rb") as fh:
        for b in iter(lambda: fh.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def parse_file(path):
    rows = []
    for line in open(path):
        line = line.strip()
        if not line:
            continue
        n, s, e = line.split(";")
        rows.append({"name": n, "start": int(s), "end": int(e)})
    return rows


def audit(rows):
    starts = {}
    for r in rows:
        starts.setdefault(r["start"], []).append(r)
    overlaps = []
    last_end = -1
    last_start = None
    for s in sorted(starts):
        e = max(x["end"] for x in starts[s])
        if s <= last_end:
            overlaps.append((hex(s), hex(last_start), hex(last_end)))
        if e > last_end:
            last_end = e
            last_start = s
    return {"entries": len(rows), "distinct_starts": len(starts),
            "duplicate_name_start": len(rows) - len(set((r["name"], r["start"]) for r in rows)),
            "overlapping_starts": len(overlaps), "overlaps": overlaps[:20],
            "sorted_by_start": all(rows[i]["start"] <= rows[i + 1]["start"] for i in range(len(rows) - 1)),
            "range_valid": all(r["start"] <= r["end"] for r in rows)}


def mnemonic_at(img, addr):
    r = st.disassemble_range(img, addr, addr + 15)
    if not r or r[0][0] != addr:
        return None
    return r[0][1].split()[0]


def main():
    prev_map = {}
    summaries = {}
    for key, ver, d, img_rel in VERS:
        img = ROOT + "/ags2_decomp/%s/orig/ac.coff" % d
        rep = json.load(open("%s/out_%s_report.json" % (WORK, key)))
        base_ver = rep["base_version"]
        chain = CHAIN[ver]
        tgt_regs = chain["registrations"]
        tgt_fn = {r["name"]: int(r["address"], 16) for r in tgt_regs if r["kind"] == "function"}
        entries = rep["entries"]

        # provenance
        for e in entries:
            if e["kind"] == "transferred":
                e["source_version"] = base_ver
                e["origin_version"] = prev_map.get((e["name"], e["base_start"]), base_ver)
                e["match"] = "exact" if e.get("exact") else "fuzzy"
                e["boundary_source"] = ("matched instruction window" if e["method"] in
                                        ("exact", "exact-monotonic", "exact-order", "fuzzy", "export-anchor-exact")
                                        else "end-rule: last ret before next prologue")
            else:
                e["source_version"] = ver
                e["origin_version"] = ver
                if e["kind"] == "export-boundary":
                    e["match"] = "export"
                    e["boundary_source"] = "end-rule: last ret before next prologue"
                else:
                    e["match"] = "exact" if e.get("exact") else "fuzzy"
                    e["boundary_source"] = "matched instruction window"

        # post-fix: inherited mid-function boundary (end instruction is not
        # ret/jmp/call) -> re-derive with the validated end rule
        secs = st.sections(img)
        tsz, tvma, toff = secs[".text"]
        corrections = []
        by_range = {}
        for e in entries:
            by_range.setdefault((e["start"], e["end"]), []).append(e)
        for (s, en), grp in sorted(by_range.items()):
            m = mnemonic_at(img, en)
            if m in ALLOWED_END:
                continue
            end2, rule = X.export_function_end(img, tvma, tsz, toff, s)
            m2 = mnemonic_at(img, end2) if end2 >= s else None
            if end2 > en and m2 in ("ret", "jmp", "retf", "iret"):
                for e in grp:
                    e["boundary_correction"] = {
                        "from": en, "to": end2,
                        "reason": "base boundary ended on '%s' (mid-function); corrected with %s ending on '%s'" % (m, rule, m2),
                    }
                    e["end"] = end2
                    e["boundary_source"] = "end-rule correction (base boundary was mid-function)"
                    e["note"] = (e["note"] + "; " if e["note"] else "") + \
                        "end corrected %x -> %x (base end was '%s')" % (en, end2, m)
                corrections.append({"start": hex(s), "from": en, "to": end2, "name": grp[0]["name"], "was": m})
            else:
                for e in grp:
                    e["note"] = (e["note"] + "; " if e["note"] else "") + \
                        "end instruction is '%s' (not ret/jmp/call), kept from base" % m

        # object (data) exports: measured, but they are data addresses, not functions
        obj = [{"name": r["name"], "address": r["address"], "site": r["site"], "kind": "object",
                "note": ".data object export (not a function boundary; not in ac_symbols.txt)"}
               for r in tgt_regs if r["kind"] != "function"]
        for s in chain["out_of_cluster_specials"]:
            obj.append({"name": s["name"], "address": "(runtime pointer)",
                        "pointer_source_global": s.get("pointer_source_global"), "site": s["site"],
                        "kind": "object-computed",
                        "note": "computed pointer registered outside the cluster (not a function boundary)"})

        # write the symbol list directly from the entries (deduped name+start)
        seen = set()
        out_rows = []
        for e in sorted(entries, key=lambda x: (x["start"], x["name"])):
            k = (e["name"], e["start"])
            if k in seen:
                continue
            seen.add(k)
            out_rows.append(e)
        syms_path = "%s/ags2_decomp/%s/orig/ac_symbols.txt" % (ROOT, d)
        with open(syms_path, "w") as fh:
            for e in out_rows:
                fh.write("%s;%d;%d\n" % (e["name"], e["start"], e["end"]))
        after_rows = [{"name": e["name"], "start": e["start"], "end": e["end"]} for e in out_rows]

        # before / after audit
        before_path = "%s/before/ac_symbols_%s.txt" % (WORK, key)
        before_rows = parse_file(before_path)
        before_exports_addr = sum(1 for r in tgt_regs if r["kind"] == "function"
                                  and int(r["address"], 16) in {x["start"] for x in before_rows})
        before_names = {x["name"] for x in before_rows}

        # aliases must share the range of the entry they alias
        a = audit(after_rows)
        after_starts = {x["start"] for x in after_rows}
        exp_addr_present = sum(1 for r in tgt_regs if r["kind"] == "function" and int(r["address"], 16) in after_starts)
        exp_name_at_addr = sum(1 for r in tgt_regs if r["kind"] == "function"
                               and any(x["name"] == r["name"] and x["start"] == int(r["address"], 16) for x in after_rows))

        mn = Counter(e["match"] for e in entries)
        mk = Counter(e["kind"] for e in entries)
        mm = Counter(e["method"] for e in entries)
        mq = Counter(e["source_version"] for e in entries)
        exp_boundary = sorted(set(e["name"] for e in entries if e["kind"] == "export-boundary"))
        unresolved = rep["unresolved"]

        report_out = {
            "version": ver,
            "image": img_rel,
            "image_md5": md5(img),
            "symbols_file": "ags2_decomp/%s/orig/ac_symbols.txt" % d,
            "format": "name;start;end (decimal VMAs in .text; end = address of the last instruction of the function)",
            "provenance": {
                "base_version": base_ver,
                "base_symbols_file": rep["base_symbols_file"],
                "target_stream": rep["target_stream"],
                "method": ("chain transfer 2.06 -> 2.07 -> 2.20 -> 2.50: export anchors from "
                           "research/export_chain.json; exact normalised-instruction matching on a "
                           "resynchronised disassembly stream; monotonic disambiguation; fuzzy matching "
                           ">= %.2f (or >= 0.80 with margin >= 0.10) at function starts inside neighbour "
                           "bounds; exports without any transferred body get start from the registration "
                           "table and end from the end rule" % rep["fuzzy_min"]),
                "end_rule": "last ret before the next function prologue (55 89 e5); validated 588/614 (95.8%) on the 2.06 base list",
                "boundary_corrections": corrections,
            },
            "counts": {
                "before": {"entries": len(before_rows), "distinct_starts": len({x["start"] for x in before_rows}),
                           "export_functions_with_symbol_at_measured_address": before_exports_addr,
                           "export_functions_with_their_name_in_list": len(before_names & set(tgt_fn)),
                           "export_functions_total": len(tgt_fn)},
                "after": {"entries": a["entries"], "distinct_starts": a["distinct_starts"],
                          "export_functions_with_symbol_at_measured_address": exp_addr_present,
                          "export_functions_with_their_name_in_list": exp_name_at_addr,
                          "export_functions_total": len(tgt_fn)},
                "entries_by_match": dict(mn),
                "entries_by_kind": dict(mk),
                "entries_by_method": dict(mm),
                "entries_by_source_version": dict(mq),
                "entries_by_origin_version": dict(Counter(e["origin_version"] for e in entries)),
                "transferred_exact": sum(1 for e in entries if e["kind"] == "transferred" and e["exact"] is True),
                "transferred_fuzzy": sum(1 for e in entries if e["kind"] == "transferred" and e["exact"] is False),
                "export_aliases": sum(1 for e in entries if e["kind"] == "export-alias"),
                "export_boundary_only": sum(1 for e in entries if e["kind"] == "export-boundary"),
                "boundary_corrections": len(corrections),
                "unresolved_base_groups": len(unresolved),
                "unresolved_base_entries": rep["counts"]["unresolved_entries"],
                "mislabels_dropped": rep["counts"]["mislabels_dropped"],
                "homonym_names": rep["counts"]["homonym_names"],
                "duplicate_names": rep["counts"]["duplicate_names"],
            },
            "validation": {
                "format_ok": all(";" in l and len(l.rstrip("\n").split(";")) == 3 for l in open(syms_path)),
                "sorted_by_start": a["sorted_by_start"],
                "duplicate_name_start": a["duplicate_name_start"],
                "range_valid": a["range_valid"],
                "overlapping_starts": a["overlapping_starts"],
                "overlaps": a["overlaps"],
                "all_export_function_addresses_have_their_export_name":
                    exp_addr_present == len(tgt_fn) and exp_name_at_addr == len(tgt_fn),
                "end_boundary_bad": rep["counts"]["end_boundary_bad"],
            },
            "exports": [{"name": r["name"], "address": hex(int(r["address"], 16)),
                         "symbol_start": hex(next((e["start"] for e in entries if e["name"] == r["name"] and e["start"] == int(r["address"], 16)), -1)),
                         "status": next((e["kind"] for e in entries if e["name"] == r["name"] and e["start"] == int(r["address"], 16)), "MISSING")}
                        for r in tgt_regs if r["kind"] == "function"],
            "exports_without_body_evidence": exp_boundary,
            "object_exports": obj,
            "export_aliases": rep["export_aliases"],
            "mislabels_dropped": rep["mislabels_dropped"],
            "homonyms": rep["homonyms"],
            "unresolved": unresolved,
            "entries": entries,
        }
        out_rep = "%s/ags2_decomp/%s/orig/ac_symbols_report.json" % (ROOT, d)
        json.dump(report_out, open(out_rep, "w"), indent=1)

        prev_map = {(e["name"], e["start"]): e["origin_version"] for e in entries}

        summaries[ver] = report_out
        print("== %s: before %d entries/%d starts/%d exports-with-symbol -> after %d entries/%d starts; exports %d/%d at measured address (%d name-exact); exact %d fuzzy %d alias %d boundary %d; corrections %d; unresolved %d"
              % (ver, len(before_rows), len({x["start"] for x in before_rows}), before_exports_addr,
                 a["entries"], a["distinct_starts"], exp_addr_present, len(tgt_fn), exp_name_at_addr,
                 report_out["counts"]["transferred_exact"], report_out["counts"]["transferred_fuzzy"],
                 report_out["counts"]["export_aliases"], report_out["counts"]["export_boundary_only"],
                 len(corrections), len(unresolved)))
        print("   by_method", dict(mm))
        print("   validation", {k: v for k, v in report_out["validation"].items() if k != "overlaps"})
        if corrections:
            print("   corrections:", corrections)

    with open(WORK + "/final_summary.json", "w") as fh:
        json.dump({v: {"counts": s["counts"], "validation": s["validation"],
                       "exports_without_body_evidence": s["exports_without_body_evidence"],
                       "unresolved_names": [u["names"] for u in s["unresolved"]]}
                   for v, s in summaries.items()}, fh, indent=1)
    print("wrote final_summary.json")


if __name__ == "__main__":
    main()
