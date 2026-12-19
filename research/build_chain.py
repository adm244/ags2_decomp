#!/usr/bin/env python3
"""Assemble /workspace/research/export_chain.json (+ .md body tables) from _raw2.json."""
import json, struct

vers = ['2.05', '2.06', '2.07', '2.20', '2.50']
raw = json.load(open('/workspace/research/_raw2.json'))

def img(v):
    return open(raw[v]['path'], 'rb').read()

def read_imm_before_call(path, site):
    data = open(path, 'rb').read()
    # need file offset of the call: site is a VMA; map via sections through objdump data stored earlier
    return None

# --- read pointer-source globals for the special (character/player) sites -----------------
def section_map(path):
    import subprocess
    out = subprocess.run(['objdump', '-h', path], capture_output=True, text=True).stdout
    res = []
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            res.append((p[1], int(p[2], 16), int(p[3], 16), int(p[5], 16)))
    return res

def vma_bytes(path, secs, vma, n):
    data = open(path, 'rb').read()
    for name, size, vma0, foff in secs:
        if name != '.bss' and vma0 <= vma < vma0 + size:
            off = foff + (vma - vma0)
            return data[off:off + n]
    return None

chain = {}
for v in vers:
    r = raw[v]
    path = r['path']
    data = img(v)
    secs = section_map(path)
    regs = []
    for g in r['registrations']:
        regs.append(dict(index=g['index'], name=g['name'], address='0x%08x' % g['address'],
                         kind=g['kind'], site='0x%06x' % g['site'],
                         name_string_vma='0x%06x' % g['name_vma'],
                         name_in_binary=bool(g['name'].encode() + b'\x00' in data)))
    # special
    specials = []
    for nm, a in r['special'].items():
        call = a['site']
        # bytes: [A1 imm32] 50 68 name e8 rel32  -> imm at call-11
        # mov eax, ds:imm32 (A1 imm32) ; push eax (50) ; push name (68 imm32) ; call (e8 rel32)
        op = vma_bytes(path, secs, call - 11, 1)
        imm = vma_bytes(path, secs, call - 10, 4)
        src = '0x%08x' % struct.unpack('<I', imm)[0] if (op and op[0] == 0xA1 and imm) else None
        specials.append(dict(name=nm, kind='object', address='(runtime pointer)', site='0x%06x' % call,
                             name_string_vma='0x%06x' % a['name_vma'], pointer_source_global=src,
                             registered_in_main_cluster=False))
    aux = [a for a in r['aux'] if a['name']]
    sc_aux = [a for a in aux if a['name'].startswith('sc')]
    sv_aux = [a for a in aux if a['name'].startswith('string.') or a['name'].startswith('vector.')]
    qg_aux = [a for a in aux if a['name'].startswith('QG') or a['name'] in ('qgstats', 'qg2stats')]
    secnames = set(s['name'] for s in specials)
    rest = [a for a in aux if a not in sc_aux and a not in sv_aux and a not in qg_aux and a['name'] not in secnames]
    chain[v] = dict(
        image=path, md5=r['md5'], size=r['size'], scAdd_External_Symbol='0x%06x' % r['scAdd'],
        cluster=dict(start='0x%06x' % r['cluster'][0], end='0x%06x' % r['cluster'][1], stride=0x12),
        counts=dict(
            total=len(regs),
            functions=sum(1 for x in regs if x['kind'] == 'function'),
            objects=sum(1 for x in regs if x['kind'] == 'object'),
            special_registrations_outside_cluster=len(specials),
            all_registrations=len(regs) + len(specials),
            aux_sc=len(sc_aux), aux_string_vector=len(sv_aux), aux_qg=len(qg_aux),
            aux_unclassified=len(rest), calls_to_scAdd=r['calls_to_scAdd'],
        ),
        registrations=regs,
        data_exports=[x for x in regs if x['kind'] == 'object'],
        out_of_cluster_specials=specials,
        aux_sc=[dict(name=a['name'], site='0x%06x' % a['site'], address=('0x%08x' % a['ptr']) if a['ptr'] else None) for a in sc_aux],
        aux_string_vector=[dict(name=a['name'], site='0x%06x' % a['site'], address=('0x%08x' % a['ptr']) if a['ptr'] else None) for a in sv_aux],
        aux_qg=[dict(name=a['name'], site='0x%06x' % a['site'], address=('0x%08x' % a['ptr']) if a['ptr'] else None) for a in qg_aux],
        aux_unclassified=[dict(name=a['name'], site='0x%06x' % a['site'], address=('0x%08x' % a['ptr']) if a['ptr'] else None) for a in rest],
    )

