#!/usr/bin/env python3
"""Verified symbol transfer between two AGS engine images (2.06 -> 2.07 -> 2.20 -> 2.50).

Matching evidence, in priority order:
  1. export-anchor: the base symbol starts exactly at a base script-export
     implementation address; the target export table gives the same export's
     target address (measured from the registration stream).  The identity is
     grounded in the export table, not in code similarity.  Boundaries come
     from the matched instruction window (exact) or from the function-end rule
     validated on the 2.06 list.
  2. exact: normalised instruction sequence occurs in the resynchronised
     target stream; ambiguous occurrences are disambiguated by monotonic
     bounds between already resolved neighbours (exact-monotonic) and then
     by order-preserving assignment inside one anchored interval (exact-order).
  3. fuzzy: similarity >= threshold at a known function start inside the
     same bounds, boundary ending on the ret that maximises similarity.
  4. export-boundary: a target export whose function has no transferred
     name yet gets its measured start and a boundary from the end rule.

Usage:
  xfer.py --base-version 2.06 --base-coff ... --base-symbols ...
          --target-version 2.07 --target-stream stream_207.json
          --target-image unpacked/ags-207/ac.coff
          --out-symbols out.txt --out-report out.json [--fuzzy-min 0.85]
"""
import argparse, bisect, difflib, json, sys
from collections import Counter

sys.path.insert(0, "/workspace/tools")
import symtransfer as st

SEP = "\x1f"


def load_stream(path):
    d = json.load(open(path))
    addrs = [x[0] for x in d["stream"]]
    toks = [x[1] for x in d["stream"]]
    return d, addrs, toks


def contiguous(addrs, i, n):
    for j in range(i, i + n - 1):
        if addrs[j + 1] - addrs[j] > 15:
            return False
    return True


def base_seq(img, vma, tsz, start, end):
    return [st.normalise(t, vma, tsz) for _, t in st.disassemble_range(img, start, end)]


def find_next_prologue(img_path, tvma, tsz, toff, start, min_gap=4, cache={}):
    """Address of the next function prologue (55 89 e5 = push ebp; mov ebp,esp)."""
    key = (img_path, start)
    if key in cache:
        return cache[key]
    d = open(img_path, "rb").read()
    o = toff + (start - tvma)
    end = toff + tsz
    p = o + min_gap
    res = None
    while True:
        i = d.find(b"\x55\x89\xe5", p, end)
        if i < 0:
            break
        addr = tvma + (i - toff)
        r = st.disassemble_range(img_path, addr, addr + 4)
        if r and r[0][0] == addr and r[0][1].startswith("push ebp"):
            res = addr
            break
        p = i + 1
    cache[key] = res
    return res


def export_function_end(img_path, tvma, tsz, toff, start, cache={}):
    """Function end when only the start is known (measured export address).

    End = last ret before the next function prologue found in the raw bytes.
    Validated on the 614 2.06 symbols: 588/614 (95.8%) reproduce the recorded end.
    """
    key = (img_path, start)
    if key in cache:
        return cache[key]
    F = find_next_prologue(img_path, tvma, tsz, toff, start, 4)
    if F is None:
        F = tvma + tsz
    ins = st.disassemble_range(img_path, start, F - 1)
    rets = [a for a, t in ins if t.split()[0] in ("ret", "retf", "iret")]
    if rets:
        res = (rets[-1], "next-prologue+last-ret")
    elif ins:
        # no ret (a thunk ending in jmp, or a noreturn function): drop trailing
        # alignment padding (nop / lea esi,[esi] / mov esi,esi) from the end
        PAD = ("nop", "lea esi,[esi+0x0]", "lea esi,[esi]", "mov esi,esi", "xchg ax,ax")
        k = len(ins) - 1
        while k > 0 and ins[k][1] in PAD:
            k -= 1
        res = (ins[k][0], "next-prologue+last-insn(no-ret)")
    else:
        res = (start, "single-insn")
    cache[key] = res
    return res


