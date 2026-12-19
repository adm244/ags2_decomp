import re, json, pathlib
out={}
for tag,path in [('207','/workspace/work/ags207/DELTA.md'),('220','/workspace/work/ags220/DELTA.md'),('250','/workspace/work/ags250/DELTA.md')]:
    txt=open(path,encoding='utf-8',errors='replace').read()
    parts=re.split(r'\n#{3,4} ',txt)
    items={}
    for p in parts[1:]:
        head=p.split('\n',1)[0]
        m=re.match(r'(\d+(?:\.\d+)*)\s*[`* ]*([A-Za-z_][A-Za-z0-9_]*)',head)
        if m: name=m.group(2)
        else:
            m=re.match(r'[`* ]*([A-Za-z_][A-Za-z0-9_]*)',head)
            if not m: continue
            name=m.group(1)
        cblocks=re.findall(r'\x60\x60\x60c\n(.*?)\x60\x60\x60',p,re.S)
        if not cblocks and 'C transcription' in p:
            seg=p.split('C transcription',1)[1]
            lines=seg.split('\n')[1:]
            buf=[]
            started=False
            for ln in lines:
                if ln.startswith('    ') or (ln.strip()=='' and started):
                    if ln.strip()=='':
                        if started: break
                        continue
                    started=True; buf.append(ln[4:])
                elif started:
                    break
            if buf: cblocks=['\n'.join(buf)]
        if cblocks:
            items[name]={'c':cblocks,'lines':len(p.splitlines())}
    out[tag]=items
    print(tag, len(items), ':', ', '.join(sorted(items)))
pathlib.Path('/workspace/ags2_decomp/ags250/.work/c_extract.json').write_text(json.dumps(out,indent=1))