# AGS 2.50 source delta — measured evidence and what was applied

Baseline: the committed 2.06 tree (`ags206`, commit 6cab7c6). Image: `orig/ac.coff`
(md5 9b987994d150919990fe022f08ed6f65, 2,044,928 bytes, identical to
`/workspace/unpacked/ags-25/acdos.coff`). Everything below is either measured from that
image or marked as an inference/transcription inheriting the report that made it.

Sources used, in order of authority:

1. `/workspace/research/export_chain.md` + `.json` — the 2.05→2.50 export chain
   (preferred over the DELTA reports for the export table, as instructed).
2. `/workspace/work/ags207/DELTA.md` (2.06→2.07), `/workspace/work/ags220/DELTA.md`
   (2.07→2.20), `/workspace/work/ags250/DELTA.md` (2.06→2.50) and
   `/workspace/work/ags250/new_exports_disasm.txt` (annotated CFG listings of the 2.50
   exports that 2.06 lacks).

## 1. Anchor addresses (2.50)

| symbol | 2.50 VMA | how it is fixed |
|---|---|---|
| `play` (GameState) | 0x18D820 | fwrite/fread pair `push 0xd84; push 0x18d820` (DELTA 250 §1.1) |
| `game` (GameStruct) | 0x176598 | .tra loader `cmp ds:0x176c8c` = uniqueid (+0x6F4) and `fread(game+0,0xf30)` (DELTA 250 §4.1) |
| `game.options` | 0x1765cc = game+0x34 | 22 consecutive DWORDs (DELTA 250 §4.4) |
| `scAdd_External_Symbol` | 0x45180 | registration cluster 0x34FC7..0x36137, 249 entries (export_chain) |
| `palette` | 0x18E5A4 | export registration (`orig/ac_export_addrs.txt`) |
| `savegameindex` | 0x18E55C = play+0xD3C | export registration; = `play.filenumbers[20]` |
| `character` / `player` | runtime pointers | `*(void**)0x1774C0` (= `game.chars`) and `*(void**)0x18E9BC` (`playerchar`) |

## 2. What was applied to the source

### 2.1 GameState (src/acruntim.h) — sizeof 0xD84, asserted

Full 2.50 map with the offset of every field in a comment and compile-time asserts for:
sizeof == 0xD84; fast_forward 0x14C, globalscriptvars 0x16C, play_invorder 0x624,
char_width 0x87E, bad_parsed_word 0xCCE, playmp3file_name 0xD68. The three deltas required
in order: 2.07 (cur_music_number, music_repeat, char_scaled_width/height[50],
music_master_volume, walkable_areas_on[16]) → 2.20 (sierra_inv_color, talkanim_speed,
background block +8, no_fade → next_screen_transition, entered_at_x/y, want_speech,
skip_display, stop_dialog_at_end, char_sprwidth/height[100]) → 2.50 (the 22 ints at
0xF8..0x14C, globalscriptvars 100→300, inv_order[100] → play_invorder[300],
char_width/height/zoom[150], the tail: num_parsed_words/parsed_words[15], raw_modified,
room_changes, playmp3file_name[25]).

### 2.2 GameStruct (src/acroom.h) — flat 2.50 layout, asserted

`int options[22]` at 0x34 (this is the one real *type* change: 2.06 had `unsigned char
options[20]` at +0x1E), numviews 0x6C4, numcharacters 0x6C8, totalscore 0x6D0,
numinvitems 0x6D4 (short), numdialog 0x6D8, numdlgmessage 0x6DC, numfonts 0x6E0, uniqueid
0x6F4, numcursors 0x6FC, chars 0xF28 (pointer, stride 0x30C), fontflags 0xF30,
fontoutline 0xF3A, spriteflags[6000] 0xF44, invinfo[300] 0x26B4, mcurs[10] 0x76A8, the two
pointer arrays at 0x7798/0x79F0. All offsets asserted. The 2.06 members whose 2.50 offset
was NOT located (paluses, defpal, iface, numiface, globalscript, charcond, invcond,
compiled_script, playercharacter, messages, numlang, langcodes, reserved) are kept in an
`UNPLACED` block at placeholder offsets — commented as such, so the 2.06 engine code still
compiles but their offsets must not be read as measurements.

