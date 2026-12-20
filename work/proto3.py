import re, subprocess, sys, difflib
sys.path.insert(0, '/workspace/work')
import proto

img = '/workspace/ags2_decomp/ags205/orig/ac.coff'
patched = '/workspace/work/AC_patched.o'
isecs = proto.sections(img)
tsize_i, tvma_i, _ = isecs['.text']
info = dict(tsize=105156)

NOP_SET = {'nop', 'mov esi,esi', 'lea esi,[esi]', 'lea esi,[esi+0x0]', 'lea esi,[esi+0x0]', 'xchg ax,ax', 'lea esi,[esi+0x0]'}
BR_RE = re.compile(r'^(call|jmp|j[a-z]+|loop\w*)\s+(?:0x)?([0-9a-f]+)$')

def canon(seq, tsize, object_side=False):
    out = []
    for t in seq:
        s = proto.normalise(t, 0 if object_side else tvma_i, tsize if object_side else tsize_i)
        if object_side:
            m = BR_RE.match(s)
            if m:
                try:
                    v = int(m.group(2), 16)
                except ValueError:
                    v = None
                if v is not None and 0 <= v < tsize:
                    s = m.group(1) + ' T'
            if s in NOP_SET:
                s = 'NOP'
            elif re.match(r'^lea\s+esi,\[esi\+0x0?\]$', s):
                s = 'NOP'
        else:
            # engine side: also canonicalise nop spellings? engine may have lea esi,[esi+0x0]
            if s in NOP_SET:
                s = 'NOP'
        out.append(s)
    while out and out[-1] == 'NOP':
        out.pop()
    return out

obj_ins = proto.disassemble(patched)
obj_norm = [proto.normalise(t, 0, info['tsize']) for a, t in obj_ins]
obj_addrs = [a for a, _ in obj_ins]
obj_index = {a: i for i, a in enumerate(obj_addrs)}
d, secs, syms = proto.parse_coff('/workspace/work/ags205/obj/AC.O')
names = {}
for s in syms:
    if s and s['sec'] == 1 and s['scl'] in (2, 3) and s['value'] < info['tsize']:
        names.setdefault(s['value'], s['name'])
starts = sorted(names)
known = []
for l in open('/workspace/ags2_decomp/ags205/orig/ac_symbols.txt'):
    l = l.strip()
    if l and ';' in l:
        n, s, e = l.split(';')[:3]
        known.append((n, int(s), int(e)))
base = 0x15a0

def eng_range(s, e):
    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '--disassembler-options=intel',
        '--section=.text', '--start-address=%d' % s, '--stop-address=%d' % (e + 1), img],
        capture_output=True, text=True).stdout
    ins = []
    for line in out.splitlines():
        m = proto.INSTR_RE.match(line)
        if m:
            t = re.sub(r'<[^>]*>', '', m.group(2))
            t = re.sub(r'\s+', ' ', t).strip()
            if t: ins.append(t)
    return ins

# candidates
cand = {}
for k, st in enumerate(starts):
    en = starts[k + 1] if k + 1 < len(starts) else info['tsize']
    seq = [obj_norm[i] for i in range(obj_index[st], len(obj_norm)) if obj_addrs[i] < en]
    cand[st] = canon(seq, info['tsize'], object_side=True)

exact = 0; bad = []; ok_names = []
for n, s, e in known:
    o = s - base
    if o not in cand:
        continue
    seq = cand[o]
    enm = canon(eng_range(s, e), tsize_i, object_side=False)
    if enm == seq:
        exact += 1; ok_names.append(n)
    else:
        bad.append((n, enm, seq))
print('AC.O-mapped symbols:', exact + len(bad), 'exact:', exact)
for n, enm, seq in bad[:10]:
    sm = difflib.SequenceMatcher(None, enm, seq)
    ops = [(tag, enm[i1:i2], seq[j1:j2]) for tag, i1, i2, j1, j2 in sm.get_opcodes() if tag != 'equal']
    print(' BAD', n, len(enm), len(seq), ops[:5])