# diffs
def name_map(v):
    m = {}
    for r in chain[v]['registrations']:
        m[r['name']] = r
    for s in chain[v]['out_of_cluster_specials']:
        m[s['name']] = dict(name=s['name'], address=s['address'], kind='object', site=s['site'])
    return m

diffs = {}
for prev, cur in zip(vers, vers[1:]):
    a, b = name_map(prev), name_map(cur)
    add = [b[n] for n in sorted(set(b) - set(a))]
    rem = [a[n] for n in sorted(set(a) - set(b))]
    diffs['%s->%s' % (prev, cur)] = dict(
        added=len(add), removed=len(rem),
        added_functions=sum(1 for x in add if x['kind'] == 'function'),
        added_objects=sum(1 for x in add if x['kind'] == 'object'),
        removed_functions=sum(1 for x in rem if x['kind'] == 'function'),
        removed_objects=sum(1 for x in rem if x['kind'] == 'object'),
        added_set=[dict(name=x['name'], kind=x['kind'], address=x['address']) for x in add],
        removed_set=[dict(name=x['name'], kind=x['kind'], address=x['address']) for x in rem],
        common_order_identical=(lambda A, B: A == B)(
            [n for n in name_map(cur) if n in name_map(prev)],
            [n for n in name_map(prev) if n in name_map(cur)]),
    )

# validation: byte presence matrix
allnames = sorted(set(n for v in vers for n in name_map(v)))
presence = {}
presence_naive = {}
for n in allnames:
    nd = n.encode() + b'\x00'
    presence[n] = {v: (nd in img(v)) for v in vers}

doc = dict(
    title='AGS script-export registration chain 2.05 -> 2.06 -> 2.07 -> 2.20 -> 2.50',
    method=dict(
        source='derived only from the unpacked COFF images; no existing DELTA report was used',
        pattern='push imm32 (address); push imm32 (name string ptr); call rel32 -> scAdd_External_Symbol; add esp, 8 (stride 0x12)',
        name_validation='every emitted name is the NUL-terminated ASCII string at the pushed VMA and is also byte-present (name + 0x00) in its own image',
        objects='an entry is kind=object when the pushed address lies in .data/.bss; kind=function otherwise (.text)',
    ),
    versions=chain,
    diffs=diffs,
    name_presence_matrix={n: ''.join('Y' if presence[n][v] else '.' for v in vers) for n in allnames},
    presence_column_order=vers,
)
json.dump(doc, open('/workspace/research/export_chain.json', 'w'), indent=1)

# ---- report pieces -------------------------------------------------------------
lines = []
for v in vers:
    c = chain[v]
    lines.append('### %s' % v)
    lines.append('')
    lines.append('| idx | name | address | kind | registration site |')
    lines.append('|---|---|---|---|---|')
    for r in c['registrations']:
        lines.append('| %d | %s | %s | %s | %s |' % (r['index'], r['name'], r['address'], r['kind'], r['site']))
    lines.append('')
open('/workspace/research/_md_regs.md', 'w').write('\n'.join(lines))

summary = {v: chain[v]['counts'] for v in vers}
print(json.dumps(summary, indent=1))
print(json.dumps({k: {kk: vv for kk, vv in v.items() if kk not in ('added_set', 'removed_set')} for k, v in diffs.items()}, indent=1))
for v in vers:
    print(v, 'special:', [(s['name'], s['site'], s['pointer_source_global']) for s in chain[v]['out_of_cluster_specials']])
    print(v, 'aux:', len(chain[v]['aux_sc']), len(chain[v]['aux_string_vector']), len(chain[v]['aux_qg']), len(chain[v]['aux_unclassified']), [x['name'] for x in chain[v]['aux_unclassified']])