class Matcher:
    def __init__(self, addrs, toks, anchors):
        self.addrs = addrs
        self.toks = toks
        self.pos = {a: i for i, a in enumerate(addrs)}
        self.anchors = sorted(anchors)
        self.idx4 = {}
        self.idx1 = {}
        for i in range(len(toks)):
            self.idx1.setdefault(toks[i], []).append(i)
            if i + 4 <= len(toks):
                k = SEP.join(toks[i:i + 4])
                self.idx4.setdefault(k, []).append(i)

    def exact_cands(self, seq):
        n = len(seq)
        if not seq:
            return []
        if n >= 4:
            cands = self.idx4.get(SEP.join(seq[:4]), [])
        else:
            cands = self.idx1.get(seq[0], [])
        out = []
        for i in cands:
            if i + n > len(self.toks):
                continue
            if self.toks[i:i + n] == seq and contiguous(self.addrs, i, n):
                out.append(i)
        return out

    def fuzzy_best(self, seq, cand_starts, max_extra=30):
        """Return (best_tuple, second_best_ratio) across distinct candidate starts.

        best_tuple = (ratio, stream_index, end_index); the per-start score is
        the best ratio over ret-bounded windows at that start.
        """
        n = len(seq)
        per_start = []
        sm = difflib.SequenceMatcher(None, seq, None, autojunk=False)
        for c in cand_starts:
            i = self.pos.get(c)
            if i is None:
                continue
            if self.toks[i] != seq[0]:
                continue
            if n >= 2 and i + 1 < len(self.toks) and self.toks[i + 1] != seq[1]:
                continue
            k = bisect.bisect_right(self.anchors, c)
            nxt = self.anchors[k] if k < len(self.anchors) else self.addrs[-1] + 1
            lim = i
            while lim < len(self.toks) and self.addrs[lim] < nxt and lim < i + n + max_extra:
                lim += 1
            starts_try = max(i + max(2, n - 8), i + 1)
            ends = [r for r in range(starts_try, lim) if self.toks[r].split()[0] in ("ret", "retf", "iret")]
            if i + n <= lim and (not ends or i + n - 1 not in ends):
                ends.append(i + n - 1)
            if len(ends) > 14:
                ends = sorted(ends, key=lambda r: abs((r - i + 1) - n))[:14]
            best_here = None
            for r in ends:
                sm.set_seq2(self.toks[i:r + 1])
                ratio = sm.ratio()
                if best_here is None or ratio > best_here[0]:
                    best_here = (ratio, i, r)
            if best_here is not None:
                per_start.append(best_here)
        if not per_start:
            return None, None
        per_start.sort(key=lambda x: x[0], reverse=True)
        second = per_start[1][0] if len(per_start) > 1 else None
        return per_start[0], second


