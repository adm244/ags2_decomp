#!/usr/bin/env python3
"""Independent verification of the three delivered symbol lists."""
import json, random, sys, hashlib
from collections import Counter

sys.path.insert(0, "/workspace/tools")
import symtransfer as st

ROOT = "/workspace"
CHAIN = json.load(open(ROOT + "/research/export_chain.json"))["versions"]
VERS = [("207", "2.07", "ags207"), ("220", "2.20", "ags220"), ("250", "2.50", "ags250")]
ALLOWED = ("ret", "jmp", "retf", "iret", "call")


def parse(path):
    rows = []
    for i, l in enumerate(open(path), 1):
        l = l.strip()
        if not l:
            continue
        p = l.split(";")
        assert len(p) == 3, (path, i, l)
        rows.append({"name": p[0], "start": int(p[1]), "end": int(p[2])})
    return rows


def main():
    summary = {}
    for key, ver, d in VERS:
        img = ROOT + "/ags2_decomp/%s/orig/ac.coff" % d
        syms = parse(ROOT + "/ags2_decomp/%s/orig/ac_symbols.txt" % d)
        rep = json.load(open(ROOT + "/ags2_decomp/%s/orig/ac_symbols_report.json" % d))
        secs = st.sections(img)
        tsz, tvma, _ = secs[".text"]
        tend = tvma + tsz
        bad_range = [r for r in syms if not (tvma <= r["start"] <= r["end"] < tend)]
        sorted_ok = all(syms[i]["start"] <= syms[i + 1]["start"] for i in range(len(syms) - 1))
        # distinct-start extents & overlap
        starts = {}
        for r in syms:
            starts[r["start"]] = max(starts.get(r["start"], -1), r["end"])
        ov = 0
        last = -1
        for s in sorted(starts):
            if s <= last:
                ov += 1
            last = max(last, starts[s])
        # aliases share the range
        alias_bad = 0
        for e in rep["entries"]:
            if e["kind"] == "export-alias":
                same = [r for r in syms if r["start"] == e["start"]]
                if not any(r["name"] != e["name"] for r in same):
                    alias_bad += 1
        # exports
        fns = [(r["name"], int(r["address"], 16)) for r in CHAIN[ver]["registrations"] if r["kind"] == "function"]
        exp_ok = sum(1 for n, a in fns if any(r["name"] == n and r["start"] == a for r in syms))
        # end-instruction check over EVERY distinct (start,end)
        end_mn = Counter()
        end_bad = []
        seen = set()
        for r in syms:
            k = (r["start"], r["end"])
            if k in seen:
                continue
            seen.add(k)
            rr = st.disassemble_range(img, r["end"], r["end"] + 15)
            m = rr[0][1].split()[0] if rr and rr[0][0] == r["end"] else "??"
            end_mn[m] += 1
            if m not in ALLOWED:
                end_bad.append((r["name"], hex(r["start"]), hex(r["end"]), m))
        # start-instruction check: first instruction at start decodes
        start_bad = []
        for r in syms:
            rr = st.disassemble_range(img, r["start"], r["start"] + 15)
            if not rr or rr[0][0] != r["start"]:
                start_bad.append((r["name"], hex(r["start"])))
        # exact spot-check: base seq == target seq
        exact_entries = [e for e in rep["entries"] if e["kind"] == "transferred" and e.get("exact")
                         and e["method"] in ("exact", "exact-monotonic", "exact-order")]
        bver = rep["provenance"]["base_version"]
        bimg = {"2.06": ROOT + "/ags2_decomp/ags206/orig/ac.coff",
                "2.07": ROOT + "/ags2_decomp/ags207/orig/ac.coff",
                "2.20": ROOT + "/ags2_decomp/ags220/orig/ac.coff"}[bver]
        bs = st.sections(bimg); bsz, bv, _ = bs[".text"]
        random.seed(11)
        mism = []
        for e in random.sample(exact_entries, min(120, len(exact_entries))):
            bseq = [st.normalise(t, bv, bsz) for _, t in st.disassemble_range(bimg, e["base_start"], e["base_end"])]
            tseq = [st.normalise(t, tvma, tsz) for _, t in st.disassemble_range(img, e["start"], e["end"])]
            if bseq != tseq:
                mism.append((e["name"], hex(e["base_start"]), hex(e["start"]), len(bseq), len(tseq)))
        result = {
            "entries": len(syms), "distinct_starts": len(starts),
            "sorted_by_start": sorted_ok, "out_of_text_range": len(bad_range),
            "overlapping_starts": ov, "alias_range_mismatch": alias_bad,
            "export_fns": len(fns), "export_name_and_address_present": exp_ok,
            "end_mnemonic_counts": dict(end_mn), "end_not_ret_jmp_call": len(end_bad),
            "end_bad_detail": end_bad[:15],
            "start_not_decoded": len(start_bad), "start_bad_detail": start_bad[:15],
            "exact_spotcheck": len(exact_entries),
            "exact_spotcheck_sampled": min(120, len(exact_entries)),
            "exact_spotcheck_mismatch": len(mism), "mismatch_detail": mism[:10],
            "symbols_md5": hashlib.md5(open(ROOT + "/ags2_decomp/%s/orig/ac_symbols.txt" % d, "rb").read()).hexdigest(),
        }
        summary[ver] = result
        print("==", ver, json.dumps({k: v for k, v in result.items() if not k.endswith("detail")}))
        if end_bad:
            print("   end_bad:", end_bad[:10])
        if start_bad:
            print("   start_bad:", start_bad[:10])
        if mism:
            print("   exact mismatch:", mism[:5])
    json.dump(summary, open(ROOT + "/work/symtransfer_ext/verify_final.json", "w"), indent=1)


if __name__ == "__main__":
    main()
