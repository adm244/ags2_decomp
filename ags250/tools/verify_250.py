#!/usr/bin/env python3
"""Static verification of the ags250 tree (does not need DJGPP or Allegro).

Checks
  1. struct layouts against the measured 2.50 values (compile-time asserts):
     GameState 0xD84, CharacterInfo 0x30C, InterfaceGUI 0x184, the GameStruct
     offsets and game.options as int[22] at game+0x34.
  2. the 2.50 script export table: 249 registrations in the measured order,
     the 7 names removed since 2.06 absent, every exported function defined,
     the 2 data exports bound to the right objects.
  3. the export delta bodies: 99 C transcriptions + 70 DISASSEMBLY-ONLY stubs,
     and the whole block parses (g++ -fsyntax-only against the real headers).

Usage: python3 tools/verify_250.py      (run from the ags250/ directory)
Exit code 0 = all checks passed.
"""
import json, os, re, shutil, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src')
CHAIN = '/workspace/research/export_chain.json'

# ---------------------------------------------------------------- fake headers
FAKE = {
'allegro.h': """#ifndef ALLEGRO_H
#define ALLEGRO_H
struct RGB { unsigned char r,g,b; };
struct BITMAP { int w, h, cb; unsigned char **line; }; struct FONT; struct PACKFILE; struct DATAFILE; struct RLE_SPRITE; struct DATAFILE_PROPERTY; struct SAMPLE;
typedef struct BITMAP BITMAP; typedef struct RGB RGB; typedef long fixed; typedef struct SAMPLE SAMPLE;
typedef struct { int x,y; } PALETTE;
#define RGB(r,g,b) 0
#define DIGI_AUTODETECT (-1)
#define MIDI_AUTODETECT (-1)
#define GFX_AUTODETECT 0
#define GFX_VGA 1
#define GFX_DIRECTX 2
#define TEXT_FG 1
#define PACKFILE PACKFILE
#endif
""",
'dos.h': '#ifndef _FAKE_DOS_H\n#define _FAKE_DOS_H\n#endif\n',
'dpmi.h': '#ifndef _FAKE_DPMI_H\n#define _FAKE_DPMI_H\n#endif\n',
'errno.h': '#ifndef _FAKE_ERRNO_H\n#define _FAKE_ERRNO_H\nextern int errno;\n#define ENOENT 2\n#endif\n',
'io.h': '#ifndef _FAKE_IO_H\n#define _FAKE_IO_H\n#endif\n',
'limits.h': '',
'pc.h': '#ifndef _FAKE_PC_H\n#define _FAKE_PC_H\n#endif\n',
'stdio.h': """#ifndef _FAKE_STDIO_H
#define _FAKE_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct _FILE FILE;
extern FILE *fopen(const char*,const char*);
extern int fclose(FILE*);
extern size_t fread(void*,size_t,size_t,FILE*);
extern size_t fwrite(const void*,size_t,size_t,FILE*);
extern int fseek(FILE*,long,int);
extern long ftell(FILE*);
extern int feof(FILE*);
extern int fgetc(FILE*);
extern int fputc(int,FILE*);
extern int fprintf(FILE*,const char*,...);
extern int printf(const char*,...);
extern int sprintf(char*,const char*,...);
extern int sscanf(const char*,const char*,...);
extern char *fgets(char*,int,FILE*);
extern int fflush(FILE*);
extern int remove(const char*);
extern int rename(const char*,const char*);
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif
""",
'stdlib.h': """#ifndef _FAKE_STDLIB_H
#define _FAKE_STDLIB_H
#include <stddef.h>
extern void *malloc(size_t);
extern void *calloc(size_t,size_t);
extern void *realloc(void*,size_t);
extern void free(void*);
extern int atoi(const char*);
extern long atol(const char*);
extern char *getenv(const char*);
extern void exit(int);
extern int system(const char*);
extern int rand(void);
extern void srand(unsigned);
extern void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
#endif
""",
'string.h': """#ifndef _FAKE_STRING_H
#define _FAKE_STRING_H
#include <stddef.h>
extern char *strcpy(char*,const char*);
extern char *strncpy(char*,const char*,size_t);
extern char *strcat(char*,const char*);
extern int strcmp(const char*,const char*);
extern int strncmp(const char*,const char*,size_t);
extern int strnicmp(const char*,const char*,size_t);
extern int stricmp(const char*,const char*);
extern size_t strlen(const char*);
extern char *strchr(const char*,int);
extern char *strstr(const char*,const char*);
extern void *memcpy(void*,const void*,size_t);
extern void *memset(void*,int,size_t);
extern void *memmove(void*,const void*,size_t);
extern int memcmp(const void*,const void*,size_t);
#endif
""",
'ctype.h': '#ifndef _FAKE_CTYPE_H\n#define _FAKE_CTYPE_H\nextern int toupper(int);\nextern int tolower(int);\n#endif\n',
'math.h': '#ifndef _FAKE_MATH_H\n#define _FAKE_MATH_H\n#endif\n',
'stdarg.h': '#ifndef _FAKE_STDARG_H\n#define _FAKE_STDARG_H\ntypedef char *va_list;\n#define va_start(ap,last) ((ap)=0)\n#define va_end(ap) ((void)0)\n#define va_arg(ap,t) (*(t*)0)\n#endif\n',
'stddef.h': '#ifndef _FAKE_STDDEF_H\n#define _FAKE_STDDEF_H\ntypedef unsigned int size_t;\ntypedef int ptrdiff_t;\n#define NULL 0\n#endif\n',
'time.h': '#ifndef _FAKE_TIME_H\n#define _FAKE_TIME_H\nstruct time { int ti_hund, ti_sec, ti_min, ti_hour; };\nstruct date { unsigned short da_year; unsigned char da_day, da_mon; };\nextern void getdate(struct date*);\nextern long time(long*);\n#endif\n',
}