def accept_fuzzy(ratio, margin, fuzzy_min):
    """Acceptance rule for a fuzzy transfer.

    * ratio >= fuzzy_min (0.85) with either a unique candidate (margin None)
      or a clear margin (>= 0.03);
    * or ratio >= 0.80 with a clear margin (>= 0.10): a function that changed
      modestly but is unambiguously the best function start inside the bounds.
    """
    if margin is None:
        return ratio >= max(fuzzy_min, 0.85)
    if ratio >= fuzzy_min and margin >= 0.03:
        return True
    if ratio >= 0.80 and margin >= 0.10:
        return True
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base-version", required=True)
    ap.add_argument("--base-coff", required=True)
    ap.add_argument("--base-symbols", required=True)
    ap.add_argument("--target-version", required=True)
    ap.add_argument("--target-stream", required=True)
    ap.add_argument("--target-image", required=True)
    ap.add_argument("--out-symbols", required=True)
    ap.add_argument("--out-report", required=True)
    ap.add_argument("--fuzzy-min", type=float, default=0.85)
    args = ap.parse_args()

    chain = json.load(open("/workspace/research/export_chain.json"))["versions"]
    base_regs = chain[args.base_version]["registrations"]
    tgt_regs = chain[args.target_version]["registrations"]
    base_exports = {r["name"]: int(r["address"], 16) for r in base_regs if r["kind"] == "function"}
    tgt_exports = {r["name"]: int(r["address"], 16) for r in tgt_regs if r["kind"] == "function"}
    base_export_by_addr = {v: k for k, v in base_exports.items()}
    if len(base_export_by_addr) != len(base_exports):
        raise SystemExit("duplicate base export addresses")
    if len(set(tgt_exports.values())) != len(tgt_exports):
        raise SystemExit("duplicate target export addresses")

    bsecs = st.sections(args.base_coff)
    btsz, btvma, _ = bsecs[".text"]
    tsecs = st.sections(args.target_image)
    ttsz, ttvma, ttoff = tsecs[".text"]

    sd, addrs, toks = load_stream(args.target_stream)
    stream_anchors = sd["anchors"]

    entries = []
    for line in open(args.base_symbols):
        line = line.strip()
        if not line or ";" not in line:
            continue
        n, s, e = line.split(";")[:3]
        entries.append((n, int(s), int(e)))
    entries.sort(key=lambda x: (x[1], x[2]))
    groups = []
    for n, s, e in entries:
        if groups and groups[-1]["start"] == s and groups[-1]["end"] == e:
            groups[-1]["names"].append(n)
        else:
            groups.append({"names": [n], "start": s, "end": e})
    for g in groups:
        g["seq"] = base_seq(args.base_coff, btvma, btsz, g["start"], g["end"])
        g["n"] = len(g["seq"])
        g["method"] = None
        g["assign"] = None
        g["quality"] = None
        g["notes"] = []

    fuzzy_starts = sorted(set(stream_anchors) | set(tgt_exports.values()))
    m = Matcher(addrs, toks, stream_anchors)

    assigned = {}
    used = {}

    def try_assign(gi, si, method, quality, note=""):
        if si in used and used[si] != gi:
            return False
        if gi in assigned and assigned[gi] != si:
            return False
        assigned[gi] = si
        used[si] = gi
        g = groups[gi]
        g["assign"] = si
        g["method"] = method
        g["quality"] = quality
        if note:
            g["notes"].append(note)
        return True

    # ---- phase 0: export anchors (base export address -> target export address)
    export_anchor_log = []
    for gi, g in enumerate(groups):
        E = base_export_by_addr.get(g["start"])
        if not E:
            continue
        A = tgt_exports.get(E)
        if A is None:
            g["notes"].append("base export %s removed in %s" % (E, args.target_version))
            continue
        si = m.pos.get(A)
        if si is None:
            g["notes"].append("target export %s address 0x%x not decoded" % (E, A))
            continue
        end_addr, rule = export_function_end(args.target_image, ttvma, ttsz, ttoff, A)
        ri = m.pos.get(end_addr)
        if ri is None or ri < si:
            # fall back to the instruction just before the next prologue, if decoded
            ri2 = bisect.bisect_left(addrs, end_addr) - 1
            if ri2 > si:
                ri = ri2
                end_addr = addrs[ri]
            else:
                g["notes"].append("export %s end 0x%x not decodable" % (E, end_addr))
                continue
        tseq = toks[si:ri + 1]
        exact = (tseq == g["seq"])
        ratio = 1.0 if exact else difflib.SequenceMatcher(None, g["seq"], tseq, autojunk=False).ratio()
        method = "export-anchor-exact" if exact else "export-anchor-fuzzy"
        if try_assign(gi, si, method, round(ratio, 4),
                      "base export %s -> target 0x%x; end by %s" % (E, A, rule)):
            g["end_idx"] = ri
            g["export_name"] = E
            export_anchor_log.append((g["names"][0], E, hex(A), method, round(ratio, 3), g["n"], ri - si + 1))

    # ---- phase 1: exact candidates ------------------------------------------
    for g in groups:
        if g["assign"] is None:
            g["cands"] = m.exact_cands(g["seq"])
        else:
            g["cands"] = []
    for gi, g in enumerate(groups):
        if gi in assigned:
            continue
        if len(g["cands"]) == 1:
            try_assign(gi, g["cands"][0], "exact", 1.0)

    def bounds(gi):
        lo = hi = None
        for j in range(gi - 1, -1, -1):
            if j in assigned:
                lo = assigned[j]
                break
        for j in range(gi + 1, len(groups)):
            if j in assigned:
                hi = assigned[j]
                break
        return lo, hi

    # ---- phase 2: monotonic disambiguation ---------------------------------
    changed = True
    while changed:
        changed = False
        for gi, g in enumerate(groups):
            if gi in assigned or len(g["cands"]) < 2:
                continue
            lo, hi = bounds(gi)
            filt = [c for c in g["cands"] if (lo is None or c > lo) and (hi is None or c < hi) and (c not in used)]
            if len(filt) == 1:
                if try_assign(gi, filt[0], "exact-monotonic", 1.0, "unique inside neighbour bounds"):
                    changed = True

    # ---- phase 3: order-preserving assignment inside one anchored interval --
    still = [gi for gi, g in enumerate(groups) if gi not in assigned and len(g["cands"]) > 1]
    by_interval = {}
    for gi in still:
        by_interval.setdefault(bounds(gi), []).append(gi)
    for (lo, hi), gis in by_interval.items():
        gis.sort()
        last = lo if lo is not None else -1
        trial = []
        ok = True
        for gi in gis:
            cands = sorted(c for c in groups[gi]["cands"]
                           if c > last and (hi is None or c < hi) and c not in used)
            if not cands:
                ok = False
                break
            c = cands[0]
            trial.append((gi, c))
            last = c
        if ok and trial:
            for gi, c in trial:
                try_assign(gi, c, "exact-order", 1.0, "order-preserving within anchored interval")

    # ---- phase 4: fuzzy ----------------------------------------------------
    fuzzy_log = []
    for gi, g in enumerate(groups):
        if gi in assigned:
            continue
        lo, hi = bounds(gi)
        lo_addr = addrs[lo] if lo is not None else -1
        hi_addr = addrs[hi] if hi is not None else 1 << 31
        if lo_addr >= hi_addr:
            # the two bounding anchors are themselves in inverted order (the libc
            # link order changed): use the whole image instead of an empty window
            g["notes"].append("bounds inverted (0x%x > 0x%x); unbounded fuzzy search" % (lo_addr, hi_addr))
            lo_addr, hi_addr = -1, 1 << 31
        used_addrs = set(addrs[u] for u in used)
        cand_starts = [a for a in fuzzy_starts if lo_addr < a < hi_addr and a not in used_addrs]
        if not cand_starts or g["n"] < 4:
            g["method"] = "unresolved"
            continue
        best, second = m.fuzzy_best(g["seq"], cand_starts)
        if best is None:
            g["method"] = "unresolved"
            continue
        ratio, si, ri = best
        margin = round(ratio - second, 4) if second is not None else None
        g["fuzzy_best"] = {"ratio": round(ratio, 4), "second": round(second, 4) if second is not None else None,
                           "margin": margin, "addr": hex(addrs[si]), "ninsn_target": ri - si + 1}
        fuzzy_log.append([g["names"][0], round(ratio, 3), hex(addrs[si]), g["n"], ri - si + 1,
                          round(second, 3) if second is not None else None])
        if accept_fuzzy(ratio, margin, args.fuzzy_min) and si not in used:
            if try_assign(gi, si, "fuzzy", round(ratio, 4),
                          "best similarity over ret-bounded windows at function starts (margin %s)" % margin):
                g["end_idx"] = ri
        else:
            g["method"] = "unresolved"

    # ---- build transferred entries -----------------------------------------
    out = []
    mislabels = []
    for gi, g in enumerate(groups):
        if gi not in assigned:
            continue
        si = assigned[gi]
        if g["method"] == "fuzzy" or g["method"] == "export-anchor-fuzzy":
            ri = g.get("end_idx", si + g["n"] - 1)
        elif g["method"].startswith("export-anchor"):
            ri = g["end_idx"]
        else:
            ri = si + g["n"] - 1
        tstart, tend = addrs[si], addrs[ri]
        names = []
        for nm in g["names"]:
            # a base name that is itself a different export's name is a resolver
            # mislabel; when the function is export-anchored to export E, keep E only
            if g.get("export_name") and nm in tgt_exports and tgt_exports[nm] != tstart:
                mislabels.append({"base_name": nm, "base_start": hex(g["start"]),
                                  "export_anchor": g["export_name"], "target_start": hex(tstart),
                                  "other_export_address": hex(tgt_exports[nm])})
                continue
            names.append(nm)
        for nm in names:
            out.append({
                "name": nm, "start": tstart, "end": tend,
                "kind": "transferred",
                "source_version": args.base_version,
                "method": g["method"], "quality": g["quality"],
                "exact": g["method"] in ("exact", "exact-monotonic", "exact-order", "export-anchor-exact"),
                "base_start": g["start"], "base_end": g["end"],
                "base_insns": g["n"], "target_insns": ri - si + 1,
                "export_name_of_target": g.get("export_name"),
                "note": "; ".join(g["notes"]),
            })

    # ---- export merge ------------------------------------------------------
    by_start = {}
    for e in out:
        by_start.setdefault(e["start"], []).append(e)
    conflicts = []
    aliases = []
    export_syms = []
    for r in tgt_regs:
        if r["kind"] != "function":
            continue
        name, addr = r["name"], int(r["address"], 16)
        ex = by_start.get(addr)
        if ex:
            if any(x["name"] == name for x in ex):
                for x in ex:
                    if x["name"] == name:
                        x["export_name_of_target"] = name
                export_syms.append({"name": name, "addr": hex(addr), "status": "confirmed",
                                    "names": sorted(set(x["name"] for x in ex))})
            else:
                base_ex = ex[0]
                fields = ("exact", "quality")
                aliases.append({"name": name, "addr": hex(addr),
                                "transferred_names": sorted(set(x["name"] for x in ex)),
                                "exact": base_ex["exact"], "quality": base_ex["quality"]})
                out.append({
                    "name": name, "start": addr, "end": base_ex["end"],
                    "kind": "export-alias",
                    "source_version": args.target_version,
                    "method": "export-alias", "quality": base_ex["quality"],
                    "exact": base_ex["exact"],
                    "note": "script export name for transferred " + ",".join(sorted(set(x["name"] for x in ex))),
                })
                export_syms.append({"name": name, "addr": hex(addr), "status": "alias",
                                    "names": sorted(set(x["name"] for x in ex))})
        else:
            end_addr, rule = export_function_end(args.target_image, ttvma, ttsz, ttoff, addr)
            out.append({
                "name": name, "start": addr, "end": end_addr,
                "kind": "export-boundary",
                "source_version": args.target_version,
                "method": "export-boundary", "quality": None, "exact": None,
                "note": "registered export address; end by " + rule,
            })
            export_syms.append({"name": name, "addr": hex(addr), "status": "boundary-only",
                                "boundary": rule, "end": hex(end_addr)})

    # homonyms: transferred name equals a target export name but sits elsewhere
    homonyms = []
    for e in out:
        if e["kind"] == "transferred" and e["name"] in tgt_exports and e["start"] != tgt_exports[e["name"]]:
            homonyms.append({"name": e["name"], "start": hex(e["start"]),
                             "export_address": hex(tgt_exports[e["name"]])})
            e["note"] = (e["note"] + "; " if e["note"] else "") + \
                "same name as export registered at 0x%x" % tgt_exports[e["name"]]

    # ---- validation pass ---------------------------------------------------
    seen = set()
    clean = []
    for e in sorted(out, key=lambda x: (x["start"], x["name"])):
        key = (e["name"], e["start"])
        if key in seen:
            continue
        seen.add(key)
        clean.append(e)
    out_sorted = sorted(clean, key=lambda x: (x["start"], x["name"]))
    seen_starts = {}
    for e in out_sorted:
        seen_starts.setdefault(e["start"], e["end"])
    overlaps = []
    last_end = -1
    last_start = None
    for s in sorted(seen_starts):
        eend = seen_starts[s]
        if s <= last_end:
            overlaps.append((hex(s), hex(last_start), hex(last_end)))
        if eend > last_end:
            last_end = eend
            last_start = s
    end_bad = []
    for e in out_sorted:
        if e["start"] not in m.pos:
            end_bad.append((e["name"], hex(e["start"]), "start-not-in-stream"))
        if e["end"] not in m.pos:
            end_bad.append((e["name"], hex(e["start"]), hex(e["end"]), "end-not-in-stream"))
        if e["end"] < e["start"]:
            end_bad.append((e["name"], hex(e["start"]), hex(e["end"]), "end<start"))
    # duplicate names: allowed for homonyms/aliases, but report
    name_count = Counter(e["name"] for e in out_sorted)

    with open(args.out_symbols, "w") as fh:
        for e in out_sorted:
            fh.write("%s;%d;%d\n" % (e["name"], e["start"], e["end"]))

    meth = Counter(e["method"] for e in out_sorted)
    transfer_methods = ("export-anchor-exact", "export-anchor-fuzzy", "exact",
                        "exact-monotonic", "exact-order", "fuzzy")
    report = {
        "base_version": args.base_version,
        "target_version": args.target_version,
        "target_image": args.target_image,
        "target_stream": args.target_stream,
        "base_symbols_file": args.base_symbols,
        "fuzzy_min": args.fuzzy_min,
        "counts": {
            "base_entries": len(entries),
            "base_groups": len(groups),
            "transferred_entries": sum(1 for e in out_sorted if e["method"] in transfer_methods),
            "transferred_groups": sum(1 for gi in assigned),
            "output_entries": len(out_sorted),
            "distinct_starts": len(seen_starts),
            "methods": dict(meth),
            "unresolved_groups": sum(1 for g in groups if g.get("method") in (None, "unresolved")),
            "unresolved_entries": sum(len(g["names"]) for g in groups
                                      if g.get("method") in (None, "unresolved")),
            "export_functions": sum(1 for r in tgt_regs if r["kind"] == "function"),
            "export_addrs_with_symbol": sum(1 for x in export_syms if x["addr"] and int(x["addr"], 16) in seen_starts),
            "export_confirmed": sum(1 for x in export_syms if x["status"] == "confirmed"),
            "export_aliases": sum(1 for x in export_syms if x["status"] == "alias"),
            "export_boundary_only": sum(1 for x in export_syms if x["status"] == "boundary-only"),
            "name_conflicts_aliased": len(aliases),
            "mislabels_dropped": len(mislabels),
            "homonym_names": len(homonyms),
            "duplicate_names": sum(1 for k, v in name_count.items() if v > 1),
            "overlapping_starts": len(overlaps),
            "end_boundary_bad": len(end_bad),
        },
        "overlaps": overlaps[:50],
        "end_boundary_bad": end_bad[:50],
        "export_decisions": export_syms,
        "export_aliases": aliases,
        "mislabels_dropped": mislabels,
        "homonyms": homonyms,
        "export_anchor_log": export_anchor_log,
        "fuzzy_candidates_log": fuzzy_log,
        "entries": out_sorted,
        "unresolved": [
            {"names": g["names"], "base_start": g["start"], "base_end": g["end"],
             "base_insns": g["n"], "exact_candidates": len(g.get("cands", [])),
             "fuzzy_best": g.get("fuzzy_best"), "notes": g["notes"]}
            for g in groups if g.get("method") in (None, "unresolved")
        ],
    }
    json.dump(report, open(args.out_report, "w"), indent=1)

    print("base entries %d -> %d groups; output entries %d, distinct starts %d"
          % (len(entries), len(groups), len(out_sorted), len(seen_starts)))
    for k in sorted(meth):
        print("   %-24s %d" % (k, meth[k]))
    print("unresolved groups %d (entries %d); export fns %d covered %d (confirmed %d alias %d boundary %d)"
          % (report["counts"]["unresolved_groups"], report["counts"]["unresolved_entries"],
             report["counts"]["export_functions"], report["counts"]["export_addrs_with_symbol"],
             report["counts"]["export_confirmed"], report["counts"]["export_aliases"],
             report["counts"]["export_boundary_only"]))
    print("mislabels dropped %d; homonyms %d; overlaps %d; end_bad %d"
          % (len(mislabels), len(homonyms), len(overlaps), len(end_bad)))


if __name__ == "__main__":
    main()
