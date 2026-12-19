import re, os, json, glob

SRCS = ['/workspace/ags2_decomp/ags206/src', '/workspace/ags2_decomp/ags205/src']

def load_files():
    out = []
    for d in SRCS:
        for p in sorted(glob.glob(d + '/*.cpp') + glob.glob(d + '/*.h')):
            out.append((p, open(p, 'r', errors='replace').read()))
    return out

def find_def(name, files):
    pat = re.compile(r'(?m)^[^\n;{}]*\b' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{')
    for p, txt in files:
        for m in pat.finditer(txt):
            s = m.start()
            # brace match
            i = txt.find('{', m.start())
            depth = 0
            j = i
            while j < len(txt):
                c = txt[j]
                if c == '{': depth += 1
                elif c == '}':
                    depth -= 1
                    if depth == 0:
                        break
                j += 1
            line = txt.count('\n', 0, s) + 1
            return p, line, txt[s:j+1]
    return None

if __name__ == '__main__':
    files = load_files()
    sh = json.load(open('/workspace/ags2_decomp/research/shards.json'))['shards'][:4]
    hit = 0; miss = []
    for s in sh:
        for f in s['functions']:
            r = find_def(f['name'], files)
            if r: hit += 1
            else: miss.append((s['id'], f['name']))
    print('found', hit, 'of', sum(len(s['functions']) for s in sh))
    print('miss', miss[:40], len(miss))
