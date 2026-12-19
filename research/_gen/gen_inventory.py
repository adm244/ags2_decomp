import json, collections

M = json.load(open('/workspace/ref/re-notes/reversing/analysis/matches.json'))

def confirmed(x):
    return bool(x.get('new_name')) or x.get('kind') == 'function'

def islib(x):
    sf = x.get('source_file') or ''
    return bool(x.get('is_library')) or sf.startswith('Engine/libsrc')

def name_of(x):
    return x.get('new_name') or x.get('asm_name')

LIB_OVERRIDE = {
    'sub_425570': 'Allegro (acquire_screen macro)',
    'sub_425590': 'Allegro (release_screen macro)',
    'sub_47C360': 'JGMOD', 'sub_47D9E0': 'JGMOD', 'sub_47D4D0': 'JGMOD',
    'sub_47B4E0': 'JGMOD', 'sub_47AD30': 'JGMOD', 'sub_47D400': 'JGMOD',
    'sub_47C4C0': 'JGMOD', 'sub_47C520': 'JGMOD',
}

eng = [x for x in M if confirmed(x) and not islib(x) and x['asm_name'] not in LIB_OVERRIDE]
lib = [x for x in M if confirmed(x) and (islib(x) or x['asm_name'] in LIB_OVERRIDE)]

BT = chr(96)

def esc(s):
    return (s or '').replace('|', '\\|').replace('\n', ' ').strip()

out = []
out.append('## 1. Engine function inventory')
out.append('')
out.append('**Provenance**: every row is one record of '+BT+'reversing/analysis/matches.json'+BT+' (963 records at the snapshot used for this pack). Two record shapes exist in that file and both are reproduced here as **confirmed names**:')
out.append('')
out.append('- '+BT+'kind: "function"'+BT+' — mechanical exact linker-symbol match against the reference build map '+BT+'Engine/acwin___Win32_DebugWorking/acwin.map'+BT+' (script '+BT+'reversing/scripts/build_matches.py'+BT+'); the asm symbol already carries the name, so '+BT+'new_name'+BT+' is usually '+BT+'null'+BT+' and '+BT+'asm_name'+BT+' *is* the name. All of these are '+BT+'confidence: "high"'+BT+' unless noted.')
out.append('- '+BT+'kind: "manual"'+BT+' — hand-confirmed match; the name is in '+BT+'new_name'+BT+' (with '+BT+'asm_name'+BT+' the original '+BT+'sub_XXXXXXXX'+BT+'). Confidence is '+BT+'high'+BT+' unless noted; the few '+BT+'medium'+BT+'/'+BT+'medium-high'+BT+' rows carry a short evidence note below.')
out.append('')
n_unconf = sum(1 for x in M if not confirmed(x))
out.append(('Totals: **%d confirmed names** (%d engine-attributed, %d library-attributed) plus **%d unconfirmed leads** ('+BT+'kind: "manual"'+BT+', '+BT+'new_name: null'+BT+') listed in Appendix 1.A. Many manual records (486 of 616) also carry '+BT+'source_line'+BT+'; every record carries a free-text '+BT+'evidence'+BT+' field. The per-row notes below only quote '+BT+'evidence'+BT+' where confidence is below '+BT+'high'+BT+'.') % (len(eng) + len(lib), len(eng), len(lib), n_unconf))
out.append('')
out.append('> The evidence/limit history behind these names lives in '+BT+'reversing/notes/struct-layout-drift.md'+BT+' and the running log inside '+BT+'CLAUDE.md'+BT+'; the JSON is the authority for name, file, line and confidence.')
out.append('')

byfile = collections.defaultdict(list)
for x in eng:
    byfile[x.get('source_file') or '(no source_file)'].append(x)

