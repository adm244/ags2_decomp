#!/usr/bin/env python3
"""Independent verification of the three delivered symbol lists."""
import json, random, subprocess, sys, hashlib
from collections import Counter

sys.path.insert(0, "/workspace/tools")
import symtransfer as st

ROOT = "/workspace"
CHAIN = json.load(open(ROOT + "/research/export_chain.json"))["versions"]
VERS = [("207", "2.07", "ags207"), ("220", "2.20", "ags220"), ("250", "2.50", "ags250")]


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
        ins = st.disassemble(img)
        ins_addrs = set(a for a, _ in ins)
        # 1. in-range and sorted
        bad_range = [r for r in syms if not (tvma <= r["start"] <= r["end"] < tend)]
        sorted_ok = all(syms[i]["start"] <= syms[i + 1]["start"] for i in range(len(syms) - 1))
        # 2. non-overlap on distinct starts
        starts = {}
        for r in syms:
            starts.setdefault(r["start"], max(x["end"] for x in syms if x["start"] == r["start"]))
        ov = 0
        last = -1
        for s in sorted(starts):
            if s <= last:
                ov += 1
            last = max(last, starts[s])
        # 3. exports: name + address present
        fns = [(r["name"], int(r["address"], 16)) for r in CHAIN[ver]["registrations"] if r["kind"] == "function"]
        exp_ok = sum(1 for n, a in fns if any(r["name"] == n and r["start"] == a for r in syms))
        exp_addr_covered = sum(1 for n, a in fns if a in starts)
        # 4. instruction-level spot check on every export and 60 random entries
        random.seed(7)
        sample = [r for r in syms if r["start"] in {a for _, a in fns}]
        sample += random.sample(syms, min(60, len(syms)))
        end_bad = []
        start_not_prologue = []
        for r in sample:
            rng = st.disassemble_range(img, r["start"], r["end"])
            if not rng:
                end_bad.append((r["name"], hex(r["start"]), hex(r["end"]), "empty"))
                continue
            if rng[-1][0] != r["end"]:
                # end address not an instruction start in this range
                end_bad.append((r["name"], hex(r["start"]), hex(r["end"]), "end != last decoded", hex(rng[-1][0])))
            mnem = rng[-1][1].split()[0]
            if mnem not in ("ret", "jmp", "retf", "iret"):
                end_bad.append((r["name"], hex(r["start"]), hex(r["end"]), "last insn " + rng[-1][1][:30]))
            if not rng[0][1].startswith("push ebp"):
                start_not_prologue.append((r["name"], hex(r["start"]), rng[0][1][:30]))
        # 5. spot check exact entries: re-disassemble base range and target range and compare normalised
        exact_entries = [e for e in rep["entries"] if e["kind"] == "transferred" and e.get("exact") and e["method"] in ("exact", "exact-monotonic", "exact-order")]
        random.seed(11)
        mism = []
        for e in random.sample(exact_entries, min(80, len(exact_entries))):
            bver = rep["provenance"]["base_version"]
            bimg = {"2.06": ROOT + "/ags2_decomp/ags206/orig/ac.coff",
                    "2.07": ROOT + "/ags2_decomp/ags207/orig/ac.coff",
                    "2.20": ROOT + "/ags2_decomp/ags220/orig/ac.coff"}[bver]
            bs = st.sections(bimg); bsz, bv, _ = bs[".text"]
            bseq = [st.normalise(t, bv, bsz) for _, t in st.disassemble_range(bimg, e["base_start"], e["base_end"])]
            tseq = [st.normalise(t, tvma, tsz) for _, t in st.disassemble_range(img, e["start"], e["end"])]
            if bseq != tseq:
                mism.append((e["name"], hex(e["base_start"]), hex(e["start"]), len(bseq), len(tseq)))
        result = {
            "entries": len(syms), "distinct_starts": len(starts),
            "sorted_by_start": sorted_ok, "out_of_text_range": len(bad_range),
            "overlapping_starts": ov,
            "export_fns": len(fns), "export_name_and_address_present": exp_ok,
            "export_address_covered_by_some_symbol": exp_addr_covered,
            "sampled_entries": len(sample), "end_boundary_bad": len(end_bad), "end_bad_detail": end_bad[:10],
            "sampled_start_not_push_ebp": len(start_not_prologue), "start_detail": start_not_prologue[:10],
            "exact_spotcheck": len(exact_entries), "exact_spotcheck_sampled": min(80, len(exact_entries)),
            "exact_spotcheck_mismatch": len(mism), "mismatch_detail": mism[:10],
            "symbols_md5": hashlib.md5(open(ROOT + "/ags2_decomp/%s/orig/ac_symbols.txt" % d, "rb").read()).hexdigest(),
        }
        summary[ver] = result
        print("==", ver, json.dumps({k: v for k, v in result.items() if not k.endswith("detail")}))
        if end_bad:
            print("   end_bad:", end_bad[:8])
        if start_not_prologue:
            print("   start_not_prologue:", start_not_prologue[:8])
        if mism:
            print("   exact mismatch:", mism[:5])
    json.dump(summary, open(ROOT + "/work/symtransfer_ext/verify_final.json", "w"), indent=1)


if __name__ == "__main__":
    main()
