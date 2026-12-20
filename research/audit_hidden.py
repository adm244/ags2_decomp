import re, json, subprocess, os, sys

REPO = "/workspace/ags2_decomp"
CFG = {
    "2.20": {"coff": REPO + "/ags220/orig/ac.coff", "syms": REPO + "/ags220/orig/ac_symbols.txt", "text": (0x10f8, 0x10f8 + 0xa4f08)},
    "2.50": {"coff": REPO + "/ags250/orig/ac.coff", "syms": REPO + "/ags250/orig/ac_symbols.txt", "text": (0x1120, 0x1120 + 0x1390e0)},
}

INS_RE = re.compile(r'^\s+([0-9a-f]+):\t([0-9a-f ]+?)(?:\s*\t(.*))?$')

def disasm(coff, start, stop):
    # disassemble [start, stop)
    r = subprocess.run(["objdump", "-d", "-M", "intel", f"--start-address={start}", f"--stop-address={stop}", coff],
                       capture_output=True, text=True)
    insns = []
    in_text = False
    for line in r.stdout.splitlines():
        if line.startswith("Disassembly of section"):
            in_text = line.strip().endswith(".text:")
            continue
        if not in_text:
            continue
        m = INS_RE.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        text = (m.group(3) or "").strip()
        if not text:
            # objdump printed bytes without mnemonic (mid-instruction resync artifact)
            continue
        if text.startswith("."):
            continue
        parts = text.split(None, 1)
        mnem = parts[0]
        ops = parts[1] if len(parts) > 1 else ""
        insns.append((addr, mnem, ops, text))
    return insns

def load_syms(path):
    out = []
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            name, s, e = line.rsplit(";", 2)
            out.append((name, int(s), int(e)))
    return out

def is_nop(mnem, text):
    return mnem == "nop" or text in ("mov esi,esi", "mov edi,edi", "lea esi,[esi+0x0]", "lea esi,[esi]", "lea edi,[edi+0x0]", "lea edi,[edi]", "xchg ax,ax")

def parse_tgt(ops):
    o = ops.strip()
    m = re.match(r'^0x([0-9a-f]+)$', o)
    return int(m.group(1), 16) if m else None

for ver, cfg in CFG.items():
    coff = cfg["coff"]
    syms = load_syms(cfg["syms"])
    tmin, tmax = cfg["text"]
    ranges = {}
    for name, s, e in syms:
        ranges.setdefault((s, e), []).append(name)
    print(f"=== {ver}: syms={len(syms)} ranges={len(ranges)} text={hex(tmin)}-{hex(tmax)}")
    wrappers = []
    skipped_big = 0
    for (s, e), names in sorted(ranges.items()):
        if not (tmin <= s <= e < tmax):
            continue
        if e - s > 200:
            skipped_big += 1
            continue
        insns = disasm(coff, s, e + 1)
        if not insns or insns[0][0] != s or insns[-1][0] > e:
            # weird
            continue
        # trim to <= e
        body = [x for x in insns if s <= x[0] <= e]
        if not body:
            continue
        raw_count = len(body)
        norm_count = len([x for x in body if not is_nop(x[1], x[3])])
        if raw_count > 40:
            continue
        last_m, last_ops, last_t = body[-1][1], body[-1][2], body[-1][3]
        ends_ret = last_m.startswith("ret")
        ends_jmp = last_m == "jmp"
        if not (ends_ret or ends_jmp):
            continue
        calls = []
        for a, m, ops, t in body:
            if m == "call":
                calls.append((a, parse_tgt(ops), ops))
        tail = parse_tgt(last_ops) if ends_jmp else None
        wrappers.append({
            "start": s, "end": e, "names": names, "raw_count": raw_count, "norm_count": norm_count,
            "last": last_t, "calls": calls, "tail": tail, "body": body,
        })
    print("wrappers (<=40 insns, ending ret/jmp):", len(wrappers), "skipped_big:", skipped_big)
    # write listing of wrapper endpoints
    results = []
    for w in wrappers:
        callees = []
        for a, tgt, ops in w["calls"]:
            if tgt is None:
                callees.append({"site": a, "addr": None, "ops": ops, "kind": "unresolved-indirect"})
            elif tmin <= tgt < tmax:
                callees.append({"site": a, "addr": tgt, "kind": "direct-in-image"})
            else:
                callees.append({"site": a, "addr": tgt, "kind": "outside-image"})
        if w["tail"] is not None:
            tgt = w["tail"]
            if tmin <= tgt < tmax:
                callees.append({"site": w["end"], "addr": tgt, "kind": "tail-in-image"})
            else:
                callees.append({"site": w["end"], "addr": tgt, "kind": "tail-outside-image"})
        for c in callees:
            if c["addr"] is None:
                c["covered"] = None
                c["covering"] = []
            else:
                cov = [(name, s, e) for name, s, e in syms if s <= c["addr"] <= e]
                c["covering"] = cov
                c["covered"] = len(cov) > 0
        results.append((w, callees))
    with open(f"/workspace/research/tmp/wrappers_{ver}.json", "w") as f:
        json.dump(results, f, indent=1)
    # stats
    hidden = []
    for w, callees in results:
        for c in callees:
            if c.get("addr") is not None and c["kind"] in ("direct-in-image", "tail-in-image") and not c["covered"]:
                hidden.append((w, c))
    print("hidden callee cases:", len(hidden))
    for w, c in hidden:
        print(f"  W {w['names']} {w['start']}-{w['end']} ({w['norm_count']}n/{w['raw_count']}r end={w['last']}) -> C {c['addr']} ({hex(c['addr'])}) {c['kind']}")
