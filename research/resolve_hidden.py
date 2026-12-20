import re, json, subprocess, collections

REPO = "/workspace/ags2_decomp"
CFG = {
    "2.20": {"coff": REPO + "/ags220/orig/ac.coff", "syms": REPO + "/ags220/orig/ac_symbols.txt", "text": (0x10f8, 0x10f8 + 0xa4f08)},
    "2.50": {"coff": REPO + "/ags250/orig/ac.coff", "syms": REPO + "/ags250/orig/ac_symbols.txt", "text": (0x1120, 0x1120 + 0x1390e0)},
}
INS_RE = re.compile(r'^\s+([0-9a-f]+):\t([0-9a-f ]+?)(?:\s*\t(.*))?$')
_dcache = {}
def disasm(coff, start, stop):
    key = (coff, start, stop)
    if key in _dcache: return _dcache[key]
    r = subprocess.run(["objdump", "-d", "-M", "intel", f"--start-address={start}", f"--stop-address={stop}", coff], capture_output=True, text=True)
    insns = []
    in_text = False
    for line in r.stdout.splitlines():
        if line.startswith("Disassembly of section"):
            in_text = line.strip().endswith(".text:"); continue
        if not in_text: continue
        m = INS_RE.match(line)
        if not m: continue
        addr = int(m.group(1), 16); text = (m.group(3) or "").strip()
        if not text or text.startswith("."): continue
        parts = text.split(None, 1)
        insns.append((addr, parts[0], parts[1] if len(parts)>1 else "", text))
    _dcache[key] = insns
    return insns

def load_syms(path):
    out=[]
    for line in open(path):
        line=line.strip()
        if not line: continue
        name,s,e = line.rsplit(";",2)
        out.append((name,int(s),int(e)))
    return out

def first_ret_end(coff, start, limit):
    insns = disasm(coff, start, limit)
    insns = [x for x in insns if x[0] >= start]
    if not insns or insns[0][0] != start:
        return None, 0, None
    for a,m,ops,t in insns:
        if m.startswith("ret"):
            return a, len([x for x in insns if x[0] <= a]), t
    return None, len(insns), None

for ver,cfg in CFG.items():
    coff=cfg["coff"]; syms=load_syms(cfg["syms"]); tmin,tmax=cfg["text"]
    # validate heuristic on covered unique starts
    starts = sorted(set(s for _,s,_ in syms))
    import bisect
    ok=bad=0; badex=[]
    for name,s,e in syms:
        if e-s>400: continue
        i=bisect.bisect_right(starts, s)
        limit = starts[i] if i < len(starts) and starts[i] > s else tmax
        lim = min(limit, tmax)
        end,cnt,txt = first_ret_end(coff, s, lim)
        if end == e: ok+=1
        else:
            bad+=1
            if len(badex)<8: badex.append((name,s,e,end,cnt))
    print(f"=== {ver} heuristic validation: ok={ok} bad={bad} examples={badex}")
    results=json.load(open(f"/workspace/research/tmp/wrappers_{ver}.json"))
    # inspect wrapper kinds/endings
    jmpw=[w for w,c in results if w["last"].startswith("jmp")]
    indirect=[(w,c) for w,cl in results for c in cl if c.get("addr") is None]
    outside=[(w,c) for w,cl in results for c in cl if c.get("addr") is not None and c["kind"] in ("outside-image","tail-outside-image")]
    print("wrappers ending jmp:", len(jmpw), "unresolved indirect calls:", len(indirect), "outside:", len(outside))
    # dedupe hidden by (wrap_start, wrap_end, callee)
    hidden={}
    for w,cl in results:
        for c in cl:
            if c.get("addr") is not None and c["kind"] in ("direct-in-image","tail-in-image") and not c["covered"]:
                key=(w["start"],w["end"],c["addr"])
                hidden[key]=(w,c)
    print("unique hidden (wrapper-range,callee):", len(hidden))
    rows=[]
    for (ws,we,ca),(w,c) in sorted(hidden.items()):
        i=bisect.bisect_right(starts, ca)
        limit = starts[i] if i < len(starts) and starts[i] > ca else tmax
        end,cnt,txt = first_ret_end(coff, ca, min(limit,tmax))
        rows.append({"wrap_start":ws,"wrap_end":we,"wrap_names":w["names"],"wrap_n":w["raw_count"],
                     "wrap_norm":w["norm_count"],"wrap_last":w["last"],"callee":ca,"callee_end":end,
                     "callee_n":cnt,"callee_last":txt,"kind":c["kind"],"call_site":c["site"]})
    json.dump(rows, open(f"/workspace/research/tmp/hidden_{ver}.json","w"), indent=1)
    # stats by name type
    pref=collections.Counter()
    for r in rows:
        nm=r["wrap_names"][0]
        pref["__sc_" if nm.startswith("__sc_") else ("pair" if len(r["wrap_names"])>1 else "plain")]+=1
    print("name types:", dict(pref))
    # unique callees per version
    uniq=collections.Counter(r["callee"] for r in rows)
    print("unique callees:", len(uniq))
    print("top callees:", [(hex(a),n) for a,n in uniq.most_common(12)])
    # show DisplaySpeech etc
    for r in rows:
        if r["wrap_start"] in (77040, 140796):
            print("TARGET", r)
