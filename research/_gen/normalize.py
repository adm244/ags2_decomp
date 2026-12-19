import re
BT = chr(96)

def convert(t):
    # fenced blocks: lines starting with <<<text and ending with >>>
    lines = t.split('\n')
    out = []
    i = 0
    while i < len(lines):
        if lines[i].strip() == '<<<text':
            j = i + 1
            buf = []
            while j < len(lines) and lines[j].strip() != '>>>':
                buf.append(lines[j])
                j += 1
            out.append(BT * 3)
            out.extend(buf)
            out.append(BT * 3)
            i = j + 1
        else:
            out.append(lines[i])
            i += 1
    t2 = '\n'.join(out)
    pat = re.compile(r'<<([^<>\n]+?)>>')
    return pat.sub(lambda m: BT + m.group(1) + BT, t2)

for f in ['header_raw.md', 'section3_raw.md', 'section5_raw.md', 'back_raw.md']:
    t = open('/workspace/research/_gen/' + f).read()
    t3 = convert(t)
    open('/workspace/research/_gen/' + f.replace('_raw', '_conv'), 'w').write(t3)
    print(f, 'sec-sign:', t3.count(chr(167)), 'remaining <<:', len(re.findall('<<[^>]*>>', t3)))

parts = ['header_conv.md', 'fragment_inventory.md', 'fragment_structs.md', 'section3_conv.md', 'fragment_library.md', 'section5_conv.md', 'back_conv.md']
out = [open('/workspace/research/_gen/' + p).read().rstrip() for p in parts]
doc = '\n\n---\n\n'.join(out) + '\n'
open('/workspace/research/re_knowledge_pack.md', 'w').write(doc)
print('bytes', len(doc), 'lines', doc.count('\n') + 1)
