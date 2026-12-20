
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
mis=[l.split('\t')[0] for l in open('/workspace/work/sweep_207.tsv').read().splitlines()[1:] if l.split('\t')[1]=='mismatch']
for name in mis:
    r=res[name]; s=r['start']
    objpath='/workspace/doswork/ags207/src/'+r['object']; off=r['object_offset']
    oe=J.find_obj_end(objpath,off) or off+0x8000
    obj,_=S.extract_object(objpath,off,oe)
    tgt=S.extract_target(s,r['end'])
    o=J.strip_pads(J.trim_pads(obj)[1]); t=J.strip_pads(J.trim_pads(tgt)[1])
    on=[x[1]['norm'] for x in o]; tn=[x[1]['norm'] for x in t]
    # is o a substring of t?
    sub = None
    for k in range(0, max(0,len(tn)-len(on))+1):
        if tn[k:k+len(on)]==on: sub=k; break
    # first 6 of each
    print('=== %-22s T=%d O=%d  obj_in_target_offset=%s' % (name,len(tn),len(on),sub))
    print('   T[:6]:', ' ; '.join(tn[:6]))
    print('   O[:6]:', ' ; '.join(on[:6]))
    print('   T[-3:]:', ' ; '.join(tn[-3:]), ' | O[-3:]:', ' ; '.join(on[-3:]))