Arrays that the 2.50 map proves with exact ends:
`spriteflags` 0xF44 + 6000 = 0x26B4; `invinfo` 0x26B4 + 300*0x44 = 0x7664 (see §5.1 for
the 0x44 remainder); `mcurs` 0x76A8 + 10*0x18 = 0x7798 = the character pointer array
(0x7798 + 150*4 = 0x79F0 = the inventory pointer array).

### 2.3 Script engine: SeeR → AGSScript / SCOM3 (2.20)

`src/cscomp.h` is new: the SCOM/AGSScript interface the 2.20 engine calls (`SCOM_VERSION`,
`ENDFILESIG`, `ccScript`, `ccInstance`, `scVar`, `scAdd_External_Symbol`,
`ccCreateInstance`, `ccFreeInstance`, `ccCallInstance`, `ccGetSymbolAddr`) with the SeeR
names kept as compatibility macros so the 2.06 bodies still compile. The 2.06
`scInit_SeeR()` call is gone (commented). The member layouts of `ccScript`/`ccInstance`
are the SeeR-era ones carried over: they are NOT measured in this tree.

### 2.4 Script exports (src/ac.cpp)

`setup_script_exports()` now holds the **249 registrations of the 2.50 cluster in the
measured order** (byte-identical to `research/export_chain.json versions["2.50"]`;
`tools/verify_250.py` checks it). The two computed registrations `character` and
`player` stay where 2.06 had them (they are outside the cluster in 2.50 too).

* Removed since 2.06 (7): `CapturedPrint`, `CaptureScreen`, `EndCapture`,
  `GetLanguageString`, `GetPalette`, `SetPalette`, `interface`. Their 2.06 C bodies are
  left in the file (the image proves only that they are no longer *registered*; whether the
  functions still exist in 2.50 is not measured).
* Added since 2.06 (172 = 170 functions + 2 data objects), in the block delimited by
  `// >>> AGS 2.50 EXPORT DELTA BLOCK` in src/ac.cpp:
  * **99 C transcriptions** — 36 from DELTA 250 §3.4 (2.50 bodies) and 63 from DELTA 220
    §3.4 (2.20 bodies, carried over because no 2.50 transcription was made). Each function
    says which one it is, and the 2.20 ones warn that the 2.50 body was not re-derived.
  * **70 DISASSEMBLY-ONLY stubs** — the 70 new exports with no C transcription. The body is
    `return export_not_implemented(name, 0x...)`, which reports the name and the original
    2.50 address through `quit()`; the comment carries the measured facts (address, insn
    count, CFG extent, quit strings, play/game offsets touched, argc measured from the
    prologue) and the reference `new_exports_disasm.txt entry "<idx> <Name>"`. **No
    behaviour was invented for them.**
  * `AnimateCharacter` is the 171st: it already exists in the 2.06 ac.cpp and is now
    registered. Its 2.50 body is a 15-insn wrapper pushing 5 args to 0x23C98 — the 2.06
    body in this tree is therefore STALE (see §5.3).
  * The 2 data objects: `palette` → `&palette[0]` (the existing `color palette[256]`),
    `savegameindex` → `&play.filenumbers[0]`.
* 2.20 engine globals the new exports need: `guis` (InterfaceGUI*, 20 × 0x184),
  `numguis`, `scalex`, `scaley`, `viewport_x`, `viewport_y` — declared in acruntim.h and
  defined in ac.cpp with the 2.20 addresses; the 2.50 addresses of these globals were NOT
  located.
