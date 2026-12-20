import sys, subprocess, re, difflib
sys.path.insert(0,'/workspace/tools')
import judge as J, sweep206 as S

def obj_items(objpath, name):
    out = subprocess.run(['objdump','-t',objpath],capture_output=True,text=True).stdout
    syms=[]
    for l in out.splitlines():
        m=re.match(r'\[\s*\d+\]\(sec\s+(\d+)\)\(fl 0x\d+\)\(ty\s+\d+\)\(scl\s+\d+\) \(nx \d+\) (0x[0-9a-f]+) (\S+)', l)
        if m: syms.append((m.group(3), int(m.group(2),16), int(m.group(1))))
    cands=[s for s in syms if s[0]==name] or [s for s in syms if name in s[0]]
    if not cands: return None
    off=cands[0][1]
    txts=sorted(o for n,o,sc in syms if sc==1 and o>off)
    obj_end = txts[0] if txts else off+0x8000
    items, notes = S.extract_object(objpath, off, obj_end)
    return items

def run(name, start, end, objpath, show=6, blocks=10):
    obj = obj_items(objpath, name)
    if obj is None: print("no obj symbol", name); return
    insns, meas = S.orig_from(start, end-start)
    if meas is not None and meas != end+1: end = meas-1
    ins = S.extract_target(start, end)
    tl,tb,tt=J.trim_pads(ins); ol,ob,ot=J.trim_pads(obj)
    ts=J.strip_pads(tb); os_=J.strip_pads(ob)
    T=[x[1]['norm'] for x in ts]; O=[x[1]['norm'] for x in os_]
    print("%s T=%d O=%d" % (name, len(T), len(O)))
    sm = difflib.SequenceMatcher(None, T, O, autojunk=False)
    n=0
    for tag,i1,i2,j1,j2 in sm.get_opcodes():
        if tag=='equal': continue
        n+=1
        if n>blocks: print('... more'); break
        print("== %s T[%d:%d] O[%d:%d]" % (tag,i1,i2,j1,j2))
        for k in range(max(0,i1-3), min(len(T), i2+3)):
            print("   T%4d %s" % (k, T[k]))
        for k in range(max(0,j1-3), min(len(O), j2+3)):
            print("   O%4d %s" % (k, O[k]))
if __name__=='__main__':
    run(sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], blocks=int(sys.argv[5]) if len(sys.argv)>5 else 10)
