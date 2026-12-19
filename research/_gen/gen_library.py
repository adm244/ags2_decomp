import json, re, collections

M = json.load(open('/workspace/ref/re-notes/reversing/analysis/matches.json'))
BT = chr(96)

def confirmed(x):
    return bool(x.get('new_name')) or x.get('kind') == 'function'

def addr(x):
    a = x.get('asm_name')
    if not isinstance(a, str):
        return None
    mm = re.match(r'^(?:sub|nullsub)_([0-9A-Fa-f]{5,8})$', a)
    return int(mm.group(1), 16) if mm else None

def libgroup(x):
    sf = (x.get('source_file') or '')
    if 'jgmod' in sf: return 'JGMOD'
    if 'almp3' in sf: return 'ALMP3'
    if 'libcda' in sf: return 'libcda'
    if 'allegro' in sf: return 'Allegro'
    if 'alfont' in sf: return 'alfont'
    if x.get('asm_name') in ('sub_48ADF0','sub_48AEF0','sub_48AF50','sub_48B020','sub_48B0F0','sub_48B140','sub_48B320','sub_48B330','sub_48BA20','sub_48C640'): return 'alfont'
    if x.get('asm_name') in ('sub_425570','sub_425590','sub_47C360','sub_47D9E0','sub_47D4D0','sub_47B4E0','sub_47AD30','sub_47D400','sub_47C4C0','sub_47C520'): return 'JGMOD/Allegro'
    return 'FLIRT-named / unattributed library'

libs = [x for x in M if x.get('is_library') or (x.get('source_file') or '').startswith('Engine/libsrc')]
conf_lib = [x for x in libs if confirmed(x)]

groups = collections.defaultdict(list)
for x in conf_lib:
    groups[libgroup(x)].append(x)

out = []
out.append('## 4. Library boundaries — third-party code NOT to reconstruct')
out.append('')
out.append('**Standing rule (from '+BT+'CLAUDE.md'+BT+', section Third-party library scope):** once a function is confirmed to belong to a statically-linked third-party library, do NOT chase that library own internal helpers (functions called only by other functions of the same library). A ScummVM-style reimplementation replaces the WHOLE library with its own equivalent or a modern port wholesale. What IS worth recording from the third-party side is only:')
out.append('')
out.append('- the **public API surface actually called from AGS/game code** (e.g. '+BT+'load_mod'+BT+', '+BT+'play_mod'+BT+', '+BT+'stop_midi'+BT+') — that defines what the replacement must provide;')
out.append('- the **AGS-side struct fields that hold library return values, handles or parameters** (e.g. '+BT+'GameState.music_repeat'+BT+', '+BT+'RoomStruct.ebscene[]'+BT+') — those are AGS data.')
out.append('')
out.append('When a function is confirmed library-internal, the instruction is to leave it unnamed (or leave its FLIRT name) and record only the boundary fact in '+BT+'reversing/notes/third-party-library-identification.md'+BT+'.')
out.append('')
out.append('### 4.1 Where the libraries live (address clusters)')
out.append('')
out.append('The code section spans '+BT+'.text'+BT+' virtual 0x401000, size 0xAC000 (i.e. 0x401000–0x4AD000) per '+BT+'rob_blanc_1.asm'+BT+' header (Section 1, line 720: '+BT+'; Section 1. (virtual address 00001000)'+BT+'). Libraries were linked as separate objects in object order, so each library occupies one or more **clusters**, not a single exclusive range; AGS code is interleaved in some clusters. The ranges below are the min–max addresses of **confirmed library records in '+BT+'matches.json'+BT+'** (address = the '+BT+'sub_XXXXXX'+BT+' suffix in '+BT+'asm_name'+BT+'); they are indicative, not a partition.')
out.append('')
out.append('| library | confirmed records | min addr | max addr | comment |')
out.append('|---|---:|---|---|---|')
GCOMMEN = {
 'Allegro': 'Allegro 4.x (win* drivers, sound, unicode, config, fixed-point and inline wrappers) — interleaved with AGS code in the 0x42–0x43 range',
 'JGMOD': 'tracker music (MOD/XM/S3M/IT/native) — linked as one block 0x477xxx–0x47Dxxx',
 'ALMP3': 'MP3 playback — 0x47Exxx–0x47Fxxx plus its mpg123-derived decoder at 0x4818xx',
 'alfont': 'TrueType font wrapper + FreeType (FT_* FLIRT names) — 0x48A–0x48Cxxx',
 'libcda': 'CD audio wrapper (libcdaWin.C) — 0x4342–0x4345',
 'JGMOD/Allegro': 'records with no source_file (acquire_screen/release_screen macros and the JGMOD format probes)',
 'FLIRT-named / unattributed library': 'usually FLIRT-identified CRT/Allegro/FreeType symbols with no per-file match (fclose, malloc, install_allegro, load_wav, FT_* ...); a few unattributed sub_ functions are also here',
}
for g, rows in sorted(groups.items(), key=lambda kv: -len(kv[1])):
    ads = [addr(x) for x in rows if addr(x) is not None]
    if ads:
        mn, mx = hex(min(ads)), hex(max(ads))
    else:
        mn = mx = '(FLIRT/ASCII names)'
    out.append('| %s | %d | %s | %s | %s |' % (g, len(rows), mn, mx, GCOMMEN.get(g, '')))
