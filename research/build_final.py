import re, json, subprocess, bisect, collections

REPO = "/workspace/ags2_decomp"
CFG = {
    "2.20": {"coff": REPO + "/ags220/orig/ac.coff", "syms": REPO + "/ags220/orig/ac_symbols.txt", "wrappers": "/workspace/research/tmp/wrappers_2.20.json", "text": (0x10f8, 0xa6000)},
    "2.50": {"coff": REPO + "/ags250/orig/ac.coff", "syms": REPO + "/ags250/orig/ac_symbols.txt", "wrappers": "/workspace/research/tmp/wrappers_2.50.json", "text": (0x1120, 0x13a200)},
}
INS_RE = re.compile(r'^\s+([0-9a-f]+):\t([0-9a-f ]+?)(?:\s*\t(.*))?$')
PAD=[b'\x8d\xb4\x26\x00\x00\x00\x00', b'\x8d\x74\x26\x00', b'\x8d\x76\x00', b'\x89\xf6', b'\x89\xc0', b'\x66\x90', b'\x90', b'\xcc']
NOP_TEXTS = ("nop","mov esi,esi","mov edi,edi","lea esi,[esi+0x0]","lea esi,[esi]","lea edi,[edi+0x0]","lea edi,[edi]","xchg ax,ax")

def disasm(coff, s, stop):
    r = subprocess.run(["objdump","-d","-M","intel",f"--start-address={s}",f"--stop-address={stop}",coff], capture_output=True, text=True)
    out=[]; intxt=False
    for line in r.stdout.splitlines():
        if line.startswith("Disassembly of section"):
            intxt = line.strip().endswith(".text:"); continue
        if not intxt: continue
        m = INS_RE.match(line)
        if not m: continue
        a=int(m.group(1),16); t=(m.group(3) or "").strip()
        if not t or t.startswith("."): continue
        p=t.split(None,1); out.append((a,p[0],p[1] if len(p)>1 else "",t))
    return out

def skip_pad(raw,p):
    while True:
        for x in PAD:
            if raw[p:p+len(x)]==x:
                p+=len(x); break
        else:
            return p

def find_end(coff, raw, s, limit):
    """First ret not followed (after alignment padding) by a branch target inside this function."""
    ins=[x for x in disasm(coff,s,limit) if s<=x[0]<limit]
    if not ins or ins[0][0]!=s:
        return None, ins
    targets=set()
    for a,m,ops,t in ins:
        if m=='jmp' or m.startswith('j') or m=='call':
            mm=re.search(r'0x([0-9a-f]+)',ops)
            if mm and m!='call':
                targets.add(int(mm.group(1),16))
        if m.startswith('ret'):
            off=a-0x1000
            if raw[off:off+1]==b'\xc3': p=off+1
            elif raw[off:off+1]==b'\xc2': p=off+3
            else: p=off+1
            p=skip_pad(raw,p)
            if p+0x1000 in targets:
                continue
            return a, ins
    return None, ins

def load_syms(path):
    out=[]
    for l in open(path):
        l=l.strip()
        if not l: continue
        n,s,e=l.rsplit(";",2); out.append((n,int(s),int(e)))
    return out

allout={}
for ver,cfg in CFG.items():
    raw=open(cfg["coff"],"rb").read()
    syms=load_syms(cfg["syms"]); tmin,tmax=cfg["text"]
    starts=sorted(set(s for _,s,_ in syms))
    def covering(a):
        return [(n,s,e) for n,s,e in syms if s<=a<=e]
    def resolve_body(a):
        cur=a; chain=[]
        while True:
            i=bisect.bisect_right(starts,cur)
            nxtsym=starts[i] if i<len(starts) and starts[i]>cur else tmax
            probe=[x for x in disasm(cfg["coff"],cur,min(nxtsym,cur+64)) if cur<=x[0]<min(nxtsym,cur+64)]
            if probe and probe[0][0]==cur and probe[0][1]=='jmp':
                m=re.match(r'^0x([0-9a-f]+)$', probe[0][2].strip())
                if m:
                    tgt=int(m.group(1),16)
                    if tmin<=tgt<tmax and tgt!=cur:
                        chain.append((cur,tgt)); cur=tgt; continue
            break
        i=bisect.bisect_right(starts,cur)
        nxtsym=starts[i] if i<len(starts) and starts[i]>cur else tmax
        end,ins=find_end(cfg["coff"],raw,cur,nxtsym)
        if end is None:
            return {"body_start":cur,"end":None,"n":0,"norm":0,"note":"END-UNRESOLVED","thunk_chain":chain,"start_ins":ins[0][3] if ins else None}
        body=[x for x in ins if x[0]<=end]
        note=""
        if chain:
            note="via tail-jump thunk "+", ".join(f"0x{x:05x}->0x{y:05x}" for x,y in chain)
        return {"body_start":cur,"end":end,"n":len(body),"norm":len([x for x in body if x[3] not in NOP_TEXTS and x[1]!='nop']),"note":note,"thunk_chain":chain,"start_ins":ins[0][3],"last_ins":body[-1][3]}

    results=json.load(open(cfg["wrappers"]))
    hidden={}; unresolved=[]; checks_cov=0; checks_uncov=0
    for w,cl in results:
        for c in cl:
            if c.get("addr") is None:
                unresolved.append({"wrapper_names":w["names"],"start":w["start"],"end":w["end"],"site":c["site"],"ops":c["ops"]})
            elif c["kind"] in ("direct-in-image","tail-in-image"):
                if c["covered"]: checks_cov+=1
                else:
                    checks_uncov+=1
                    hidden[(w["start"],w["end"],c["addr"])]=(w,c)
    freq=collections.Counter(ca for (ws,we,ca) in hidden)
    rows=[]
    for (ws,we,ca),(w,c) in sorted(hidden.items()):
        body=resolve_body(ca)
        rows.append({"ver":ver,"wrap_start":ws,"wrap_end":we,"wrap_names":w["names"],"wrap_n":w["raw_count"],"wrap_norm":w["norm_count"],
                     "wrap_last":w["last"],"callee":ca,"call_site":c["site"],"kind":c["kind"],"freq":freq[ca],"body":body})
    allout[ver]={"rows":rows,"unresolved":unresolved,"wrapper_ranges":len(set((w['start'],w['end']) for w,cl in results)),
                 "callee_checks_covered":checks_cov,"callee_checks_uncovered":checks_uncov}
    print(f"=== {ver}: wrapper ranges={allout[ver]['wrapper_ranges']} hidden rows={len(rows)} unique callees={len(freq)} unresolved={len(unresolved)} covered_checks={checks_cov} uncovered_checks={checks_uncov}")
    bad=[r for r in rows if r['body']['end'] is None]
    big=[r for r in rows if r['body']['end'] and r['body']['n']>5000]
    print(" unresolved ends:",[(hex(r['callee']),r['wrap_names'],r['body']['note']) for r in bad])
    print(" big>5000:",[(hex(r['callee']),r['body']['n']) for r in big])
    for r in rows:
        if r['wrap_start'] in (77040,140796):
            print(" TARGET",r['wrap_names'],r['wrap_start'],r['wrap_end'],'callee',r['callee'],hex(r['callee']),'range',r['body']['body_start'],r['body']['end'],'n',r['body']['n'],'norm',r['body']['norm'],'freq',r['freq'])
json.dump(allout, open("/workspace/research/tmp/final.json","w"), indent=1)