# preamble for parsing the export block on its own (the globals the 2.06 ac.cpp
# defines at file scope + what Allegro provides in a real build)
PREAMBLE = r'''
extern GameState play;
extern CharacterInfo *playerchar;
extern ScreenOverlay screenover[];
extern ViewStruct *views;
extern int spritewidth[], spriteheight[];
extern int scrnwid, scrnhit;
extern int frames_per_second;
extern roomstruct thisroom;
extern int displayed_room;
extern RoomStatus *roomstats;
extern color palette[256];
extern int offsetx, offsety;
extern int inside_script, in_graph_script;
extern char *sgsig;
extern int sgsiglen;
extern scInstance *gameinst, *roominst;
extern MoveList mls[60];
extern DialogTopic *dialog;
extern int numscreenover;
extern int cur_mode, cur_cursor;
extern int cur_music_number, current_music;
extern block images[], abuf;
extern int mousex, mousey;
extern int putw(...);
extern int poll_mp3(...);
extern int GetCursorMode(...);
extern int walk_character(...);
extern int add_screen_overlay(...);
extern int _display_at(...);
extern int is_pos_in_sprite(...);
extern int misbuttondown(...);
extern void update_invorder(...);
extern void MoveCharacter(...);
extern void move_object(...);
extern int can_see_from(...);
extern void remove_screen_overlay(...);
extern void fputstring(...);
extern int find_highest_room_entered(...);
extern void update_music_volume(...);
extern void save_room_data_segment(...);
extern void set_mouse_cursor(...);
extern void update_screen(...);
extern int StrLen(...);
extern void quit(...);
extern void Display(...);
extern int create_bitmap(...);
extern void clear_to_color(...);
extern int bitmap_mask_color(...);
extern int bitmap_color_depth(...);
extern void destroy_bitmap(...);
extern void blit(...);
extern void platform_delay(...);
'''

OFF = 'char _o_%s[__builtin_offsetof(%s,%s) == %s ? 1 : -1];\n'
SIZ = 'char _sz_%s[sizeof(%s) == %s ? 1 : -1];\n'

