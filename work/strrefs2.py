
import sys, json, subprocess, re
sys.path.insert(0,'/workspace/tools')
import judge as J
J.VER='ags207'; J.ORIG='/workspace/ags2_decomp/ags207/orig/ac.coff'; J._sections=None
d=open(J.ORIG,'rb').read()
def cstr(a,n=100):
    o=a-0x1000
    if o<0 or o>=len(d): return None
    return d[o:o+n].split(b'\x00')[0].decode('latin1','replace')
res={r['name']:r for r in json.load(open('/workspace/work/sweep_207.json'))['results']}
mis=[l.split('\t')[0] for l in open('/workspace/work/sweep_207.tsv').read().splitlines()[1:] if l.split('\t')[1]=='mismatch']
for name in mis:
    r=res[name]; s=r['start']; e=r['end']
    out=subprocess.run(['objdump','-d','--disassembler-options=intel','--section=.text',
        '--start-address=%d'%s,'--stop-address=%d'%(e+1),J.ORIG],capture_output=True,text=True).stdout
    found=[]
    for ln in out.splitlines():
        m=re.search(r'push\s+0x([0-9a-f]+)', ln)
        if m:
            a=int(m.group(1),16)
            if 0x10f8 <= a < 0xb4300:
                cs=cstr(a)
                if cs and len(cs)>=4 and all(32<=ord(c)<127 for c in cs[:6]): found.append((hex(a),cs[:64]))
    print('%-22s %s' % (name, found[:5]))
