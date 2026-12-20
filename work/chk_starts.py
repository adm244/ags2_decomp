
import sys
sys.path.insert(0,'/workspace/tools')
import judge as J, sweep206 as S
J.VER='ags207'; J.ORIG='/workspace/ags2_decomp/ags207/orig/ac.coff'; J._sections=None
S.RESOLVED=J.ORIG; S.TVMA,S.TEND=J.target_text_bounds(); S._tgt_cache={}
d=open(J.ORIG,'rb').read()
print('bytes 0x1f80:', d[0x1f80:0x1fa0].hex())
for cand in (0x1f80, 0x1f90, 0xeeec):
    insns = S.orig_from(cand, 0x400)[0]
    end = J.object_code_end(insns, cand)
    sub=[i for i in insns if cand<=i['addr']<=end]
    st=J.strip_pads(J.trim_pads([J.make_item(i['addr'],i['bytes'],i['text'],J.normalize_target_text(i['text'])) for i in sub])[1])
    print('cand=0x%x (%d): end=0x%x len=%d  T[:4]= %s' % (cand,cand,end,len(st),' ; '.join(x[1]['norm'] for x in st[:4])))