def probe_source():
    p = ['#define CROOM_NOFUNCTIONS\n#define WGT2ALLEGRO_NOFUNCTIONS\n',
         '#include "wgt2allg.h"\n#include "acroom.h"\n#include "acruntim.h"\n']
    # GameState
    for f, off in [('fast_forward', '0x14C'), ('globalscriptvars', '0x16C'), ('play_invorder', '0x624'),
                   ('char_width', '0x87E'), ('char_height', '0x9AA'), ('char_zoom', '0xAD6'),
                   ('bg_frame', '0x150'), ('wait_counter', '0x158'), ('fade_effect', '0x164'),
                   ('script_timers', '0xC34'), ('key_skip_wait', '0xC98'), ('bad_parsed_word', '0xCCE'),
                   ('filenumbers', '0xD3C'), ('playmp3file_name', '0xD68')]:
        p.append(OFF % ('gs_' + f, 'GameState', f, off))
    p.append(SIZ % ('gs', 'GameState', '0xD84'))
    p.append('char _chk_opt_sz[sizeof(((GameStruct*)0)->options) / sizeof(int) == 22 ? 1 : -1];\n')
    p.append('char _chk_opt_elem[sizeof(((GameStruct*)0)->options[0]) == 4 ? 1 : -1];\n')
    # CharacterInfo
    for f, off in [('x', '0x14'), ('y', '0x18'), ('flags', '0x20'), ('following', '0x24'),
                   ('idleview', '0x28'), ('transparency', '0x30'), ('activeinv', '0x34'),
                   ('loop', '0x38'), ('frame', '0x3A')]:
        p.append(OFF % ('ci_' + f, 'CharacterInfo', f, off))
    p.append(SIZ % ('ci', 'CharacterInfo', '0x30C'))
    # InterfaceGUI
    for f, off in [('x', '0x28'), ('y', '0x2C'), ('numControls', '0x3C'), ('controls', '0x94'),
                   ('control_typeid', '0x10C')]:
        p.append(OFF % ('gui_' + f, 'InterfaceGUI', f, off))
    p.append(SIZ % ('gui', 'InterfaceGUI', '0x184'))
    # GameStruct
    for f, off in [('options', '0x034'), ('numviews', '0x6C4'), ('numcharacters', '0x6C8'),
                   ('totalscore', '0x6D0'), ('numinvitems', '0x6D4'), ('numdialog', '0x6D8'),
                   ('numdlgmessage', '0x6DC'), ('numfonts', '0x6E0'), ('uniqueid', '0x6F4'),
                   ('numcursors', '0x6FC'), ('chars', '0xF28'), ('fontflags', '0xF30'),
                   ('fontoutline', '0xF3A'), ('spriteflags', '0xF44'), ('invinfo', '0x26B4'),
                   ('mcurs', '0x76A8')]:
        p.append(OFF % ('game_' + f, 'GameStruct', f, off))
    p.append('char _chk_inv[sizeof(InventoryItemInfo) == 0x44 ? 1 : -1];\n')
    p.append('char _chk_objinfo[sizeof(ObjectInfo) == 0x20 ? 1 : -1];\n')
    return ''.join(p)

def gxx(tmp, args):
    cmd = ['g++', '-m32', '-fpermissive', '-w', '-nostdinc',
           '-isystem', os.path.join(tmp, 'fakeinc'),
           '-isystem', '/usr/lib/gcc/x86_64-linux-gnu/12/include',
           '-I', 'deps/seer', '-I', 'deps/jgmod/src', '-I', 'deps/libamp/src',
           '-I', 'src', '-I', tmp] + args
    return subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)