* `InterfaceGUI` (0x184, asserted), `Control` (only +0x28 named), `ObjectInfo` (0x20,
  asserted) and the 2.20 CharacterInfo fields `following/followinfo/idleview/idletime/
  idleleft/transparency` (which occupy 2.06's `reserved[4]` bytes) are declared with the
  measured offsets and a note where the 2.50 body was not re-checked.
* `ObjectInfo`/`objects`, `spritebitmaps`, `room`, `pause_count`, `transtree`, the
  `SOUNDCLIP` type etc.: 2.20/2.50 symbols the transcriptions call that the 2.06 tree does
  not define. They are declared in one commented block in ac.cpp with their image address;
  prototypes that the transcription does not establish are left open (`(...)`).

### 2.5 Adaptations made to the transcriptions (all marked ADAPT in the code)

| what | 2.20 transcription | 2.50 source | why |
|---|---|---|---|
| `play.char_sprwidth/char_sprheight` | 2.20 names | `play.char_width/char_height` | same per-character cache, 2.50 map §2 |
| `play.next_screen_transition` | 2.20 name | `play.fade_effect` | 2.50 map: fade_effect at 0x164 |
| `ds:0x1728e4/0x1728e8/0x181c04` | pseudo-token | `*(int *)0x...` / `*(block *)0x...` | the transcripts' own address notation, kept literal |
| `objects[i].pic`, `.transparency`, `.animating`, `.on` | 2.20 ObjectInfo | `struct ObjectInfo` (2.20-measured) | 2.50 table layout unmeasured |
| `screenover[i].bitmap` | 2.20 field | `screenover[i].pic` | same slot +0x00 in the 2.06 struct |
| `views[v].loops[l].frames[f]`, `numLoops` | 2.20 ViewStruct | `views[v].frames[l][f]`, `numloops` | 2.06 ViewStruct shape |
| `*(int *)(game_base + 0x8558 + item*0x14)` (SetInvItemPic) | 2.20 stride-0x14 table | `game.invinfo[item].pic` | 2.50 invinfo 0x44, pic at +0x1C (DELTA 250 4.3) |
| `stop_dialog_at_end` as a char at play+0x464 (StopDialog) | 2.20 | `play.stop_dialog_at_end` (int, 0xC30) | 2.50 map |
| `d->vtable->set_volume(d, v)` | 2.20 virtual call | `soundclip_set_volume(d, v)` placeholder | SOUNDCLIP layout unmeasured |
| `char buf[/* -0x1f4 */]`, `buf` in PlayAmbientSound | — | sized `char buf[0x1fc]` / `0x1f4` / local `buf[64]` | the transcription left the size in a comment |
| `get_listbox(guin, objn, ...)`, `create_bitmap(0,0,...)`, `play.screen_tint = ...` | — | 2-arg call / `create_bitmap(0,0)` / `= 0` with UNRESOLVED note | the transcriptions had `...` placeholders |
| PlayAmbientSound tail, SaveGameSlot room-script sync | — | comment-only, UNRESOLVED | PARTIAL transcriptions (DELTA 250 U15, DELTA 220 3.4.47) |

## 3. How this tree was verified

`python3 tools/verify_250.py` (needs only g++, no DJGPP/Allegro: it generates minimal
stub headers in a temp dir, compiles the real headers with the asserts ON, and parses the
export block with `-fsyntax-only`). Last run: **8 passed, 0 failed**.

| check | result |
|---|---|
| layout asserts: GameState 0xD84, CharacterInfo 0x30C, InterfaceGUI 0x184, ObjectInfo 0x20, GameStruct offsets, options int[22] @0x34, InventoryItemInfo 0x44 | PASS |
| `setup_script_exports()`: 249 registrations | PASS |
| registration order/names == `export_chain.json versions["2.50"]` | PASS |
| 7 names removed relative to 2.06 absent | PASS |
| every exported function resolves to a definition in src/ (or libc for StrComp/StrCopy/StrLen) | PASS |
| data exports bound: game, gs_globals, mouse, palette, system, savegameindex | PASS |
| export block: 99 C transcriptions + 70 DISASSEMBLY-ONLY stubs | PASS |
| export block parses against the 2.50 headers | PASS |

Not verified (out of reach here): anything that needs a real build or a run — the tree
does not build (no DJGPP, Allegro 4.0.0 instead of the 3.1 in `deps/`, and the 2.50 MP3
decoder is not the Xing one 2.06 linked), so no instruction match, no run, no save-file
round trip.

## 4. What was NOT derived (unresolved)

| # | item |
|---|---|
| 1 | **A 2.50 function symbol list.** `orig/ac_symbols.txt` is the scaffold's 178-name transfer (library side + 19 export names); it does not cover the engine. `orig/ac_export_addrs.txt` adds the 249 measured export VMAs (with CFG extents where the disassembly exists). The 79 exports that 2.06 already had and every non-export function have **no 2.50 extent** measured here, and no new names were invented. Per-function symbol definitions need fresh RE. |
| 2 | The Windows image (`orig/acwin.exe`, same 2.50.390 build, 8 s earlier) was used only for the version strings. No Windows-side deltas were derived. |
| 3 | The 2.50 addresses of the 2.20 globals (`guis`, `numguis`, `scalex/scaley`, `viewport_x/y`, `pause_count`, `curscript`, `music_type`, `transtree`, ...) — only their 2.20 address, or the 2.50 callee address, is known. |
| 4 | The 2.50 bodies of the 63 exports transcribed from the **2.20** image, and of `AnimateCharacter`. They must be diffed against `new_exports_disasm.txt` before matching; the struct layouts changed under all of them (CharacterInfo 0x140→0x30C, GameState 0x468→0xD84). |
| 5 | The 70 DISASSEMBLY-ONLY exports have no C (deliberately — the instruction was not to invent any). |
| 6 | 2.50 GameStruct members the DELTA could not place (the `UNPLACED` block); the 0x44-byte leftover between `invinfo[300]` and `mcurs`; the identity of the two pointer arrays at 0x7798/0x79F0; `game.unknown_6CC`; `unknown_F2C`. |
| 7 | The 2.50 semantics of options indices 1,2,3,4,6,8,9,11,12,13,14,16,18 (17 is dormant), the exact length of `game.options[]` (>= 22, modelled as 22). |
| 8 | The 2.50 GUI/audio/parser/i18n/**subsystems** behind the new exports — the tree declares the symbols the bodies call, but does not implement them (that is 2.20 source-reconstruction work, not the 2.50 export delta). |
| 9 | A build. `Makefile.dj` is the 2.06 one (still links `seer`, Allegro 3.1); the 2.50 build needs Allegro 4.0.0 ("Allegro 4.0.0, djgpp" is a string in the DOS image) and the 2.50 MP3 decoder. No DJGPP run was attempted. |
| 10 | The repo-root `STATUS.md` table was not touched (it is outside this directory) — 2.50 should stay at 0/0/0. |

## 5. Claims in DELTA.md that measurement contradicts

### 5.1 DELTA 250 §4.2/§4.3 — the `invinfo` size and its end offset are wrong twice

The report writes `fread(0x178c4c, 0x44, numinvitems) ; invinfo[100] (+0x26B4)` and then
"Check: ... 0x26B4 + 100*0x44 = 0x5374", and §4.3 tabulates `invinfo[100] 6800`.
* `100*0x44 = 0x1AC0`, so `0x26B4 + 0x1AC0 = 0x4174` — not 0x5374.
* The count is not 100 either: **MAX_INV is 300 in 2.50** (the same report's §2.1 derives
  `MAX_INV 100 -> 300` from `play_invorder[300]` and `CharacterInfo.inv[300]`), so
  `invinfo[MAX_INV]` ends at `0x26B4 + 300*0x44 = 0x7664`.
* `0x76A8 (mcurs, measured) - 0x7664 = 0x44`: exactly **one** 0x44-byte element is left
  over, not the 0x1200 the "0x5374" figure implies. Whether that is a 301st entry or a
  separate field is unresolved; this tree models it as an explicit `unknown_7664[0x44]`
  so the asserted `mcurs == 0x76A8` holds.

### 5.2 DELTA 250 §2.1 — the count of the inserted ints is wrong (its own table says 22)

§2.1 states "17 ints = 0x44 bytes" and "(0x138..0x14C = 21 ints, and 0x0F8..0x134 = 16
ints: 37 ints = 0x94 bytes in total)". The tabulated map has **22** ints inserted between
`text_speed` (0xF4) and `bg_frame` (0x150) — 0x0F8..0x14C inclusive = 0x58 bytes — and
0x138..0x14C is **6** ints, not 21. (The task brief repeats "21 new ints".) The map
itself is right and is what the header implements (asserted: 0xD84, bg_frame 0x150).

### 5.3 DELTA 250 §3 — the 172/7 numbers are a 2.06 baseline, not a 2.20 one

This is the same finding `research/export_chain.md` §7.3 already records: the report's
"NEW" column compares every row against 2.06, so the 172 "new" exports are not the
2.20→2.50 delta. Measured: 2.50 adds 96 registrations relative to 2.20 (95 functions +
`savegameindex`) and removes 6 (`CallGlobalScript`, `CaptureScreen`, `CapturedPrint`,
`EndCapture`, `GetLanguageString`, `interface`); relative to 2.06 it adds 172 and
removes 7 (the same six plus `GetPalette` and `SetPalette`). The report never lists the
removals. This tree registers the 249 of 2.50, so the chain comes out right.

### 5.4 DELTA 250 §3.4 / U1 — "the other 136 have the identical annotated listing"

In `new_exports_disasm.txt` the 172 records are: 170 annotated function listings and 2
two-line records marked `[DATA SYMBOL, not code]` (`palette`, `savegameindex`). So 134
functions are disassembly-only, not 136; the 136 counts the two data objects, which have
no listing (and no insns). Consistent with §3.3's "C transcribed: no" column, but not
with the sentence in §3.4.

### 5.5 The 2.50 export list itself and the GameState/GameStruct maps agree

Cross-checked against `export_chain.json`: all 249 rows of DELTA 250 §3.1 match in order,
name and address; the six data symbols match; the 2.06 baseline quoted there (84 entries,
0x18183..0x18759) matches. The GameState map of §2 sums to 0xD84 with no gap, and the
GameStruct fields of §4.3 that this header models all match their asserted offsets.

## 6. Files touched or added (all inside `ags250/`)

| path | what |
|---|---|
| `src/acruntim.h` | 2.50 GameState (0xD84) + asserts; 2.20 GUI/viewport globals |
| `src/acroom.h` | CharacterInfo 0x30C + 2.20 follow/idle fields; InterfaceGUI 0x184; Control; ObjectInfo 0x20; 2.50 GameStruct (options int[22], invinfo[300], mcurs[10]); OPT_* 13..21 |
| `src/cscomp.h` | SCOM/AGSScript interface (new) |
| `src/ac.cpp` | version strings; SCOM types; field/option renames; 2.20 globals; the export delta block (99 transcriptions + 70 stubs + placeholder declarations); 2.50 `setup_script_exports()` (249) |
| `orig/ac_exports.txt` | 251 export names (`character`, `player` + the 249 in image order) |
| `orig/ac_export_addrs.txt` | name;vma;cfg_extent;kind;name_string_vma;registration_site |
| `orig/ac_exports_raw.txt` | removed (scaffold scratch dump, not a symbol file) |
| `tools/verify_250.py` | the static verification described in §3 |
| `README.md`, `binary_matching.txt`, this file | status |
