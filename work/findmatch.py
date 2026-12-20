#!/usr/bin/env python3
import sys, os
sys.path.insert(0, '/workspace/tools')
import judge as J

def strict_target(start, end):
    ins = J.extract_target(start, end)
    lead, body, trail = J.trim_pads(ins)
    return J.strip_pads(body)

def obj_items(objpath, off):
    end = J.find_obj_end(objpath, off)
    if end is None: end = off + 0x8000
    items, notes = J.extract_object(objpath, '', off, end)
    lead, body, trail = J.trim_pads(items)
    return J.strip_pads(body), notes

def all_text_syms():
    out = []
    for path in J.list_objects():
        for sym,(sec,off) in J.object_symbol_table(path).items():
            if sec == 1 and sym.startswith('_') and not sym.startswith('_.'):
                out.append((path,sym,off))
    return out

def run(start, end, limit=10):
    t = strict_target(start, end)
    tnorm = [x[1]['norm'] for x in t]
    res = []
    for path,sym,off in all_text_syms():
        try:
            o,notes = obj_items(path,off)
        except Exception:
            continue
        onorm = [x[1]['norm'] for x in o]
        # prefix match count
        k=0
        while k < min(len(tnorm),len(onorm)) and tnorm[k]==onorm[k]:
            k+=1
        score = k
        if k == len(tnorm) == len(onorm):
            score = 100000 + len(tnorm)
        res.append((score,k,len(tnorm),len(onorm),sym,os.path.basename(path),off,onorm[:k+1],tnorm[:k+1]))
    res.sort(reverse=True)
    print('TARGET %d..%d  T insns=%d' % (start,end,len(tnorm)))
    for r in res[:limit]:
        print('  score=%d prefix=%d T=%d O=%d sym=%s obj=%s off=0x%x' % (r[0],r[1],r[2],r[3],r[4],r[5],r[6]))
        if r[1] < len(tnorm):
            print('      target next:', r[8][-1] if len(r[8])>r[1] else '?')
            print('      object next:', r[7][-1] if len(r[7])>r[1] else '?')

if __name__ == '__main__':
    start=int(sys.argv[1]); end=int(sys.argv[2])
    lim = int(sys.argv[3]) if len(sys.argv)>3 else 10
    run(start,end,lim)
