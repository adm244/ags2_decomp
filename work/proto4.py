import re, subprocess, sys, difflib, collections
sys.path.insert(0, '/workspace/work')
import proto

img = '/workspace/ags2_decomp/ags205/orig/ac.coff'
patched = '/workspace/work/AC_patched.o'
isecs = proto.sections(img)
tsize_i, tvma_i, _ = isecs['.text']

NOP_RE = re.compile(r'^(nop|mov esi,esi|lea esi,\[esi(\+0x0)?\]|xchg ax,ax)$')
BR_RE = re.compile(r'^(call|jmp|j[a-z]+|loop\w*)\s+(?:0x)?([0-9a-f]+)$')

def canon(seq, tvma, tsize, side):
    out = []
    for t in seq:
        s = proto.normalise(t, tvma, tsize)
        if side == 'obj':
            m = BR_RE.match(s)
            if m:
                try: v = int(m.group(2), 16)
                except ValueError: v = None
                if v is not None and 0 <= v < tsize:
                    s = m.group(1) + ' T'
        if NOP_RE.match(s):
            s = 'NOP'
        out.append(s)
    # truncate at last ret
    lastret = -1
    for i, s in enumerate(out):
        if s == 'ret':
            lastret = i
    if lastret >= 0:
        out = out[:lastret + 1]
    while out and out[-1] == 'NOP':
        out.pop()
    return out

obj_ins = proto.disassemble(patched)
obj_addrs = [a for a, _ in obj_ins]
obj_norm_raw = [t for _, t in obj_ins]
obj_index = {a: i for i, a in enumerate(obj_addrs)}
d, secs, syms = proto.parse_coff('/workspace/work/ags205/obj/AC.O')
objf = sorted([(s['value'], s['name']) for s in syms if s and s['sec']==1 and s['scl'] in (2,3) and s['name'] not in ('.text','gcc2_compiled.','___gnu_compiled_cplusplus')])
known=[]
for l in open('/workspace/ags2_decomp/ags205/orig/ac_symbols.txt'):
    l=l.strip()
    if l and ';' in l:
        n,s,e=l.split(';')[:3]; known.append((n,int(s),int(e)))
kmap={n:(s,e) for n,s,e in known}

def match(nm):
    best=None
    for k in kmap:
        prefix=('_' if not k.startswith('_') else '')+k
        if nm==prefix or nm.startswith(prefix+'__'):
            if best is None or len(k)>len(best[0]): best=(k,)
    return best[0] if best else None

cands = {}
for k,(v,n) in enumerate(objf):
    en = objf[k+1][0] if k+1 < len(objf) else info_tsize if False else 105156
    seq = [obj_norm_raw[i] for i in range(obj_index[v], len(obj_norm_raw)) if obj_addrs[i] < en]
    cands[n] = (v, canon(seq, 0, 105156, 'obj'))

def eng_range(s, e):
    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '--disassembler-options=intel',
        '--section=.text', '--start-address=%d' % s, '--stop-address=%d' % (e + 1), img],
        capture_output=True, text=True).stdout
    ins=[]
    for line in out.splitlines():
        m = proto.INSTR_RE.match(line)
        if m:
            t = re.sub(r'<[^>]*>', '', m.group(2)); t = re.sub(r'\s+', ' ', t).strip()
            if t: ins.append(t)
    return ins

pairs=[]
for v,n in objf:
    k = match(n)
    if k: pairs.append((k,v,n))
exact=0; bad=[]
for k,v,n in pairs:
    s,e = kmap[k]
    enm = canon(eng_range(s,e), tvma_i, tsize_i, 'eng')
    objseq = cands[n][1]
    if enm == objseq:
        exact += 1
    else:
        bad.append((k, enm, objseq))
print('name-matched', len(pairs), 'exact', exact, 'mismatch', len(bad))
for k, enm, oseq in bad[:20]:
    sm = difflib.SequenceMatcher(None, enm, oseq)
    ops = [(tag, enm[i1:i2], oseq[j1:j2]) for tag,i1,i2,j1,j2 in sm.get_opcodes() if tag!='equal']
    print(' MISMATCH', k, 'eng',len(enm),'obj',len(oseq),'ops',len(ops), ops[:2])
