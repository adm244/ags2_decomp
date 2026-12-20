
import sys, json, subprocess
sys.path.insert(0,'/workspace/tools')
import judge as J, sweep206 as S
J.VER='ags207'; J.ORIG='/workspace/ags2_decomp/ags207/orig/ac.coff'
J.SYMBOLS='/workspace/ags2_decomp/ags207/orig/ac_symbols.txt'
J.BUILD_TREE='/workspace/doswork/ags207'; J.BUILD_SRC='/workspace/doswork/ags207/src'
J.EXTRA_SYMBOLS='/nonexistent'; J.ARCHIVE_CACHE='/workspace/doswork/sweep207_archive_syms.json'
J._sections=None; J._obj_sym_cache={}; J._archives=None; J._archive_syms=None
S.RESOLVED=J.SYMBOLS; S.TVMA,S.TEND=J.target_text_bounds(); S._tgt_cache={}; S._obj_cache={}

res={r['name']:r for r in json.load(open('/workspace/work/sweep_207.json'))['results']}

def line_insns(a,b):
    out=subprocess.run(['objdump','-d','--disassembler-options=intel','--section=.text',
        '--start-address=%d'%a,'--stop-address=%d'%b,J.ORIG],capture_output=True,text=True).stdout
    return J.parse_objdump_insns(out)

def try_start(cand, o_strict, insns, win_end):
    # local reachability on the line disasm; confirm with fresh objdump if it looks like a match
    end=J.object_code_end(insns, cand)
    if end is None: return None
    sub=[i for i in insns if cand<=i['addr']<=end]
    items=[J.make_item(i['addr'],i['bytes'],i['text'],J.normalize_target_text(i['text'])) for i in sub]
    t_strict=J.strip_pads(J.trim_pads(items)[1])
    if len(t_strict)!=len(o_strict):
        return None
    for k in range(len(t_strict)):
        if t_strict[k][1]['norm']!=o_strict[k][1]['norm']:
            return None
    # confirm with a fresh objdump from the candidate
    ins2=line_insns(cand, min(S.TEND, cand+max(0x2000, end-cand+0x400)))
    end2=J.object_code_end(ins2, cand)
    sub2=[i for i in ins2 if cand<=i['addr']<=end2]
    it2=[J.make_item(i['addr'],i['bytes'],i['text'],J.normalize_target_text(i['text'])) for i in sub2]
    ts2=J.strip_pads(J.trim_pads(it2)[1])
    if len(ts2)==len(o_strict) and all(ts2[k][1]['norm']==o_strict[k][1]['norm'] for k in range(len(o_strict))):
        return (cand, end2)
    return None

out={}
mis=[l.split('\t')[0] for l in open('/workspace/work/sweep_207.tsv').read().splitlines()[1:] if l.split('\t')[1]=='mismatch']
for name in mis:
    r=res[name]; s=r['start']
    objpath='/workspace/doswork/ags207/src/'+r['object']; off=r['object_offset']
    oe=J.find_obj_end(objpath,off) or off+0x8000
    obj,_=S.extract_object(objpath,off,oe)
    o_strict=J.strip_pads(J.trim_pads(obj)[1])
    # line disasm from the previous symbol start (or s-0x100) across a wide window
    w0=max(S.TVMA, s-0x100); w1=min(S.TEND, s+0x1200)
    insns=line_insns(w0,w1)
    cands=[i['addr'] for i in insns if s-0x40 <= i['addr'] <= s+0x300]
    hit=None
    for c in cands:
        h=try_start(c,o_strict,insns,w1)
        if h: hit=h; break
    out[name]={'start':s,'end':r['end'],'T':r['target_insns'],'O':r['object_insns'],
               'fd_obj_sym':r['object_symbol'],'boundary_match':hit}
    print('%-22s start=%-7d T=%-5d O=%-5d boundary_match=%s' % (name,s,r['target_insns'],r['object_insns'],hit), flush=True)
json.dump(out,open('/workspace/work/boundary_207.json','w'),indent=1)
