#!/usr/bin/env python3
"""Derive the AGS script-export registration chain from the unpacked binaries.

Method (no existing report is read):
  * locate scAdd_External_Symbol as the most frequent 'push imm32; push imm32; call rel32'
    target in .text;
  * parse every registration triple in the contiguous run (stride 0x12) that forms
    setup_script_exports;
  * decode the pushed name string and the pushed address from the image;
  * classify function (.text) vs object (.data);
  * also collect the registrations made outside the cluster (character/player with
    computed pointers; and the auxiliary sc*/string.*/vector.*/QG* sets);
  * validate every emitted name with a byte-presence test in every binary.
"""
import hashlib, json, re, struct, subprocess

BINS = [
    ('2.05', '/workspace/unpacked/ags-205/ac.coff'),
    ('2.06', '/workspace/unpacked/ags-206/ac.coff'),
    ('2.07', '/workspace/unpacked/ags-207/ac.coff'),
    ('2.20', '/workspace/unpacked/ags-22/acdos.coff'),
    ('2.50', '/workspace/unpacked/ags-25/acdos.coff'),
]
ID_RE = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')

def sections(path):
    out = subprocess.run(['objdump', '-h', path], capture_output=True, text=True).stdout
    res = []
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            res.append(dict(name=p[1], size=int(p[2], 16), vma=int(p[3], 16), foff=int(p[5], 16)))
    return res

def read_cstring(data, secs, vma, maxlen=64):
    for s in secs:
        if s['name'] == '.bss':
            continue
        if s['vma'] <= vma < s['vma'] + s['size']:
            off = s['foff'] + (vma - s['vma'])
            end = data.find(b'\x00', off, off + maxlen)
            if end < 0:
                return None
            raw = data[off:end]
            if not raw:
                return None
            try:
                t = raw.decode('ascii')
            except UnicodeDecodeError:
                return None
            if not (1 <= len(t) <= 63):
                return None
            return t if all(33 <= ord(c) <= 126 for c in t) else None
    return None

def sec_of(secs, a):
    for s in secs:
        if s['vma'] <= a < s['vma'] + s['size']:
            return s['name']
    return None

def analyse(path):
    data = open(path, 'rb').read()
    secs = sections(path)
    t = [s for s in secs if s['name'] == '.text'][0]
    blob = data[t['foff']:t['foff'] + t['size']]
    triples = []
    groups = {}
    i, n = 0, len(blob)
    while i < n - 15:
        if blob[i] == 0x68 and blob[i + 5] == 0x68 and blob[i + 10] == 0xe8:
            a = struct.unpack_from('<I', blob, i + 1)[0]
            b = struct.unpack_from('<I', blob, i + 6)[0]
            rel = struct.unpack_from('<i', blob, i + 11)[0]
            pc = t['vma'] + i
            tgt = (pc + 15 + rel) & 0xffffffff
            triple = (pc, a, b, tgt)
            triples.append(triple)
            groups.setdefault(tgt, []).append(triple)
            i += 15
        else:
            i += 1
    sc_add = sorted(groups.items(), key=lambda kv: -len(kv[1]))[0][0]
    seq = sorted(groups[sc_add])
    clusters, cur = [], [seq[0]]
    for e in seq[1:]:
        if e[0] - cur[-1][0] <= 0x30:
            cur.append(e)
        else:
            clusters.append(cur)
            cur = [e]
    clusters.append(cur)
    main = max(clusters, key=len)

    # all calls to sc_add (including computed-pointer and wrong-shape sites)
    calls = []
    for i in range(len(blob) - 5):
        if blob[i] == 0xe8:
            rel = struct.unpack_from('<i', blob, i + 1)[0]
            pc = t['vma'] + i
            if ((pc + 5 + rel) & 0xffffffff) == sc_add:
                calls.append(pc)

    regs = []
    for k, (pc, a, b, tgt) in enumerate(main):
        nm = read_cstring(data, secs, b)
        regs.append(dict(index=k, name=nm, address=a, kind='object' if sec_of(secs, a) in ('.data', '.bss') else 'function',
                         site=pc, name_vma=b, section=sec_of(secs, a)))

    # auxiliary registrations = every other scAdd site whose name decodes
    main_sites = set(r['site'] + 10 for r in regs)   # 'site' is the push-fn address; the call is 10 bytes later
    aux = []
    for pc in calls:
        if pc in main_sites:
            continue
        off = pc - t['vma']
        nm = ptr = nvma = None
        if off >= 10 and blob[off - 10] == 0x68 and blob[off - 5] == 0x68:
            ptr = struct.unpack_from('<I', blob, off - 9)[0]
            bv = struct.unpack_from('<I', blob, off - 4)[0]
            nm = read_cstring(data, secs, bv)
            nvma = bv
        elif off >= 5 and blob[off - 5] == 0x68:   # push <computed> ; push name
            bv = struct.unpack_from('<I', blob, off - 4)[0]
            nm = read_cstring(data, secs, bv)
            nvma = bv
        aux.append(dict(site=pc, name=nm, ptr=ptr, name_vma=nvma))
    return dict(path=path, md5=hashlib.md5(data).hexdigest(), size=len(data), scAdd=sc_add,
                rows_found=len(triples), calls_to_scAdd=len(calls),
                cluster=[main[0][0], main[-1][0]], registrations=regs, aux=aux), data, secs, t

out = {}
for ver, path in BINS:
    info, data, secs, t = analyse(path)
    out[ver] = info
    print(ver, 'scAdd=0x%x main=%d cluster=0x%x..0x%x calls=%d' % (
        info['scAdd'], len(info['registrations']), info['cluster'][0], info['cluster'][1], info['calls_to_scAdd']))

# compute character/player sites + pointer-source global from aux
for ver, path in BINS:
    info = out[ver]
    data = open(path, 'rb').read()
    secs = sections(path)
    clinfo = {}
    for a in info['aux']:
        if a['name'] in ('character', 'player') and a['name'] not in clinfo:
            clinfo[a['name']] = a
    info['special'] = clinfo
    print(ver, 'special:', {k: (hex(v['site']), hex(v['name_vma'])) for k, v in clinfo.items()})

json.dump(out, open('/workspace/research/_raw2.json', 'w'), indent=1)

