import re, subprocess, sys
sys.path.insert(0, '/workspace/work')
import proto
import difflib

img = '/workspace/ags2_decomp/ags205/orig/ac.coff'
patched = '/workspace/work/AC_patched.o'
isecs = proto.sections(img)
tsize_i, tvma_i, _ = isecs['.text']
info = dict(tsize=105156)
obj_ins = proto.disassemble(patched)
obj_norm = proto.norm_stream(obj_ins, 0, info['tsize'], object_side=True)
obj_index = {a: i for i, (a, _) in enumerate(obj_ins)}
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
            if t: ins.append((int(m.group(1),16), t))
    return ins

def show(n):
    for kn, s, e in known:
        if kn == n: break
    o = s - base
    k = starts.index(o)
    en = starts[k+1] if k+1 < len(starts) else info['tsize']
    seq_obj = obj_norm[obj_index[o]:][:50]
    seq_obj = [x for x in obj_norm[obj_index[o]:] if True]
    # slice by address
    oe = [x for a, x in zip([a for a,_ in obj_ins], obj_norm) if o <= a < en][:60]
    ei = eng_range(s, e)
    enm = [x for x in proto.norm_stream(ei, tvma_i, tsize_i)][:60]
    print('===', n, 'eng', len(enm), 'obj', len(oe))
    sm = difflib.SequenceMatcher(None, enm, oe)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            print(' ', tag, 'ENG', enm[i1:i2], 'OBJ', oe[j1:j2])

for n in ['wgetmode', 'wsetscreen', 'wloadpalette', 'wcolrotate', 'wnewblock', 'wloadsprites']:
    show(n)
