import re, json

src = open('/workspace/ref/re-notes/reversing/scripts/apply_structs.py').read()
i = src.index('SAFE_DECLS = r"""')
j = src.index('"""', i + 20)
body = src[i+20:j]

# split into struct blocks
blocks = re.split(r'^(?=struct \w+ \{)', body, flags=re.M)
structs = []
for b in blocks:
    m = re.match(r'struct (\w+) \{', b)
    if not m:
        continue
    name = m.group(1)
    fields = []
    lines = b.splitlines()
    for k, line in enumerate(lines):
        if line.strip().startswith('//'):
            continue
        fm = re.match(r'^\s{2,}(.+?;)\s*(?://\s*(.*))?$', line)
        if not fm:
            continue
        decl = fm.group(1).strip()
        cmt = (fm.group(2) or '').strip()
        # collect continuation comment lines (start with //)
        cont = []
        kk = k + 1
        while kk < len(lines) and lines[kk].strip().startswith('//'):
            cont.append(lines[kk].strip())
            kk += 1
        full = cmt + ' ' + ' '.join(cont)
        off = None
        mo = re.search(r'\+?(0x[0-9A-Fa-f]+)', cmt)
        if mo:
            off = mo.group(1)
        else:
            mo2 = re.search(r'\+?(0x[0-9A-Fa-f]+)', full)
            if mo2:
                off = mo2.group(1)
        conf = ''
        mc = re.search(r'(high confidence|HIGH confidence|medium-high confidence|MEDIUM-HIGH confidence|MEDIUM confidence|medium confidence|low confidence|LOW confidence)', cmt)
        if mc:
            conf = mc.group(1).split()[0]
        else:
            mc2 = re.search(r'(high confidence|HIGH confidence|medium-high confidence|medium confidence|MEDIUM confidence|low confidence|LOW confidence)', full)
            if mc2:
                conf = mc2.group(1).split()[0]
        # split type and name
        d = decl.rstrip(';').strip()
        parts = d.rsplit(None, 1)
        fname = parts[-1]
        ftype = parts[0]
        fields.append({'decl': d, 'offset': off, 'name': fname, 'type': ftype,
                       'conf': conf.lower(), 'comment': re.sub(r'\s+', ' ', full)[:600]})
    structs.append({'name': name, 'fields': fields, 'block': b})

json.dump(structs, open('/workspace/research/_gen/structs_parsed.json', 'w'), indent=1)
print('structs', len(structs), 'total fields', sum(len(s['fields']) for s in structs))
for s in structs[:3]:
    print(s['name'], len(s['fields']))
    for f in s['fields'][:3]:
        print('   ', f['offset'], '|', f['type'], '|', f['name'], '|', f['conf'])
