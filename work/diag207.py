
import sys, subprocess
sys.path.insert(0,'/workspace/tools')
import judge as J
J.VER='ags207'; J.ORIG='/workspace/ags2_decomp/ags207/orig/ac.coff'; J._sections=None
syms=[l.strip().split(';') for l in open('/workspace/ags2_decomp/ags207/orig/ac_symbols.txt') if ';' in l]
syms=[(n,int(s),int(e)) for n,s,e in syms]
syms.sort(key=lambda x:x[1])
by={n:(s,e,i) for i,(n,s,e) in enumerate(syms)}
mis=[l.split('\t') for l in open('/workspace/work/sweep_207.tsv').read().splitlines()[1:]]
mis=[m for m in mis if m[1]=='mismatch']
for m in mis:
    name=m[0]
    s,e,i=by[name]
    pe = syms[i-1][2] if i>0 else 0
    ns = syms[i+1][1] if i+1<len(syms) else 0
    print('=== %-22s T:%s O:%s @%s  range=%d-%d (prevend %d gap %d; next %d gap %d)' % (name,m[2],m[3],m[4],s,e,pe,s-pe,ns,ns-e))
    out=subprocess.run(['objdump','-d','--disassembler-options=intel','--section=.text','--start-address=%d'%s,'--stop-address=%d'%(s+48),J.ORIG],capture_output=True,text=True).stdout
    for ln in out.splitlines():
        if ':\t' in ln:
            p=ln.split(':',1); print('    %6s  %s' % (p[0].strip(), p[1].strip()))