FILE_NOTE = {
    'Engine/AC.CPP': 'the main engine file — by far the largest cluster',
    'Engine/acgui.cpp': 'GUI methods (GUIMain / GUIObject family)',
    'Engine/acdialog.h': 'dialog / save-game dialogs',
    'Common/acgui.h': 'GUI struct methods inline in the header',
    'Common/CSRUN.CPP': 'script VM (see Section 3)',
    'Engine/acsound.cpp': 'music / sound wrappers',
    'Common/acroom.h': 'room/character struct methods',
    'Engine/routefnd.cpp': 'path-finder / route functions',
    'Common/Wgt2allg.h': 'AGS wrapper around Allegro primitives',
    'Engine/acdialog.cpp': 'dialog drawing/runtime',
    'Engine/acchars.cpp': 'character helpers',
    'Common/Clib32.cpp': 'CLIB archive I/O',
    'Common/cscommon.cpp': 'script compiler support',
    'Common/MOUSEW32.CPP': 'mouse driver bridge',
    'Common/sprcache.cpp': 'sprite cache',
    'Engine/acwavi.cpp': 'DirectShow video (acwavi)',
    'Common/lzw.cpp': 'LZW/LZSS compressor',
    'Engine/acplatfm.cpp': 'platform layer',
    'Engine/ali3dsw.cpp': 'software 3D-ish renderer (ali3dsw)',
    'Engine/scrptrt.cpp': 'script runtime API',
    'Common/acruntim.h': 'runtime struct methods',
    'Common/compress.cpp': 'compression helpers',
    'Engine/acplwin.cpp': 'Win32 platform layer',
    'Engine/acfonts.cpp': 'font helpers',
    'Engine/acqgimp.cpp': 'Quest For Glory character import/export',
    'Common/wgt2allg.cpp': 'AGS wrapper helpers',
    '(no source_file)': 'marked-allegro macros (acquire_screen/release_screen excluded below) and two AGS names confirmed by evidence alone',
}

out.append('### 1.1 Function counts by source file')
out.append('')
out.append('| source file | confirmed names | notes |')
out.append('|---|---:|---|')
for f, rows in sorted(byfile.items(), key=lambda kv: (-len(kv[1]), kv[0])):
    out.append(('| '+BT+'%s'+BT+' | %d | %s |') % (f, len(rows), FILE_NOTE.get(f, '')))
out.append('')
out.append('### 1.2 Confirmed engine names, grouped by source file')
out.append('')
out.append('Column *asm* is the symbol in '+BT+'rob_blanc_1.asm'+BT+' before/at the time of the record ('+BT+'='+BT+' means '+BT+'asm_name'+BT+' and the confirmed name are identical — the mechanical '+BT+'kind: "function"'+BT+' case). Column *conf* is the record own '+BT+'confidence'+BT+'.')
out.append('')

for f, rows in sorted(byfile.items(), key=lambda kv: (-len(kv[1]), kv[0])):
    out.append(('#### '+BT+'%s'+BT+' (%d)') % (f, len(rows)))
    out.append('')
    out.append('| name | asm | kind | conf | note |')
    out.append('|---|---|---|---|---|')
    for x in sorted(rows, key=lambda r: name_of(r).lower()):
        nm = name_of(x)
        asm = x.get('asm_name')
        asmv = '=' if asm == nm else BT+esc(asm)+BT
        note = ''
        if x.get('confidence') != 'high':
            raw = x.get('evidence') or ''
            note = esc(raw[:220])
            if len(raw) > 220:
                note += '…'
        out.append(('| '+BT+'%s'+BT+' | %s | %s | %s | %s |') % (esc(nm), asmv, x.get('kind'), x.get('confidence'), note))
    out.append('')

un = [x for x in M if not confirmed(x)]
out.append('### Appendix 1.A — unconfirmed leads (name not yet assigned)')
out.append('')
out.append(('%d records have ' + BT + 'new_name: null' + BT + ' and ' + BT + 'kind: "manual"' + BT + '. They are NOT part of the naming vocabulary; they are recorded here so a reconstructor does not re-derive them. ' + BT + 'conf' + BT + ' is the record own confidence that the *analysis* is sound.') % len(un))
out.append('')
out.append('| asm | conf | is_library | evidence (truncated) |')
out.append('|---|---|---|---|')
for x in sorted(un, key=lambda r: r.get('asm_name') or ''):
    raw = x.get('evidence') or ''
    ev = esc(raw[:200])
    if len(raw) > 200:
        ev += '…'
    out.append(('| '+BT+'%s'+BT+' | %s | %s | %s |') % (esc(x.get('asm_name')), x.get('confidence'), x.get('is_library'), ev))
out.append('')

open('/workspace/research/_gen/fragment_inventory.md', 'w').write('\n'.join(out))
print('wrote', len(out), 'lines')