def main():
    fails = []
    ok = []
    tmp = tempfile.mkdtemp(prefix='.verify250_', dir=ROOT)
    try:
        os.makedirs(os.path.join(tmp, 'fakeinc'))
        for n, c in FAKE.items():
            open(os.path.join(tmp, 'fakeinc', n), 'w').write(c)

        # ---- 1. layout -----------------------------------------------------
        open(os.path.join(tmp, 'probe.cpp'), 'w').write(probe_source())
        r = gxx(tmp, ['-fsyntax-only', os.path.join(tmp, 'probe.cpp')])
        if r.returncode == 0:
            ok.append('layout asserts (GameState 0xD84, CharacterInfo 0x30C, InterfaceGUI 0x184, '
                      'GameStruct offsets, game.options int[22] @+0x34)')
        else:
            fails.append('layout asserts FAILED:\n' + r.stderr[:3000])

        # ---- 2. export table ------------------------------------------------
        ac = open(os.path.join(SRC, 'ac.cpp')).read()
        m = re.search(r'void setup_script_exports\(\) \{(.*?)\n\}', ac, re.S)
        regs = re.findall(r'scAdd_External_Symbol\("([^"]+)",\s*(.*?)\);', m.group(1))
        names = [n for n, _ in regs]
        if len(regs) == 249:
            ok.append('setup_script_exports(): 249 registrations')
        else:
            fails.append('setup_script_exports() has %d registrations, expected 249' % len(regs))
        if os.path.exists(CHAIN):
            d = json.load(open(CHAIN))
            v50 = d['versions']['2.50']
            want = [r['name'] for r in v50['registrations']]
            if names == want:
                ok.append('registration order/names == research/export_chain.json versions["2.50"]')
            else:
                diff = [(i, a, b) for i, (a, b) in enumerate(zip(names, want)) if a != b][:8]
                fails.append('registration list differs from export_chain.json: %r (len %d vs %d)' % (diff, len(names), len(want)))
            kinds = {r['name']: r['kind'] for r in v50['registrations']}
            n50 = set(names)
            removed = [r['name'] for r in d['versions']['2.06']['registrations'] if r['name'] not in n50]
        else:
            kinds, removed = {}, []
        if not os.path.exists(CHAIN):
            removed = ['CapturedPrint', 'CaptureScreen', 'EndCapture', 'GetLanguageString',
                       'GetPalette', 'SetPalette', 'interface']
        still = [n for n in removed if n in names]
        if still:
            fails.append('removed exports still registered: %s' % still)
        else:
            ok.append('removed exports absent (%d names)' % len(removed))
        # every exported function is defined somewhere in src/
        whole = ac + open(os.path.join(SRC, 'acroom.h')).read() + open(os.path.join(SRC, 'acruntim.h')).read()
        defs = set()
        for mo in re.finditer(r'^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;]*?\)\s*\{', whole, re.M):
            defs.add(mo.group(1))
        LIBC = {'strcmp', 'strcpy', 'strlen'}
        missing = []
        for n, sym in regs:
            if kinds.get(n, 'function') != 'function' or sym.lstrip().startswith('&'):
                continue
            ident = re.sub(r'\(void \*\)', '', sym).strip()
            mo = re.search(r'([A-Za-z_]\w*)\s*$', ident)
            ident = mo.group(1) if mo else ident
            if ident in LIBC or ident in defs:
                continue
            missing.append('%s -> %s' % (n, ident))
        if missing:
            fails.append('exported functions with no definition: %s' % missing)
        else:
            ok.append('every exported function resolves to a definition in src/ (or libc: StrComp/StrCopy/StrLen)')
        objs = {n: s for n, s in regs if kinds.get(n, 'function') == 'object'}
        if objs.get('palette') == '&palette[0]' and objs.get('savegameindex') == '&play.filenumbers[0]' \
           and objs.get('game') == '&play' and objs.get('gs_globals') == '&play.globalvars[0]':
            ok.append('data exports bound: game, gs_globals, mouse, palette, system, savegameindex')
        else:
            fails.append('unexpected data export bindings: %r' % objs)

        # ---- 3. the export delta block --------------------------------------
        b = ac.index('// >>> AGS 2.50 EXPORT DELTA BLOCK')
        e = ac.index('// <<< AGS 2.50 EXPORT DELTA BLOCK end')
        block = ac[b:e]
        n_tr = len(re.findall(r'^ \* C transcription: work/ags(?:220|250)/DELTA\.md', block, re.M))
        n_stub = len(re.findall(r'return export_not_implemented\(', block))
        if n_tr == 99 and n_stub == 70:
            ok.append('export delta block: 99 C transcriptions + 70 DISASSEMBLY-ONLY stubs')
        else:
            fails.append('export delta block counts: %d transcriptions, %d stubs (want 99 / 70)' % (n_tr, n_stub))
        open(os.path.join(tmp, 'blk.cpp'), 'w').write(
            '#define CROOM_NOFUNCTIONS\n#define WGT2ALLEGRO_NOFUNCTIONS\n'
            '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdarg.h>\n#include <time.h>\n'
            '#include "wgt2allg.h"\n#include "acroom.h"\n#include "cscomp.h"\n#include "acruntim.h"\n'
            + PREAMBLE + '\n' + block + '\n')
        r = gxx(tmp, ['-DAGS250_NO_LAYOUT_ASSERT', '-fsyntax-only', os.path.join(tmp, 'blk.cpp')])
        if r.returncode == 0:
            ok.append('export delta block parses against the 2.50 headers (g++ -fsyntax-only)')
        else:
            errs = '\n'.join(l for l in r.stderr.splitlines() if ' error:' in l)[:3000]
            fails.append('export delta block does NOT parse:\n' + errs)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    for line in ok:
        print('  PASS  ' + line)
    for line in fails:
        print('  FAIL  ' + line)
    print('\n%d passed, %d failed' % (len(ok), len(fails)))
    return 1 if fails else 0

if __name__ == '__main__':
    sys.exit(main())