out.append('')
out.append('Plus the FLIRT-identified CRT/Allegro symbols that never had a '+BT+'sub_'+BT+' address in '+BT+'matches.json'+BT+' (106 records whose '+BT+'asm_name'+BT+' is already a symbol: '+BT+'fclose'+BT+', '+BT+'fread'+BT+', '+BT+'malloc'+BT+', '+BT+'bitmap_color_depth'+BT+', '+BT+'install_allegro'+BT+', '+BT+'load_wav'+BT+', '+BT+'install_keyboard'+BT+', '+BT+'FT_Outline_Decompose'+BT+', ...). These are library/CRT internals per the rule above — do not reconstruct them.')
out.append('')
out.append('### 4.2 Library identification status (per '+BT+'reversing/notes/third-party-library-identification.md'+BT+')')
out.append('')
out.append('- **Allegro**: linked. Reference trees in the repo: '+BT+'Engine/libsrc/allegro-4.2.2/'+BT+' (full upstream), '+BT+'Engine/libsrc/allegro-4.2.2-agspatch/'+BT+' (AGS-patched Windows-only files), and '+BT+'Engine/libsrc/allegro-4.0.2/'+BT+' (released 2002-07-03, 18 days before the binary link date; the closest available). NOTE: '+BT+'GFX_VTABLE'+BT+' does not match either 4.2.2 or 4.0.2 byte-perfectly (the linked build is most likely a WIP/CVS snapshot between March–August 2002); '+BT+'PACKFILE'+BT+' matches 4.0.2 exactly ('+BT+'hndl@0x00/flags@0x04/buf_pos@0x08/buf_size@0x0C/todo@0x10'+BT+'), resolving the earlier 4.2.2 '+BT+'+0x1C'+BT+' mismatch. See the note own section Real source added for Allegro/JGMOD/ALMP3.')
out.append('- **JGMOD**: linked (MOD/XM/S3M/IT/native tracker player; source now at '+BT+'Engine/libsrc/jgmod/'+BT+'). Public API called directly from AGS/game code in this build: '+BT+'load_mod'+BT+', '+BT+'play_mod'+BT+', '+BT+'stop_mod'+BT+', '+BT+'install_mod'+BT+', '+BT+'remove_mod'+BT+'. Formal 8-format detection cascade inside '+BT+'load_mod'+BT+' (JGMOD-native, IT, S3M, MOD, XM, two unidentified pairs, fallback). No source existed in the repo when first identified — its identity came from its own error strings ("JGMOD : ...").')
out.append('- **ALMP3 2.0.5**: linked (MP3 via mpg123-derived decoder). Public API in the binary: '+BT+'almp3_create_mp3'+BT+', '+BT+'almp3_play_ex_mp3'+BT+', '+BT+'almp3_stop_mp3'+BT+', '+BT+'almp3_destroy_mp3'+BT+', '+BT+'almp3_adjust_mp3'+BT+', '+BT+'almp3_is_playing_mp3'+BT+', '+BT+'almp3_poll_mp3'+BT+', '+BT+'almp3_seek_abs_*'+BT+', plus the MP3STREAM family ('+BT+'almp3_create_mp3stream'+BT+', '+BT+'almp3_play_ex_mp3stream'+BT+', ...). One open lead: an ALMP3-namespace function called with 6 args — see note.')
out.append('- **libcda 0.4**: linked ('+BT+'libcdaWin.C'+BT+', 199 lines). All '+BT+'cd_*'+BT+' wrappers matched; '+BT+'cd_play'+BT+' still had no function boundary at last write-up (open).')
out.append('- **alfont + FreeType**: linked (no alfont source tree in the repo; FLIRT names '+BT+'FT_*'+BT+' prove FreeType; '+BT+'alfont_set_font_size'+BT+', '+BT+'alfont_load_font_from_mem'+BT+', '+BT+'alfont_text_mode'+BT+', '+BT+'alfont_get_font_height'+BT+', '+BT+'alfont_text_length'+BT+' are matched by evidence).')
out.append('- **apeg 1.2.1**: CONFIRMED NOT LINKED (ruled out; zero "mpeg"/"apeg" strings; video is DirectShow via '+BT+'Engine/acwavi.cpp'+BT+'). Do not look for apeg in this binary.')
out.append('- **dumb-0.9.2**: CONFIRMED NOT LINKED (released 2 April 2003, seven months AFTER the binary link date — chronologically impossible; the XM cluster was JGMOD all along).')
out.append('- **aastr-0.1.1 / hq2x**: no positive evidence of use; both have zero string literals so string matching can never find them; for aastr the only use-site flag ("antialias") is absent from the binary. Low priority / likely absent.')
out.append('')
out.append('### 4.3 Confirmed library functions (the boundary list)')
out.append('')
out.append('These '+BT+'matches.json'+BT+' records are library code. Keep them for identifying a call site; do NOT reconstruct their bodies. Rows are grouped by library group as above.')
out.append('')
for g, rows in sorted(groups.items(), key=lambda kv: -len(kv[1])):
    out.append('#### '+g)
    out.append('')
    out.append('| name | asm | conf | source |')
    out.append('|---|---|---|---|')
    for x in sorted(rows, key=lambda r: (r.get('new_name') or r.get('asm_name') or '').lower()):
        nm = x.get('new_name') or x.get('asm_name')
        asm = x.get('asm_name')
        asmv = '=' if asm == nm else BT+asm+BT
        sf = x.get('source_file') or ''
        out.append('| '+BT+str(nm)+BT+' | %s | %s | %s |' % (asmv, x.get('confidence'), sf.replace('Engine/libsrc/', '')))
    out.append('')

open('/workspace/research/_gen/fragment_library.md', 'w').write('\n'.join(out))
print('wrote', len(out), 'lines')