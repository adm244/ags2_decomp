
import sys, json, subprocess, re
sys.path.insert(0,'/workspace/tools')
import judge as J
J.VER='ags207'; J.ORIG='/workspace/ags2_decomp/ags207/orig/ac.coff'; J._sections=None
h=subprocess.run(['objdump','-h',J.ORIG],capture_output=True,text=True).stdout
secs=[]
for l in h.splitlines():
    m=re.match(r'\s*\d+\s+(\.\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)',l)
    if m: secs.append((m.group(1),int(m.group(2),16),int(m.group(3),16),int(m.group(4),16),int(m.group(5),16)))
print(secs)
data=open(J.ORIG,'rb').read()
def rd(a,n=64):
    for name,size,vma,foff,align in secs:
        if vma <= a < vma+size:
            o=foff+(a-vma)
            return data[o:o+n]
    return None
def cstr(a):
    b=rd(a,80)
    if b is None: return None
    s=b.split(b'\x00')[0]
    try: return s.decode('latin1')
    except: return None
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
            if 4344 <= a < 400000:
                cs=cstr(a)
                if cs and cs.isprintable() and len(cs)>=3: found.append((hex(a),cs[:70]))
    print('%-22s %s' % (name, found[:4]))
