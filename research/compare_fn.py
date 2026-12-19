#!/usr/bin/env python3
"""Compare a function from orig/ac.coff against a relocatable object's function.

Normalises data addresses, jump targets and 2-byte nop spellings, then checks
whether the target instruction sequence is a prefix of the object's sequence.
The object may have extra instructions after the function's final ret because
COFF objects carry no function size and GNU objdump keeps disassembling.
"""
import re, subprocess, sys

def dis_target(binpath, syms, sym):
    for line in open(syms):
        if line.startswith(sym+';'):
            _,s,e = line.strip().split(';')
            out = subprocess.run(['objdump','--no-show-raw-insn','--disassembler-options=intel',
                '--section=.text', f'--start-address={s}', f'--stop-address={int(e)+1}', '-d', binpath],
                capture_output=True, text=True).stdout
            ins=[]
            for l in out.splitlines():
                m=re.match(r'\s*[0-9a-f]+:\s*(.*)$', l)
                if m and m.group(1).strip(): ins.append(m.group(1).strip())
            return ins
    raise SystemExit('symbol not found '+sym)

def find_mangled(objpath, sym):
    out=subprocess.run(['objdump','-t',objpath],capture_output=True,text=True).stdout
    names=[]
    for l in out.splitlines():
        parts=l.split()
        if len(parts)>=6 and sym in parts[-1]:
            names.append(parts[-1])
    return names

def dis_obj(objpath, mangled):
    out = subprocess.run(['objdump','--no-show-raw-insn','--disassembler-options=intel',
        '--section=.text', f'--disassemble={mangled}', objpath], capture_output=True, text=True).stdout
    ins=[]; started=False
    for l in out.splitlines():
        if '<'+mangled+'>:' in l: started=True; continue
        if not started: continue
        m=re.match(r'\s*[0-9a-f]+:\s*(.*)$', l)
        if m and m.group(1).strip(): ins.append(m.group(1).strip())
    return ins

JMP=re.compile(r'^(j\w+|call)\s+(.*)$')
def norm(ins):
    res=[]
    for i in ins:
        s=re.sub(r'\s+',' ',i.strip())
        s=re.sub(r'ds:0x[0-9a-f]+','ds:ADDR',s)
        s=re.sub(r'0x[0-9a-f]+ <[^>]+>','TARGET',s)
        m=JMP.match(s)
        if m:
            s=m.group(1)+' TARGET'
        if s in ('mov esi,esi','lea esi,[esi]'): s='NOP2'
        if s in ('nop','xchg bx,bx','xchg ebx,ebx'): s='NOP'
        res.append(s)
    return res

if __name__=='__main__':
    sym=sys.argv[1]
    objpath=sys.argv[2] if len(sys.argv)>2 else 'obj/AC.O'
    t=norm(dis_target('orig/ac.coff','orig/ac_symbols.txt',sym))
    names=find_mangled(objpath,sym)
    if not names: raise SystemExit('no object sym for '+sym)
    b=norm(dis_obj(objpath,names[0]))
    print(f'{sym}: target={len(t)} insns, object={len(b)} insns (obj={objpath}, mangled={names[0]})')
    n=len(t)
    mism=[(i,t[i],b[i]) for i in range(n) if i>=len(b) or t[i]!=b[i]]
    if mism:
        print('MISMATCHES in first', n, 'insns:', len(mism))
        for i,x,y in mism[:20]:
            print(f'  [{i}] target={x!r}  object={y!r}')
    else:
        print('NORMALIZED MATCH: target instruction sequence identical to object prefix')
    extra=b[n:]
    if extra:
        print(f'extra object instructions after target end: {len(extra)}: {extra[:4]} ...')
    # check whether target ends at ret and extra starts after ret
    if t and t[-1] in ('ret','jmp TARGET'):
        print('target last insn:', t[-1])
