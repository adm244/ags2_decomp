
import sys, json, subprocess, os, hashlib
sys.path.insert(0,'/workspace/tools')
import judge as J, sweep206 as S
J.VER='ags207'; J.ORIG='/workspace/ags2_decomp/ags207/orig/ac.coff'
J.SYMBOLS='/workspace/ags2_decomp/ags207/orig/ac_symbols.txt'
J.BUILD_TREE='/workspace/doswork/ags207'; J.BUILD_SRC='/workspace/doswork/ags207/src'
J.EXTRA_SYMBOLS='/nonexistent'; J.ARCHIVE_CACHE='/workspace/doswork/sweep207_archive_syms.json'
J._sections=None; J._obj_sym_cache={}; J._archives=None; J._archive_syms=None
S.RESOLVED=J.SYMBOLS; S.TVMA,S.TEND=J.target_text_bounds(); S._tgt_cache={}; S._obj_cache={}

res={r['name']:r for r in json.load(open('/workspace/work/sweep_207.json'))['results']}
mis=[l.split('\t')[0] for l in open('/workspace/work/sweep_207.tsv').read().splitlines()[1:] if l.split('\t')[1]=='mismatch']

def h(norms): return hashlib.md5('\n'.join(norms).encode()).hexdigest()

# index every engine object function by the hash of its normalized strict stream
idx={}
objs=[os.path.join(J.BUILD_SRC,f) for f in sorted(os.listdir(J.BUILD_SRC)) if f.lower().endswith('.o')]
for path in objs:
    tab=J.object_symbol_table(path)
    for sym,(sec,off) in tab.items():
        if sec!=1: continue
        oe=J.find_obj_end(path,off) or off+0x8000
        items,notes=S.extract_object(path,off,oe)
        o=J.strip_pads(J.trim_pads(items)[1])
        if not o: continue
        k=h([x[1]['norm'] for x in o])
        idx.setdefault(k,[]).append((os.path.basename(path),sym,off,len(o)))
print('indexed object funcs:', sum(len(v) for v in idx.values()))
for name in mis:
    r=res[name]; s=r['start']; e=r['end']
    tgt=S.extract_target(s,e)
    t=J.strip_pads(J.trim_pads(tgt)[1])
    k=h([x[1]['norm'] for x in t])
    hit=idx.get(k)
    print('%-22s target_len=%-4d -> %s' % (name,len(t), hit[:3] if hit else None))
