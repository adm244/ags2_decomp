# AGS 2.x version deltas (2.00 - 2.72)

Machine-readable twin: `version_deltas.json` (same data, same order).

## What this is

A per-version delta corpus for reconstructing Adventure Game Studio 2.x engine source. Every claim
is taken from the official per-version `CHANGES.TXT` shipped inside that version archive
(`ref/re-notes/ags-archives/agsNNN/DOCS/CHANGES.TXT` or `.../docs/CHANGES.TXT`), which is a
cumulative revision history: each archive file starts with its own entry and repeats every earlier
entry below. For each version we read ONLY that version own entry (the block at the top of its own
file and, where present, the sub-release entries it owns).

Secondary source: `ags2_decomp/ags20{0..5}/README.md` - the decompilation repository per-version
Functions added / Functions modified lists (internal function names, not script functions) and
toolchain facts (compiler, Allegro, SeeR, JGMOD, libamp, build dates). `ags2_decomp` has no
README for 2.06 or later (`ags2_decomp/STATUS.md` shows 2.06+ at 0/0%); 2.06 has no decomp README
at all. The decomp READMEs exist only for 2.00-2.05.

## Citation convention

- Citation form is `<archive>/<DOCS|docs>/CHANGES.TXT:<line>`; the archive folder is under
  `ref/re-notes/ags-archives/`. Example: `ags206/DOCS/CHANGES.TXT:17` = line 17 of
  `ref/re-notes/ags-archives/ags206/DOCS/CHANGES.TXT`.
- Every `quote` is a verbatim substring of the cited line; `build_version_deltas.py` resolves each
  quote to a line number and aborts if a quote cannot be found, so no line number is hand-typed.
- The JSON `zip` field is the archive folder (`ags-archives/agsNNN`); the archive folders contain
  only the extracted DOCS tree, no .zip file and no manifest of original zip names.
- Where a changelog names no function explicitly (most 2.0x entries) the corresponding list is empty
  and the notes say so; nothing was invented.

## Reproduction

- `spec/spec_a.py` (2.00-2.15), `spec/spec_b.py` (2.20-2.40), `spec/spec_c.py` (2.50-2.72) hold the
  hand-authored claims as (name, verbatim quote) pairs.
- `python3 build_version_deltas.py` resolves quotes to line numbers and writes `version_deltas.json`;
  `python3 md_build.py` renders this file; `python3 verify_citations.py` re-checks every citation in the JSON
  against the source line (latest run: 776 citations, 0 mismatches).
- `check_quotes.py` lists unmatched quotes without stopping at the first one.

## Coverage

| Version | Date (changelog header) | Archive | Added | Modified | Format | Sub-releases |
|---|---|---|---|---|---|---|
| 2.00 | September 1999 | ags200 | 0 | 0 | 6 | - |
| 2.01 | September 1999 | ags201 | 0 | 0 | 6 | - |
| 2.02 | September 1999 | ags202 | 0 | 1 | 5 | - |
| 2.03 | November 1999 | ags203 | 4 | 0 | 7 | - |
| 2.04 | January 2000 | ags204 | 1 | 0 | 6 | - |
| 2.05 | February 2000 (2.05; SR-1 and SR-2 same month) | ags205 | 4 | 0 | 9 | 2.05 SR-1, 2.05 SR-2 |
| 2.06 | March 2000 (2.06; SR-1 same month) | ags206 | 7 | 0 | 9 | 2.06 SR-1 |
| 2.07 | April 2000 (2.07; SR-1..SR-4 May 2000) | ags207 | 11 | 1 | 6 | 2.07 SR-1, 2.07 SR-2, 2.07 SR-3, 2.07 SR-4 |
| 2.10 | July 2000 (header: 'VERSION 2.1, July 2000') | ags210 | 11 | 2 | 9 | - |
| 2.11 | July 2000 (2.11; SR-1 and SR-2 same month) | ags211 | 0 | 0 | 4 | 2.11 SR-1, 2.11 SR-2 |
| 2.12 | August 2000 | ags212 | 6 | 0 | 5 | - |
| 2.13 | November 2000 (documented inside ags214/DOCS/CHANGES.TXT; no ags213 archive exists) | ags214 | 7 | 0 | 9 | 2.13 SR-1, 2.13 SR-2, 2.13 SR-3 |
| 2.14 | January 2001 (2.14; SR-1 .. SR-5 January-February 2001) | ags214 | 9 | 0 | 4 | 2.14 SR-1, 2.14 SR-2, 2.14 SR-3, 2.14 SR-4, 2.14 SR-5 |
| 2.15 | February 2001 (2.15; SR-1..SR-3 February-March 2001) | ags215 | 4 | 0 | 7 | 2.15 SR-1, 2.15 SR-2, 2.15 SR-3 |
| 2.20 | April 2001 (header: 'VERSION 2.2, April 2001') | ags220 | 8 | 1 | 10 | - |
| 2.21 | August 2001 | ags221 | 8 | 4 | 6 | - |
| 2.22 | December 2001 | ags222 | 8 | 2 | 12 | - |
| 2.30 | January 2002 (header: 'VERSION 2.3, January 2002') | ags230 | 37 | 1 | 15 | - |
| 2.31 | March 2002 | ags231 | 6 | 3 | 6 | - |
| 2.40 | July 2002 (2.4; 2.4a and 2.4b July 2002) | ags240 | 19 | 6 | 14 | 2.4a, 2.4b |
| 2.50 | September 2002 (2.5; 2.5a, 2.5b same month) | ags250 | 10 | 2 | 20 | 2.5a, 2.5b |
| 2.51 | October 2002 (2.51; 2.51a same month) | ags251 | 4 | 0 | 13 | 2.51a |
| 2.52 | November 2002 | ags252 | 7 | 2 | 9 | - |
| 2.53 | January 2003 (documented inside ags254/docs/CHANGES.TXT; no ags253 archive exists) | ags254 | 12 | 1 | 15 | - |
| 2.54 | March 2003 | ags254 | 10 | 2 | 14 | - |
| 2.55 | May 2003 | ags255 | 10 | 0 | 11 | - |
| 2.56 | August 2003 (2.56; 2.56a and 2.56b same month) | ags256 | 16 | 0 | 17 | 2.56a, 2.56b |
| 2.60 | December 2003 (header: 'VERSION 2.6, December 2003:') | ags261 | 21 | 0 | 17 | 2.6 SP1 |
| 2.61 | May 2004 | ags261 | 13 | 3 | 19 | - |
| 2.62 | November 2004 | ags262 | 11 | 0 | 17 | - |
| 2.70 | May 2005 (header: 'VERSION 2.7, May 2005') | ags270 | 0 | 4 | 26 | - |
| 2.71 | December 2005 | ags271 | 3 | 0 | 21 | - |
| 2.72 | July 2006 | ags272 | 0 | 0 | 23 | - |

**Versions with an archive and a CHANGES.TXT (30):** 2.00, 2.01, 2.02, 2.03, 2.04, 2.05, 2.06, 2.07, 2.10, 2.11, 2.12, 2.14, 2.15, 2.20, 2.21, 2.22, 2.30, 2.31, 2.40, 2.50, 2.51, 2.52, 2.54, 2.55, 2.56, 2.61, 2.62, 2.70, 2.71, 2.72.

**Documented versions with NO archive of their own (3):**

- **2.13** - entry preserved in `ags214/DOCS/CHANGES.TXT` lines 96-118 (plus SR-1..SR-3 at lines 71-95). No `ags213` folder.
- **2.53** - entry preserved in `ags254/docs/CHANGES.TXT` lines 61-124. No `ags253` folder.
- **2.60 (2.6, Dec 2003)** - entry preserved in `ags261/docs/CHANGES.TXT` lines 194-330 (plus 2.6 SP1 at lines 170-193). No `ags260` folder.

**Versions with NO changelog anywhere in the archive set (not covered here):**

- **2.08, 2.09, 2.23, 2.24** - no VERSION header for any of these appears in any 2.x archive CHANGES.TXT; they are absent from the official revision history.

**Sub-releases** are recorded per version under `sub_releases` in the JSON and as subsections below:
2.05 SR-1/SR-2, 2.06 SR-1, 2.07 SR-1..SR-4, 2.11 SR-1/SR-2 (documented in ags212), 2.13 SR-1..SR-3,
2.14 SR-1..SR-5, 2.15 SR-1..SR-3, 2.4a/2.4b, 2.5a/2.5b (documented in ags251), 2.51a, 2.56a/2.56b,
2.6 SP1 (documented in ags261).

## Cross-version threads

### Script engine: SeeR -> AGSScript (SCOM3) at 2.20

- 2.00 toolchain is SeeR 0.92a (`ags2_decomp/ags200/README.md`), later 0.94a from 2.03 (`ags2_decomp/ags203/README.md`).
- 2.20: Completely re-written text script compiler and interpreter (`ags220/DOCS/CHANGES.TXT:7`), with a room/format bump
  (`ags220/DOCS/CHANGES.TXT:4-6`). **The changelog does not name SeeR, AGSScript or SCOM3** - those names come from
  `ags2_decomp/README.md:12`: the 2.20 milestone is described as the version that switched from SeeR to AGSScript (SCOM3, custom implementation).
- 2.20 also removed SetPalette/GetPalette (`ags220/DOCS/CHANGES.TXT:12`), added 8 functions and raised the sprite limit 1900 -> 5000.
- Later script-language evolution is in the per-version entries: 2.61 operators % ! ^ << >>, 2.70 object-based scripting/enums/float/structs, 2.71 friendly strings, 2.72 System./Room. properties.

### Libraries and compiler

| Version | Evidence |
|---|---|
| 2.00-2.02 | DJGPP 2.0.1, GCC 2.8.1, Allegro 3.1 (19990103), SeeR 0.92a, JGMOD 0.99, libamp 0.2 (`ags2_decomp/ags200..202/README.md`) |
| 2.03 | SeeR 0.94a; first Windows binary: Visual C++ 6.0, Allegro 3.9.27 WIP (`ags2_decomp/ags203/README.md`) |
| 2.04-2.05 | same libs; 2.05 Windows stays at the 2.04 binary |
| 2.30 | Allegro 4.0 in both engines (from 3.1 DOS and 3.9.37 Win); ALMP3 v1.5 MP3 player (`ags230/DOCS/CHANGES.TXT:80`) |
| 2.50 | MP3 decoder Xing -> mpg123 for licensing (`ags250/docs/CHANGES.TXT:81`) |
| 2.51 | Allegro upgraded again (`ags251/docs/CHANGES.TXT:63`); plugins (IAGSEngine) from 2.51 (`ags251/docs/CHANGES.TXT:9`) |
| 2.53 | editor moved to a newer wxWindows (`ags254/docs/CHANGES.TXT:123`); 800x600 support |
| 2.70 | MOD music player JGMOD -> DUMB; IT format supported (`ags270/docs/CHANGES.TXT:83,85`) |

### Platform availability (DOS / Windows / Linux)

- 2.00-2.02: DOS only in the changelog; the first Windows port appears as a beta in **2.03** (`ags203/DOCS/CHANGES.TXT:40`).
- 2.05: Windows binary NOT rebuilt, still 2.04 (`ags205/DOCS/CHANGES.TXT:38`).
- 2.06: Windows still the beta DirectX port (`ags206/DOCS/AGSWIN.TXT:1`).
- 2.07: Windows engine withdrawn (`ags207/DOCS/CHANGES.TXT:56`); **2.13** declares the Windows engine complete (`ags214/DOCS/CHANGES.TXT:97`).
- 2.54: first Linux engine, separate download by Shawn Walker (`ags254/docs/CHANGES.TXT:6`).
- 2.71: DOS engine discontinued, Target DOS option removed (`ags271/docs/CHANGES.TXT:73`).

### Data / room format bumps called out by the changelogs

| Version | Quote | Citation |
|---|---|---|
| 2.01 | NOTE: You will need to upgrade your game to use the new engine. | `ags201/DOCS/CHANGES.TXT:4` |
| 2.03 | IMPORTANT: Your game, and all your room files, need to be upgraded to use the | `ags203/DOCS/CHANGES.TXT:4` |
| 2.20 | There have been major under-the-hood changes to AGS this version | `ags220/DOCS/CHANGES.TXT:4` |
| 2.30 | This version of AGS has undergone major changes, and so the engine can | `ags230/DOCS/CHANGES.TXT:4` |
| 2.40 | Graphical scripts have been removed from this version. | `ags240/docs/CHANGES.TXT:26` |
| 2.50 | Graphical scripts and Animations have been removed completely from | `ags250/docs/CHANGES.TXT:4` |
| 2.61 | Encrypted strings in compiled files | `ags261/docs/CHANGES.TXT:77` |

## Highlights for the versions we reconstruct next

### 2.06 (March 2000) - five most important deltas
1. **Character numbers exposed to the Animation Editor** - object number = character number + 100
   (`ags206/DOCS/CHANGES.TXT:9`). A new addressing convention for characters in object/graphical-script commands.
2. **Max characters raised 15 -> 50** with a scroll bar in the character editor
   (`ags206/DOCS/CHANGES.TXT:13`) - directly sizes the character array / CharacterInfo table.
3. **New script function set (7)**: AreCharObjColliding, Wait, DisableInterface, EnableInterface,
   SetBackgroundFrame, SetGlobalInt, GetGlobalInt (`ags206/DOCS/CHANGES.TXT:17-18`) - the only
   script functions the 2.06 entry names.
4. **New room event "Enters screen after fade-in"** (`ags206/DOCS/CHANGES.TXT:15`) plus the
   "instant-change between rooms" option (`:19`) - room-event table and room-transition path.
5. **Display/audio additions**: 320x240 and 640x480 letterbox-mode option (`:22`) and WAV background
   music support (`:23`); 2.06 SR-1 adds JASC palette import (`:5`).

### 2.07 (April 2000, SR-1..SR-4 May 2000) - five most important deltas
1. **Interface system completely rewritten and renamed the GUI system**
   (`ags207/DOCS/CHANGES.TXT:36`) - the single biggest structural change of the 2.0x line.
2. **11 new script functions** - GetCurrentMusic, SetMusicRepeat, SetMusicVolume, MoveCharacterDirect,
   ChangeCharacterView, PauseGame, UnPauseGame, LoseInventory, SetLabelText, FileWriteInt, FileReadInt
   (`ags207/DOCS/CHANGES.TXT:39-41`); SR-1 adds ShakeScreen, SetMusicMasterVolume, SetSoundVolume,
   RemoveWalkableArea, RestoreWalkableArea (`:22-23`).
3. **unhandled_event script event introduced** in 2.07 SR-2 (`ags207/DOCS/CHANGES.TXT:13`) - a new
   script callback the engine must call.
4. **Windows engine withdrawn** (`ags207/DOCS/CHANGES.TXT:56`) and **techinfo.txt shipped for the first
   time** (`:54`) - contemporary .CHA layout documentation, first present in this version DOCS/ folder.
5. **"room data segment size has changed" bug fixed** (`ags207/DOCS/CHANGES.TXT:46`) and **S3M music
   support added** (`:53`).

## Per-version detail

### 2.00

- Date: September 1999
- Archive: `ags-archives/ags200`; changelog entry header: `ags200/DOCS/CHANGES.TXT:3` - VERSION 2.00, September 1999

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Engine and editor completely rewritten - this is the 2.x baseline | Complete re-write of both the Room Editor and the engine. | `ags200/DOCS/CHANGES.TXT:4` |
| Script language described only as much more powerful; no function is named | Much more powerful text script: you can do a lot more with it. | `ags200/DOCS/CHANGES.TXT:15` |
| Max loops per view raised 4 -> 8 | Increased max loops per view to 8 instead of 4. | `ags200/DOCS/CHANGES.TXT:16` |
| Single standalone EXE build | You can build a single EXE file for your game. | `ags200/DOCS/CHANGES.TXT:21` |
| Scrolling rooms, character scaling, NPCs, conversations (Dialog Editor) | Scrolling rooms. | `ags200/DOCS/CHANGES.TXT:11` |
| Baselines for objects | Baselines for objects, useful for objects lying flat on the ground | `ags200/DOCS/CHANGES.TXT:18` |

**Notes:** First 2.x release; the changelog is a feature list, not a delta from a 2.x predecessor, and names no script functions. ags2_decomp/ags200/README.md has no 'Changes' section (it is the baseline commit) but records the 1999-09-17 build 2.00.028 and the toolchain: DJGPP 2.0.1, GCC 2.8.1, Allegro 3.1 (19990103), SeeR 0.92a, JGMOD 0.99, libamp 0.2.

**Decompilation README** (`ags2_decomp/ags200/README.md`):

- Toolchain: Build 2.00.028, 17 September 1999 15:38:58; DJGPP 2.0.1; GCC 2.8.1; Allegro 3.1 (19990103); SeeR 0.92a; JGMOD 0.99; libamp 0.2; CLIB32 1.1; Script Editor 1.2; PathFinder 2.0; MouseLib32; ChrisRoom 2.00; WGT2Allegro
- Functions added (internal names, 0): -
- Functions modified (internal names, 0): -

### 2.01

- Date: September 1999
- Archive: `ags-archives/ags201`; changelog entry header: `ags201/DOCS/CHANGES.TXT:3` - VERSION 2.01, September 1999

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Room/game data format bump: every game must be re-saved in RoomEdit | NOTE: You will need to upgrade your game to use the new engine. | `ags201/DOCS/CHANGES.TXT:4` |
| Custom fonts added, SCI font format only at this stage | Added custom font support; but currently, you can only import SCI fonts. | `ags201/DOCS/CHANGES.TXT:14` |
| Characters gain a Talking view (animation during dialogs) | Characters can now have a Talking view, which allows animation in dialogs | `ags201/DOCS/CHANGES.TXT:6` |
| Graphical-script command 'If inventory %d was used' | If inventory %d was used | `ags201/DOCS/CHANGES.TXT:15` |
| Dialog options can wrap to more than one line | Dialog options can now wrap to more than one line | `ags201/DOCS/CHANGES.TXT:9` |
| RunDialog only documented (not added) in this release | Documented RunDialog text script function | `ags201/DOCS/CHANGES.TXT:17` |

**Notes:** The changelog names no newly added text-script function; RunDialog is described as documented. ags2_decomp/ags201/README.md records 1 added internal function (restart_game) and 16 modified (post_script_cleanup, check_controls, draw_interface, draw_screen_background, quit, load_game_file, _display_at, DisplaySpeech, check_click_on_object, check_click_on_character, ProcessClick, GetLocationName, run_graph_commandlist, do_conversation, load_game, main).

**Decompilation README** (`ags2_decomp/ags201/README.md`):

- Toolchain: Build 2.01.031, 24 September 1999 15:53:21; DJGPP 2.0.1; GCC 2.8.1; Allegro 3.1 (19990103); SeeR 0.92a; JGMOD 0.99; libamp 0.2
- Functions added (internal names, 1): restart_game
- Functions modified (internal names, 16): post_script_cleanup, check_controls, draw_interface, draw_screen_background, quit, load_game_file, _display_at, DisplaySpeech, check_click_on_object, check_click_on_character, ProcessClick, GetLocationName, run_graph_commandlist, do_conversation, load_game, main

### 2.02

- Date: September 1999
- Archive: `ags-archives/ags202`; changelog entry header: `ags202/DOCS/CHANGES.TXT:3` - VERSION 2.02, September 1999

**Functions added:** none named in the changelog.

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| StrCat | Added crash protection to the StrCat function | `ags202/DOCS/CHANGES.TXT:13` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| New MIDI driver: software wavetable synth over the digital sound driver | New MIDI driver: Software wavetable synth, uses the digital sound driver | `ags202/DOCS/CHANGES.TXT:15` |
| Engine debugging options (TECHDBG.TXT) | Added engine debugging options. | `ags202/DOCS/CHANGES.TXT:21` |
| 640x400 object sprite import | Added sprite import support for 640x400-resolution object graphics. | `ags202/DOCS/CHANGES.TXT:12` |
| 'Player can't skip speech' option | Player can't skip speech | `ags202/DOCS/CHANGES.TXT:6` |
| SCI font auto-recover | added an Auto-Recover feature | `ags202/DOCS/CHANGES.TXT:10` |

**Notes:** Changelog names no newly added script function; StrCat is the only named function (hardening). ags2_decomp/ags202/README.md records 4 added internal functions (offset_over_inv, update_invorder, GetInvName, _sc_strcat) and 26 modified (incl. wloadfont, run_event_block_inv, __actual_invscreen, preparesavegamelist, clibfopen).

**Decompilation README** (`ags2_decomp/ags202/README.md`):

- Toolchain: Build 2.02.035, 2 October 1999 16:49:08; DJGPP 2.0.1; GCC 2.8.1; Allegro 3.1 (19990103); SeeR 0.92a; JGMOD 0.99; libamp 0.2
- Functions added (internal names, 4): offset_over_inv, update_invorder, GetInvName, _sc_strcat
- Functions modified (internal names, 26): wloadfont, enable_cursor_mode, disable_cursor_mode, run_event_block_inv, check_controls, draw_interface, draw_screen_background, atexit_handler, load_game_file, play_audio_clip_by_index, add_inventory, run_event_block, ProcessClick, do_movelist_move, newmusic, GetLocationName, script_debug, run_graph_commandlist, save_game, load_game, __actual_invscreen, setup_script_exports, mainloop, main, preparesavegamelist, clibfopen

### 2.03

- Date: November 1999
- Archive: `ags-archives/ags203`; changelog entry header: `ags203/DOCS/CHANGES.TXT:3` - VERSION 2.03, November 1999

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| MoveCharacterToHotspot | New text script functions MoveCharacterToHotspot, DisplaySpeech, NewRoomEx. | `ags203/DOCS/CHANGES.TXT:9` |
| DisplaySpeech | New text script functions MoveCharacterToHotspot, DisplaySpeech, NewRoomEx. | `ags203/DOCS/CHANGES.TXT:9` |
| NewRoomEx | New text script functions MoveCharacterToHotspot, DisplaySpeech, NewRoomEx. | `ags203/DOCS/CHANGES.TXT:9` |
| MoveObject | a new text script command MoveObject | `ags203/DOCS/CHANGES.TXT:24` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Game and all room files require a load+save in RoomEdit (format bump) | IMPORTANT: Your game, and all your room files, need to be upgraded to use the | `ags203/DOCS/CHANGES.TXT:4` |
| Reason for the bump: support of the upcoming Windows version | to support the upcoming | `ags203/DOCS/CHANGES.TXT:6` |
| Windows port beta included for the first time | Included beta version of Windows port! | `ags203/DOCS/CHANGES.TXT:40` |
| Limits raised: 100 views, 200 dialog topics, 900 dialog messages | now 100 views, 200 dialog topic, 900 dialog messages. | `ags203/DOCS/CHANGES.TXT:37` |
| Very wide lo-res scrolling rooms | Allowed creation of very wide (eg. 700x200) lo-res scrolling rooms. | `ags203/DOCS/CHANGES.TXT:8` |
| Lucasarts-style inventory window | Lucasarts-style inventory window. | `ags203/DOCS/CHANGES.TXT:10` |
| Graphical script command 'Run dialog' | Added graphical script command | `ags203/DOCS/CHANGES.TXT:25` |

**Notes:** First release shipping a Windows build (ags2_decomp/ags203/README.md: 'This is the first version to include Windows binaries.', SeeR switched to 0.94a, Windows build uses Allegro 3.9.27/VC++ 6.0). ags2_decomp/ags203/README.md records 8 added internal functions (my_readkey, __sc_displayspeech, move_object, NewRoomEx, MoveObject, findfirst, findclose, findnext) and 31 modified.

**Decompilation README** (`ags2_decomp/ags203/README.md`):

- Toolchain: DOS build 2.03.039, 22 November 1999 11:23:35 - DJGPP 2.0.1, GCC 2.8.1, Allegro 3.1 (19990103), SeeR 0.94a, JGMOD 0.99, libamp 0.2; Windows build 2.03.039, 24 November 1999 21:56:48 - Visual C++ 6.0 build 8168, Allegro 3.9.27 WIP (MSVC), SeeR 0.94a
- Functions added (internal names, 8): my_readkey, __sc_displayspeech, move_object, NewRoomEx, MoveObject, findfirst, findclose, findnext
- Functions modified (internal names, 31): allocall, load_room, run_setup, prepare_text_script, post_script_cleanup, fix_bitmap_size, save_room_data_segment, load_new_room, run_animation_stage, update_stuff, printtext, draw_interface, atexit_handler, quit, load_game_file, break_up_text_into_lines, Display, play_flc_file, walk_character, do_movelist_move, SetPlayerCharacter, MoveCharacterToHotspot, cd_player_control, run_graph_commandlist, setup_script_exports, mainloop, main_game_loop, init_cd_player, main, preparesavegamelist, load_graphical_scripts

### 2.04

- Date: January 2000
- Archive: `ags-archives/ags204`; changelog entry header: `ags204/DOCS/CHANGES.TXT:3` - VERSION 2.04, January 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SaveScreenShot | Added SaveScreenShot text script function. | `ags204/DOCS/CHANGES.TXT:21` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Text-window background picture slot (COL/PIC) | Added support for using a background picture for text windows. | `ags204/DOCS/CHANGES.TXT:13` |
| Sprite transparency can use the top-left pixel | Added option to use top-left pixel of sprite as transparent colour | `ags204/DOCS/CHANGES.TXT:11` |
| Pixel-perfect click detection option | Added pixel-perfect click detection option | `ags204/DOCS/CHANGES.TXT:9` |
| Characters can be made invisible to hit-testing | Added option to make a character invisible to the hit-testing | `ags204/DOCS/CHANGES.TXT:7` |
| Windows beta improved | Made some improvements to the beta of the Windows version. | `ags204/DOCS/CHANGES.TXT:31` |
| Delete-sprite option added in editor (removed again in 2.06) | Added ability to delete sprites in the Sprite Manager. | `ags204/DOCS/CHANGES.TXT:20` |

**Notes:** ags2_decomp/ags204/README.md records 5 added internal functions (DisplayAlert, remove_screen_overlay, add_screen_overlay, SaveScreenShot, is_pos_in_sprite) and 29 modified; it marks atexit_handler/quit as macro-redefinition-only changes.

**Decompilation README** (`ags2_decomp/ags204/README.md`):

- Toolchain: DOS build 2.04.042, 8 January 2000 20:35:16 - DJGPP 2.0.1, GCC 2.8.1, Allegro 3.1 (19990103), SeeR 0.94a, JGMOD 0.99, libamp 0.2; Windows build 2.04.042, 11 January 2000 11:59:36 - Visual C++ 6.0 build 8168, Allegro 3.9.27 WIP, SeeR 0.94a
- Functions added (internal names, 5): DisplayAlert, remove_screen_overlay, add_screen_overlay, SaveScreenShot, is_pos_in_sprite
- Functions modified (internal names, 29): save_room, load_room, run_text_script, load_new_room, check_controls, update_stuff, draw_screen_background, draw_topbar, atexit_handler*, quit*, draw_button_background, _display_at, DisplaySpeech, DisplayMessage, CaptureScreen, EndCapture, CapturedPrint, run_event_block, check_click_on_object, is_pos_on_character, ProcessClick, GetLocationName, load_game, setup_script_exports, main_game_loop, main, mgetgraphpos, mgraphconfine, minstalled

### 2.05

- Date: February 2000 (2.05; SR-1 and SR-2 same month)
- Archive: `ags-archives/ags205`; changelog entry header: `ags205/DOCS/CHANGES.TXT:14` - VERSION 2.05, February 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetObjectPosition | Added text script functions SetObjectPosition and AreObjectsColliding. | `ags205/DOCS/CHANGES.TXT:31` |
| AreObjectsColliding | Added text script functions SetObjectPosition and AreObjectsColliding. | `ags205/DOCS/CHANGES.TXT:31` |
| GetPalette | Added GetPalette and SetPalette text script functions | `ags205/DOCS/CHANGES.TXT:32` |
| SetPalette | Added GetPalette and SetPalette text script functions | `ags205/DOCS/CHANGES.TXT:32` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Windows engine NOT updated: acwin.exe is still the 2.04 build | NOTE: The Windows version has not been updated to 2.05 | `ags205/DOCS/CHANGES.TXT:38` |
| New 'palette' variable type | New variable type | `ags205/DOCS/CHANGES.TXT:33` |
| Character export/import files (.CHA) | Added support for export/import of characters | `ags205/DOCS/CHANGES.TXT:20` |
| JPG backgrounds accepted | Added support for importing JPGs as background scene. | `ags205/DOCS/CHANGES.TXT:23` |
| Animating backgrounds | Added animating background support! | `ags205/DOCS/CHANGES.TXT:15` |
| BMP/PCX mask import for hotspots/walk-behinds | Added support for importing a BMP/PCX file as the mask | `ags205/DOCS/CHANGES.TXT:18` |
| Max inventory items raised (max 99 now) | max 99 now | `ags205/DOCS/CHANGES.TXT:25` |
| Room password option removed | Removed the room password option | `ags205/DOCS/CHANGES.TXT:36` |
| game.text_speed global variable | game.text_speed | `ags205/DOCS/CHANGES.TXT:26` |

**Notes:** Changelog names 4 added script functions. ags2_decomp/ags205/README.md records 4 added internal functions (AreObjectsColliding, scSetPal, scGetPal, lzwexpand_to_mem) and 15 modified; it notes the archive ships the old 2.04 Windows binary.

#### 2.05 - sub-release 2.05 SR-1 (February 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Undo feature in RoomEdit | Added Undo feature to roomedit. | `ags205/DOCS/CHANGES.TXT:10` |
| Dialog import/export in RoomEdit | Added option to import/export dialogs to roomedit. | `ags205/DOCS/CHANGES.TXT:11` |

#### 2.05 - sub-release 2.05 SR-2 (February 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| RoomEdit crash with animating backgrounds fixed | Fixed bug in roomedit with animating backgrounds | `ags205/DOCS/CHANGES.TXT:4` |
| RoomEdit recoverable after dialog-script error | Allowed to get back into roomedit if error with dialog script | `ags205/DOCS/CHANGES.TXT:5` |

**Decompilation README** (`ags2_decomp/ags205/README.md`):

- Toolchain: DOS build 2.05.046, 17 February 2000 18:30:18 - DJGPP 2.0.1, GCC 2.8.1, Allegro 3.1 (19990103), SeeR 0.94a, JGMOD 0.99, libamp 0.2; Windows: old binary, see 2.04
- Functions added (internal names, 4): AreObjectsColliding, scSetPal, scGetPal, lzwexpand_to_mem
- Functions modified (internal names, 15): load_lzw, save_room, load_main_block, load_room, load_new_room, draw_screen_background, DisplaySpeech, move_object, __actual_invscreen, setup_script_exports, mainloop, main, roomstruct, myputc, lzwexpand

### 2.06

- Date: March 2000 (2.06; SR-1 same month)
- Archive: `ags-archives/ags206`; changelog entry header: `ags206/DOCS/CHANGES.TXT:7` - VERSION 2.06, March 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| AreCharObjColliding | Added text script functions AreCharObjColliding, Wait, DisableInterface, | `ags206/DOCS/CHANGES.TXT:17` |
| Wait | Added text script functions AreCharObjColliding, Wait, DisableInterface, | `ags206/DOCS/CHANGES.TXT:17` |
| DisableInterface | Added text script functions AreCharObjColliding, Wait, DisableInterface, | `ags206/DOCS/CHANGES.TXT:17` |
| EnableInterface | EnableInterface, SetBackgroundFrame, SetGlobalInt, GetGlobalInt. | `ags206/DOCS/CHANGES.TXT:18` |
| SetBackgroundFrame | EnableInterface, SetBackgroundFrame, SetGlobalInt, GetGlobalInt. | `ags206/DOCS/CHANGES.TXT:18` |
| SetGlobalInt | EnableInterface, SetBackgroundFrame, SetGlobalInt, GetGlobalInt. | `ags206/DOCS/CHANGES.TXT:18` |
| GetGlobalInt | EnableInterface, SetBackgroundFrame, SetGlobalInt, GetGlobalInt. | `ags206/DOCS/CHANGES.TXT:18` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Character numbers exposed to the animation editor: object number = character number + 100 | Just use the character's number +100 as the object | `ags206/DOCS/CHANGES.TXT:9` |
| Max characters 15 -> 50 (scroll bar in character editor) | so you can now have up to 50 instead | `ags206/DOCS/CHANGES.TXT:13` |
| New room event 'Enters screen after fade-in' | Enters screen after fade-in | `ags206/DOCS/CHANGES.TXT:15` |
| Option for instant room change instead of fading | Added option for instant-change between rooms instead of fading. | `ags206/DOCS/CHANGES.TXT:19` |
| 320x240 and 640x480 letterbox-mode option | Added 320x240 and 640x480 letterbox-mode option. | `ags206/DOCS/CHANGES.TXT:22` |
| WAV background music support | Added WAV background music support. | `ags206/DOCS/CHANGES.TXT:23` |
| Text size fixed in high-resolution modes | Finally fixed the text size in high-resolution modes. | `ags206/DOCS/CHANGES.TXT:12` |
| CDAudio crash fixed | Fixed bug with CDAudio that was causing crashes. | `ags206/DOCS/CHANGES.TXT:24` |
| Editor delete-sprite option removed again (import a 1x1 sprite instead) | option because it was causing too many | `ags206/DOCS/CHANGES.TXT:27` |

**Notes:** Most-detail version for the reconstruction: no ags2_decomp README exists for 2.06 (ags2_decomp/STATUS.md shows 0/0% for 2.06; the decomp leads stop at 2.05 and resume at 2.20 per ags2_decomp/README.md). The archive has DOCS/AGS.TXT, AGSWIN.TXT (still the beta Windows DirectX port, AGSWIN.TXT:1), CHANGES.TXT, FUTURE.TXT, LICENSE.TXT, TECHDBG.TXT - and no techinfo.txt (first shipped in 2.07).

#### 2.06 - sub-release 2.06 SR-1 (March 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| JASC (Paint Shop Pro) palette file import | Added support for importing JASC (Paint Shop Pro) palette files. | `ags206/DOCS/CHANGES.TXT:4` |
| RoomEdit crash when game had more than 80 files fixed | Fixed bug where roomedit crashed if your game contained more than 80 files. | `ags206/DOCS/CHANGES.TXT:5` |

### 2.07

- Date: April 2000 (2.07; SR-1..SR-4 May 2000)
- Archive: `ags-archives/ags207`; changelog entry header: `ags207/DOCS/CHANGES.TXT:35` - VERSION 2.07, April 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetCurrentMusic | Added text script functions GetCurrentMusic, SetMusicRepeat, | `ags207/DOCS/CHANGES.TXT:39` |
| SetMusicRepeat | Added text script functions GetCurrentMusic, SetMusicRepeat, | `ags207/DOCS/CHANGES.TXT:39` |
| SetMusicVolume | SetMusicVolume, MoveCharacterDirect, ChangeCharacterView, PauseGame, | `ags207/DOCS/CHANGES.TXT:40` |
| MoveCharacterDirect | SetMusicVolume, MoveCharacterDirect, ChangeCharacterView, PauseGame, | `ags207/DOCS/CHANGES.TXT:40` |
| ChangeCharacterView | SetMusicVolume, MoveCharacterDirect, ChangeCharacterView, PauseGame, | `ags207/DOCS/CHANGES.TXT:40` |
| PauseGame | SetMusicVolume, MoveCharacterDirect, ChangeCharacterView, PauseGame, | `ags207/DOCS/CHANGES.TXT:40` |
| UnPauseGame | UnPauseGame, LoseInventory, SetLabelText, FileWriteInt and FileReadInt. | `ags207/DOCS/CHANGES.TXT:41` |
| LoseInventory | UnPauseGame, LoseInventory, SetLabelText, FileWriteInt and FileReadInt. | `ags207/DOCS/CHANGES.TXT:41` |
| SetLabelText | UnPauseGame, LoseInventory, SetLabelText, FileWriteInt and FileReadInt. | `ags207/DOCS/CHANGES.TXT:41` |
| FileWriteInt | UnPauseGame, LoseInventory, SetLabelText, FileWriteInt and FileReadInt. | `ags207/DOCS/CHANGES.TXT:41` |
| FileReadInt | UnPauseGame, LoseInventory, SetLabelText, FileWriteInt and FileReadInt. | `ags207/DOCS/CHANGES.TXT:41` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| DisableInterface / EnableInterface | Fixed bug where DisableInterface/EnableInterface didn't work. | `ags207/DOCS/CHANGES.TXT:50` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Interface system completely rewritten and renamed to the GUI system | Completely re-written interface system - now called the GUI system instead. | `ags207/DOCS/CHANGES.TXT:36` |
| S3M music support | Added S3M music support. | `ags207/DOCS/CHANGES.TXT:53` |
| techinfo.txt (TECHINFO.TXT) added to the distribution for the first time | Added technical info, for the programmer types out there. (techinfo.txt) | `ags207/DOCS/CHANGES.TXT:54` |
| Windows engine withdrawn from this release | Removed the Windows version until I can sort out the bugs in it. | `ags207/DOCS/CHANGES.TXT:56` |
| 'room data segment size has changed' bug fixed | room data segment size has changed | `ags207/DOCS/CHANGES.TXT:46` |
| Character kept moving while in talking view fixed | Fixed bug where character kept on moving while in talking view for speech. | `ags207/DOCS/CHANGES.TXT:49` |

**Notes:** Major structural release: the GUI system replaces the interface system, and the Windows build is pulled again (2.07 archive carries no Windows engine; the DOS engine is the only one). TECHINFO.TXT appears in DOCS/ alongside ags.txt/agswin.txt for the first time. SR-1..SR-4 are covered under sub_releases.

#### 2.07 - sub-release 2.07 SR-1 (May 2000)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| ShakeScreen | Added text script functions ShakeScreen, SetMusicMasterVolume and | `ags207/DOCS/CHANGES.TXT:22` |
| SetMusicMasterVolume | Added text script functions ShakeScreen, SetMusicMasterVolume and | `ags207/DOCS/CHANGES.TXT:22` |
| SetSoundVolume | SetSoundVolume, RemoveWalkableArea, RestoreWalkableArea | `ags207/DOCS/CHANGES.TXT:23` |
| RemoveWalkableArea | SetSoundVolume, RemoveWalkableArea, RestoreWalkableArea | `ags207/DOCS/CHANGES.TXT:23` |
| RestoreWalkableArea | SetSoundVolume, RemoveWalkableArea, RestoreWalkableArea | `ags207/DOCS/CHANGES.TXT:23` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Dialog option: character does not say the clicked option | Added option to dialogs for the character to not say the option clicked. | `ags207/DOCS/CHANGES.TXT:24` |
| Dialog option: inventory cursor keeps the item graphic | Added option to not change inventory cursor to the item's graphic. | `ags207/DOCS/CHANGES.TXT:25` |

#### 2.07 - sub-release 2.07 SR-2 (May 2000)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| unhandled_event (script event) | text script event, allows processing of events | `ags207/DOCS/CHANGES.TXT:13` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| NewRoomEx allows co-ordinates above 320x200 on scrolling rooms | to allow co-ordinates above 320x200 on scrolling rooms | `ags207/DOCS/CHANGES.TXT:17` |
| New Game interface script setup fixed | Fixed problem with New Game, where the interface script wasn't set up | `ags207/DOCS/CHANGES.TXT:15` |

#### 2.07 - sub-release 2.07 SR-3 (May 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Object drawn behind walk-behinds fixed | Fixed object drawn behind walk-behinds when it shouldn't be. | `ags207/DOCS/CHANGES.TXT:10` |

#### 2.07 - sub-release 2.07 SR-4 (May 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| NewRoomEx invalid-exit fix (second attempt) | Fixed NewRoomEx (actually fixed this time) with invalid exits. | `ags207/DOCS/CHANGES.TXT:5` |
| Save/load with a different player character fixed | Fixed screw up with save/load when using different player character. | `ags207/DOCS/CHANGES.TXT:7` |

### 2.10

- Date: July 2000 (header: 'VERSION 2.1, July 2000')
- Archive: `ags-archives/ags210`; changelog entry header: `ags210/DOCS/CHANGES.TXT:3` - VERSION 2.1, July 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetCharacterSpeed | New text script functions SetCharacterSpeed, SetTalkingColor, | `ags210/DOCS/CHANGES.TXT:4` |
| SetTalkingColor | New text script functions SetCharacterSpeed, SetTalkingColor, | `ags210/DOCS/CHANGES.TXT:4` |
| AreCharactersColliding | AreCharactersColliding, DisableHotspot, EnableHotspot, StrFormat, | `ags210/DOCS/CHANGES.TXT:5` |
| DisableHotspot | AreCharactersColliding, DisableHotspot, EnableHotspot, StrFormat, | `ags210/DOCS/CHANGES.TXT:5` |
| EnableHotspot | AreCharactersColliding, DisableHotspot, EnableHotspot, StrFormat, | `ags210/DOCS/CHANGES.TXT:5` |
| StrFormat | AreCharactersColliding, DisableHotspot, EnableHotspot, StrFormat, | `ags210/DOCS/CHANGES.TXT:5` |
| FlipScreen | FlipScreen, SeekMODPattern, InputBox, GetLocationType, CallGlobalScript | `ags210/DOCS/CHANGES.TXT:6` |
| SeekMODPattern | FlipScreen, SeekMODPattern, InputBox, GetLocationType, CallGlobalScript | `ags210/DOCS/CHANGES.TXT:6` |
| InputBox | FlipScreen, SeekMODPattern, InputBox, GetLocationType, CallGlobalScript | `ags210/DOCS/CHANGES.TXT:6` |
| GetLocationType | FlipScreen, SeekMODPattern, InputBox, GetLocationType, CallGlobalScript | `ags210/DOCS/CHANGES.TXT:6` |
| CallGlobalScript | FlipScreen, SeekMODPattern, InputBox, GetLocationType, CallGlobalScript | `ags210/DOCS/CHANGES.TXT:6` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| Random | Random now returns number from 0 to MAX instead of (MAX-1). | `ags210/DOCS/CHANGES.TXT:31` |
| unhandled_event | The unhandled_event function is now called when the player uses an | `ags210/DOCS/CHANGES.TXT:18` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| 16-bit hi-colour support introduced | Added hi-color (16-bit colour) support | `ags210/DOCS/CHANGES.TXT:7` |
| Message token substitution in global and room messages | Added special tokens for use in global and room messages | `ags210/DOCS/CHANGES.TXT:13` |
| Cursor mode 5 ('DENIED') repurposed as 'pick up' | Cursor mode 5 | `ags210/DOCS/CHANGES.TXT:11` |
| Tiled sprite import from a source bitmap | Added ability to import tiled sprites from a source bitmap file. | `ags210/DOCS/CHANGES.TXT:21` |
| 'don't automatically lose inventory' option | don't automatically lose inventory | `ags210/DOCS/CHANGES.TXT:16` |
| 'Any click on object' room event | Any click on object | `ags210/DOCS/CHANGES.TXT:9` |
| LUCASART.GUI Lucasarts-style template shipped | A Lucasarts-style GUI is now included in the AGS distribution | `ags210/DOCS/CHANGES.TXT:25` |
| New games start with 1 dialog topic | New game has 1 dialog topic by default | `ags210/DOCS/CHANGES.TXT:27` |
| hi-colour walk-behinds and hi-colour GUI fixes shipped in final 2.1 | Fixed walk-behinds in hi-colour rooms. | `ags210/DOCS/CHANGES.TXT:34` |

**Notes:** Header reads 'VERSION 2.1'; the archive folder is ags210. This is the 16-bit colour release and the release that fixed CallGlobalScript's future removal target (CallGlobalScript added here, removed in 2.30). A 'BUG FIXES SINCE v2.1 PREVIEW RELEASE' section follows the main list (lines 34-39), citing the existence of a 2.1 preview build.

### 2.11

- Date: July 2000 (2.11; SR-1 and SR-2 same month)
- Archive: `ags-archives/ags211`; changelog entry header: `ags211/DOCS/CHANGES.TXT:3` - VERSION 2.11, July 2000

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| RoomEdit runs at the game's colour depth | RoomEdit now runs at your game's color depth | `ags211/DOCS/CHANGES.TXT:4` |
| GUI colours can use any palette index, not just the first 16 | You can now use any color (not just the first 16) for GUI colours | `ags211/DOCS/CHANGES.TXT:6` |
| Import GUI/character hi-colour bug fixed | Fixed import GUI and character bug with hi-colour graphics. | `ags211/DOCS/CHANGES.TXT:9` |
| Translations added (Bulgarian, Slovenian) | Added Bulgarian translation | `ags211/DOCS/CHANGES.TXT:11` |

**Notes:** Patch release after 2.1/2.10: no script function added or named as modified.

#### 2.11 - sub-release 2.11 SR-1 (July 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Digits allowed in game name | Allowed numerical digits in game name as well as letters. | `ags212/DOCS/CHANGES.TXT:28` |

#### 2.11 - sub-release 2.11 SR-2 (July 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Hi-colour character frame transparency fixed | Fixed non-transparency when using hi-colour frames for character. | `ags212/DOCS/CHANGES.TXT:25` |

### 2.12

- Date: August 2000
- Archive: `ags-archives/ags212`; changelog entry header: `ags212/DOCS/CHANGES.TXT:3` - VERSION 2.12, August 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetTime | Added text script functions GetTime, SetButtonPic, StringToInt, | `ags212/DOCS/CHANGES.TXT:4` |
| SetButtonPic | Added text script functions GetTime, SetButtonPic, StringToInt, | `ags212/DOCS/CHANGES.TXT:4` |
| StringToInt | Added text script functions GetTime, SetButtonPic, StringToInt, | `ags212/DOCS/CHANGES.TXT:4` |
| CreateTextOverlay | CreateTextOverlay, MoveOverlay, RemoveOverlay. | `ags212/DOCS/CHANGES.TXT:5` |
| MoveOverlay | CreateTextOverlay, MoveOverlay, RemoveOverlay. | `ags212/DOCS/CHANGES.TXT:5` |
| RemoveOverlay | CreateTextOverlay, MoveOverlay, RemoveOverlay. | `ags212/DOCS/CHANGES.TXT:5` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| 'narrator' character name in dialog script | as a character name to dialog script | `ags212/DOCS/CHANGES.TXT:6` |
| Currently playing music saved in save games | The currently playing music is now saved in the save games. | `ags212/DOCS/CHANGES.TXT:12` |
| Fade Out works in hi-colour; Fade In still does not | Fade Out now works in hi-colour (fade in doesn't yet though). | `ags212/DOCS/CHANGES.TXT:13` |
| Sprite set backup before saving | Roomedit now makes a backup of your sprite set before saving | `ags212/DOCS/CHANGES.TXT:8` |
| More screen resolutions attempted | Roomedit now tries more screen resolutions | `ags212/DOCS/CHANGES.TXT:10` |

**Notes:** Changelog names 6 added script functions. Bug fixes include muted hi-colour text windows and the 640x400-in-320x200 scrolling-room case.

### 2.13

- Date: November 2000 (documented inside ags214/DOCS/CHANGES.TXT; no ags213 archive exists)
- Archive: `ags-archives/ags214`; changelog entry header: `ags214/DOCS/CHANGES.TXT:96` - VERSION 2.13, November 2000

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| CreateGraphicOverlay | Added text script functions CreateGraphicOverlay, GetBackgroundFrame, | `ags214/DOCS/CHANGES.TXT:100` |
| GetBackgroundFrame | Added text script functions CreateGraphicOverlay, GetBackgroundFrame, | `ags214/DOCS/CHANGES.TXT:100` |
| MoveObjectDirect | MoveObjectDirect, SetTextOverlay, FileReadRawChar, FileReadRawInt, | `ags214/DOCS/CHANGES.TXT:101` |
| SetTextOverlay | MoveObjectDirect, SetTextOverlay, FileReadRawChar, FileReadRawInt, | `ags214/DOCS/CHANGES.TXT:101` |
| FileReadRawChar | MoveObjectDirect, SetTextOverlay, FileReadRawChar, FileReadRawInt, | `ags214/DOCS/CHANGES.TXT:101` |
| FileReadRawInt | MoveObjectDirect, SetTextOverlay, FileReadRawChar, FileReadRawInt, | `ags214/DOCS/CHANGES.TXT:101` |
| SetGUIPosition | SetGUIPosition. | `ags214/DOCS/CHANGES.TXT:102` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Windows engine declared complete | Windows engine is finally complete! | `ags214/DOCS/CHANGES.TXT:97` |
| Local message limit raised to 100 per room | Increased local message limit to 100 per room. | `ags214/DOCS/CHANGES.TXT:98` |
| Inventory item 0 removed from the data model | Removed inventory item 0 since it didn't work. | `ags214/DOCS/CHANGES.TXT:99` |
| Diagonal walking animation loops added | Added diagonal walking animation support for characters. | `ags214/DOCS/CHANGES.TXT:106` |
| Game data file selectable on the command line | Added ability to specify game data file on command line. | `ags214/DOCS/CHANGES.TXT:108` |
| Current MOD track position saved in save games | The current MOD track is now saved in the save games. | `ags214/DOCS/CHANGES.TXT:111` |
| RoomEdit converts imported sprites to the game colour depth | Roomedit now converts all imported sprites to the game's color depth | `ags214/DOCS/CHANGES.TXT:103` |
| Displays current inventory item on a GUI button | Added ability to display current inventory item on GUI button. | `ags214/DOCS/CHANGES.TXT:109` |
| Option not to scale up fonts in high resolutions | Added option to not scale up fonts in high resolutions. | `ags214/DOCS/CHANGES.TXT:110` |

**Notes:** No ags213 archive is present; the 2.13 entry is preserved in ags214/DOCS/CHANGES.TXT. This is the version that finally completed the Windows engine. SR-1..SR-3 documented below.

#### 2.13 - sub-release 2.13 SR-1 (November 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Windows engine title bar uses the game's name | uses your game's name instead of | `ags214/DOCS/CHANGES.TXT:89` |
| Windows engine sound-effect playback fixed | Fixed problem with Windows engine not playing sound effects. | `ags214/DOCS/CHANGES.TXT:92` |

#### 2.13 - sub-release 2.13 SR-2 (December 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Option to disable diagonal character frames | Added option not to use diagonal frames for characters. | `ags214/DOCS/CHANGES.TXT:82` |
| Local messages no longer usable in global interactions | Removed ability to use local messages in global interactions | `ags214/DOCS/CHANGES.TXT:85` |

#### 2.13 - sub-release 2.13 SR-3 (December 2000)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| MoveObjectDirect fixed | Fixed MoveObjectDirect not working. | `ags214/DOCS/CHANGES.TXT:72` |
| Windows engine arrow keys and F11/F12 fixed | Fixed arrow keys and F11/F12 in Windows engine. | `ags214/DOCS/CHANGES.TXT:78` |

### 2.14

- Date: January 2001 (2.14; SR-1 .. SR-5 January-February 2001)
- Archive: `ags-archives/ags214`; changelog entry header: `ags214/DOCS/CHANGES.TXT:50` - VERSION 2.14, January 2001

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetSaveSlotDescription | Added text script functions GetSaveSlotDescription, GetSliderValue, | `ags214/DOCS/CHANGES.TXT:52` |
| GetSliderValue | Added text script functions GetSaveSlotDescription, GetSliderValue, | `ags214/DOCS/CHANGES.TXT:52` |
| MoveCharacterStraight | MoveCharacterStraight, ReleaseViewport, ResetRoom, RestoreGameSlot, | `ags214/DOCS/CHANGES.TXT:53` |
| ReleaseViewport | MoveCharacterStraight, ReleaseViewport, ResetRoom, RestoreGameSlot, | `ags214/DOCS/CHANGES.TXT:53` |
| ResetRoom | MoveCharacterStraight, ReleaseViewport, ResetRoom, RestoreGameSlot, | `ags214/DOCS/CHANGES.TXT:53` |
| RestoreGameSlot | MoveCharacterStraight, ReleaseViewport, ResetRoom, RestoreGameSlot, | `ags214/DOCS/CHANGES.TXT:53` |
| SaveGameSlot | SaveGameSlot, SetSliderValue and SetViewport. | `ags214/DOCS/CHANGES.TXT:54` |
| SetSliderValue | SaveGameSlot, SetSliderValue and SetViewport. | `ags214/DOCS/CHANGES.TXT:54` |
| SetViewport | SaveGameSlot, SetSliderValue and SetViewport. | `ags214/DOCS/CHANGES.TXT:54` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Slider GUI control type | Added slider control type to GUIs | `ags214/DOCS/CHANGES.TXT:51` |
| Walkable area light levels | Added ability to set light levels for walkable areas | `ags214/DOCS/CHANGES.TXT:55` |
| Max overlays raised 3 -> 8 | Increased max overlays to 8 at a time instead of 3. | `ags214/DOCS/CHANGES.TXT:57` |
| Outline fonts now work on GUIs | Outline fonts on GUIs now work. | `ags214/DOCS/CHANGES.TXT:58` |

**Notes:** Nine script functions added in 2.14 base; SLIDER GUI control is a new control type (data-format-visible). SR-1..SR-5 covered below; SR-3 raises max views 100 -> 200 and SR-2 raises max dialog messages 900 -> 2000.

#### 2.14 - sub-release 2.14 SR-1 (January 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| IsSoundPlaying | Added text script function IsSoundPlaying. | `ags214/DOCS/CHANGES.TXT:39` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| MP3 now takes priority over MIDI | MP3 music now takes priority over MIDI music | `ags214/DOCS/CHANGES.TXT:44` |
| 'GUI unchanged when disabled' option | Added "GUI unchanged when disabled" option | `ags214/DOCS/CHANGES.TXT:40` |
| ROOMEDIT generates SETUP.BAT | RoomEdit now generates a custom SETUP.BAT, replacing the old | `ags214/DOCS/CHANGES.TXT:42` |
| MoveCharacterDirect off-screen co-ordinates fixed | Fixed problem with MoveCharacterDirect and off-screen co-ordinates. | `ags214/DOCS/CHANGES.TXT:48` |

#### 2.14 - sub-release 2.14 SR-2 (January 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetActiveInventory | Added SetActiveInventory text script function. | `ags214/DOCS/CHANGES.TXT:30` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| New room event 'Player leaves screen' | Player leaves screen | `ags214/DOCS/CHANGES.TXT:28` |
| New inventory item event 'Other click on inventory' | Other click on inventory | `ags214/DOCS/CHANGES.TXT:29` |
| Max dialog messages 900 -> 2000 | Increased max dialog messages from 900 to 2000. | `ags214/DOCS/CHANGES.TXT:33` |
| Sprite file backup in RoomEdit | Roomedit creates a backup of your sprite file | `ags214/DOCS/CHANGES.TXT:34` |

#### 2.14 - sub-release 2.14 SR-3 (February 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| FollowCharacter | Added FollowCharacter and SetCharacterIdle text script commands. | `ags214/DOCS/CHANGES.TXT:21` |
| SetCharacterIdle | Added FollowCharacter and SetCharacterIdle text script commands. | `ags214/DOCS/CHANGES.TXT:21` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Idle animation support | Added idle animation support. | `ags214/DOCS/CHANGES.TXT:22` |
| Max views 100 -> 200 | Increased max views from 100 to 200. | `ags214/DOCS/CHANGES.TXT:23` |

#### 2.14 - sub-release 2.14 SR-4 (February 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetObjectX | Added text script functions GetObjectX/Y, GetViewportX/Y. | `ags214/DOCS/CHANGES.TXT:15` |
| GetObjectY | Added text script functions GetObjectX/Y, GetViewportX/Y. | `ags214/DOCS/CHANGES.TXT:15` |
| GetViewportX | Added text script functions GetObjectX/Y, GetViewportX/Y. | `ags214/DOCS/CHANGES.TXT:15` |
| GetViewportY | Added text script functions GetObjectX/Y, GetViewportX/Y. | `ags214/DOCS/CHANGES.TXT:15` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Cursor animates only when over a hotspot | Added option for mouse cursor to animate only when over a hotspot. | `ags214/DOCS/CHANGES.TXT:14` |

#### 2.14 - sub-release 2.14 SR-5 (February 2001)

**Functions added:** none named in the changelog.

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetCharacterView | Stopped SetCharacterView/SetObjectView changing the loop number to 0. | `ags214/DOCS/CHANGES.TXT:4` |
| SetObjectView | Stopped SetCharacterView/SetObjectView changing the loop number to 0. | `ags214/DOCS/CHANGES.TXT:4` |
| ReleaseCharacterView | Made ReleaseCharacterView fix the loop number if it would turn into a cup. | `ags214/DOCS/CHANGES.TXT:5` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Exact palette slot import for scenes, no remapping | Added option to import exact palette slots for scenes (no remapping). | `ags214/DOCS/CHANGES.TXT:6` |
| Pixel-perfect click detection in hi-colour fixed | Fixed pixel-perfect click detection in hi-color. | `ags214/DOCS/CHANGES.TXT:11` |
| 'First time enters screen' ordering fixed | Fixed "First time enters screen" happening before the fade-in. | `ags214/DOCS/CHANGES.TXT:10` |

### 2.15

- Date: February 2001 (2.15; SR-1..SR-3 February-March 2001)
- Archive: `ags-archives/ags215`; changelog entry header: `ags215/DOCS/CHANGES.TXT:45` - VERSION 2.15, February 2001

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| FollowCharacterEx | Added FollowCharacterEx, SetObjectTransparency, SetSkipSpeech and | `ags215/DOCS/CHANGES.TXT:48` |
| SetObjectTransparency | Added FollowCharacterEx, SetObjectTransparency, SetSkipSpeech and | `ags215/DOCS/CHANGES.TXT:48` |
| SetSkipSpeech | Added FollowCharacterEx, SetObjectTransparency, SetSkipSpeech and | `ags215/DOCS/CHANGES.TXT:48` |
| SetVoiceMode | SetVoiceMode text script commands. | `ags215/DOCS/CHANGES.TXT:49` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Auto-speech support | Added auto-speech support | `ags215/DOCS/CHANGES.TXT:46` |
| Transparent objects (hi-colour only at first) | Added support for transparent objects (hi-color only at present). | `ags215/DOCS/CHANGES.TXT:47` |
| MOD/XM support in the Windows engine | Added MOD/XM support to Windows engine. | `ags215/DOCS/CHANGES.TXT:50` |
| Loop linking to create longer animations | Added a way to link loops together to create animations with more | `ags215/DOCS/CHANGES.TXT:52` |
| Letterbox mode: 640x480 scenes full-screen | Added feature so that in letter-box mode, 640x480 scenes are full-screen. | `ags215/DOCS/CHANGES.TXT:51` |
| Dithering removed from RoomEdit graphic import | Removed dithering feature from RoomEdit graphic importing. | `ags215/DOCS/CHANGES.TXT:54` |
| Speech text positioned above the character | Changed positioning of speech text so it's always above the character. | `ags215/DOCS/CHANGES.TXT:53` |

**Notes:** See sub_releases for SR-1 (MP3 in Windows engine, GetHotspotAt/GetObjectAt), SR-2 (SetCharacterClickable/StopDialog) and SR-3 (GetGameSpeed/MoveCharacterBlocking/SetWalkBehindBase, Display() auto-speech).

#### 2.15 - sub-release 2.15 SR-1 (February 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetHotspotAt | Added text script functions GetHotspotAt and GetObjectAt. | `ags215/DOCS/CHANGES.TXT:37` |
| GetObjectAt | Added text script functions GetHotspotAt and GetObjectAt. | `ags215/DOCS/CHANGES.TXT:37` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| MP3 support in the Windows engine | Added MP3 support to Windows engine, thanks to Javier Gonzalez. | `ags215/DOCS/CHANGES.TXT:35` |
| PlaySound(-1) stops the current sound effect | Added option to stop current sound effect: call PlaySound(-1); | `ags215/DOCS/CHANGES.TXT:36` |

#### 2.15 - sub-release 2.15 SR-2 (March 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetCharacterClickable | Added SetCharacterClickable, StopDialog text script functions. | `ags215/DOCS/CHANGES.TXT:16` |
| StopDialog | Added SetCharacterClickable, StopDialog text script functions. | `ags215/DOCS/CHANGES.TXT:16` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| game.sierra_inv_color script variable | Added game.sierra_inv_color text script variable. | `ags215/DOCS/CHANGES.TXT:17` |
| Any room >= 640x480 full-screened in letterbox mode | Now any room >= 640x480 will be full-screened in letter-box mode | `ags215/DOCS/CHANGES.TXT:18` |
| NewRoom called from dialog_request no longer crashes | Made NewRoom give an error message instead of crashing if called from | `ags215/DOCS/CHANGES.TXT:22` |

#### 2.15 - sub-release 2.15 SR-3 (March 2001)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetGameSpeed | Added GetGameSpeed, MoveCharacterBlocking, SetWalkBehindBase text script | `ags215/DOCS/CHANGES.TXT:4` |
| MoveCharacterBlocking | Added GetGameSpeed, MoveCharacterBlocking, SetWalkBehindBase text script | `ags215/DOCS/CHANGES.TXT:4` |
| SetWalkBehindBase | Added GetGameSpeed, MoveCharacterBlocking, SetWalkBehindBase text script | `ags215/DOCS/CHANGES.TXT:4` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Bullet-point graphic for dialog options | Added option to have bullet-point graphic for dialog options. | `ags215/DOCS/CHANGES.TXT:6` |
| Auto-speech also works with standard Display() | Auto-speech now works with standard Display() command | `ags215/DOCS/CHANGES.TXT:7` |
| Windows engine page fault on startup fixed | Fixed Windows engine page fault on startup | `ags215/DOCS/CHANGES.TXT:9` |

### 2.20

- Date: April 2001 (header: 'VERSION 2.2, April 2001')
- Archive: `ags-archives/ags220`; changelog entry header: `ags220/DOCS/CHANGES.TXT:3` - VERSION 2.2, April 2001

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| DisplaySpeechBackground | Added DisplaySpeechBackground, IsMusicPlaying, IsObjectAnimating, | `ags220/DOCS/CHANGES.TXT:10` |
| IsMusicPlaying | Added DisplaySpeechBackground, IsMusicPlaying, IsObjectAnimating, | `ags220/DOCS/CHANGES.TXT:10` |
| IsObjectAnimating | Added DisplaySpeechBackground, IsMusicPlaying, IsObjectAnimating, | `ags220/DOCS/CHANGES.TXT:10` |
| MergeObject | MergeObject, SetCharacterTransparency, SetInvItemPic, SetScreenTransition | `ags220/DOCS/CHANGES.TXT:11` |
| SetCharacterTransparency | MergeObject, SetCharacterTransparency, SetInvItemPic, SetScreenTransition | `ags220/DOCS/CHANGES.TXT:11` |
| SetInvItemPic | MergeObject, SetCharacterTransparency, SetInvItemPic, SetScreenTransition | `ags220/DOCS/CHANGES.TXT:11` |
| SetScreenTransition | MergeObject, SetCharacterTransparency, SetInvItemPic, SetScreenTransition | `ags220/DOCS/CHANGES.TXT:11` |
| UpdatePalette | and UpdatePalette text script functions; removed SetPalette and GetPalette. | `ags220/DOCS/CHANGES.TXT:12` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetObjectAt | Corrected GetObjectAt (and consequently the built-in hit-testing) behaviour | `ags220/DOCS/CHANGES.TXT:13` |

**Functions removed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetPalette | removed SetPalette and GetPalette. | `ags220/DOCS/CHANGES.TXT:12` |
| GetPalette | removed SetPalette and GetPalette. | `ags220/DOCS/CHANGES.TXT:12` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Game and room format bump: all room files must be re-saved in RoomEdit | There have been major under-the-hood changes to AGS this version | `ags220/DOCS/CHANGES.TXT:4` |
| Text script compiler and interpreter completely rewritten (SeeR replaced; named AGSScript/SCOM3 in the decomp notes, not in the changelog) | Completely re-written text script compiler and interpreter. | `ags220/DOCS/CHANGES.TXT:7` |
| Option to split resource files | Added option to split up resource files. | `ags220/DOCS/CHANGES.TXT:9` |
| 'Dissolve' screen transition | Added "Dissolve" screen transition. | `ags220/DOCS/CHANGES.TXT:16` |
| Sprite limit 1900 -> 5000 | Increased sprite limit from 1900 to 5000. | `ags220/DOCS/CHANGES.TXT:17` |
| Unhandled_event type code 4 (clicked on nothing) | Added unhandled_event type code 4 | `ags220/DOCS/CHANGES.TXT:20` |
| SCI palette importing | Added SCI palette importing. | `ags220/DOCS/CHANGES.TXT:25` |
| GUI button limit raised to 80 | Fixed crash when adding 50 buttons to the GUI, and upped limit to 80. | `ags220/DOCS/CHANGES.TXT:27` |
| Overlays restored from save games | Overlays are now correctly restored when loading a save game position. | `ags220/DOCS/CHANGES.TXT:18` |
| Windows engine improvements / temp-file cleanup | Improvements to Windows engine, including it now cleans up its temp files. | `ags220/DOCS/CHANGES.TXT:34` |

**Notes:** The changelog says only that the text script compiler and interpreter were 'Completely re-written' and that room files need upgrading; it does not name SeeR, AGSScript or SCOM3. The SeeR -> AGSScript (SCOM3, custom implementation) identification comes from ags2_decomp/README.md:12 ('Next milestone would be 2.20 since it's the version that switched from SeeR to AGSScript (SCOM3, custom implementation).' SetPalette/GetPalette (added in 2.05) were removed here.

### 2.21

- Date: August 2001
- Archive: `ags-archives/ags221`; changelog entry header: `ags221/DOCS/CHANGES.TXT:3` - VERSION 2.21, August 2001

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetObjectGraphic | Added GetObjectGraphic, IsTimerExpired, IsVoxAvailable, SetAreaLightLevel, | `ags221/DOCS/CHANGES.TXT:6` |
| IsTimerExpired | Added GetObjectGraphic, IsTimerExpired, IsVoxAvailable, SetAreaLightLevel, | `ags221/DOCS/CHANGES.TXT:6` |
| IsVoxAvailable | Added GetObjectGraphic, IsTimerExpired, IsVoxAvailable, SetAreaLightLevel, | `ags221/DOCS/CHANGES.TXT:6` |
| SetAreaLightLevel | Added GetObjectGraphic, IsTimerExpired, IsVoxAvailable, SetAreaLightLevel, | `ags221/DOCS/CHANGES.TXT:6` |
| SetInvDimensions | SetInvDimensions, SetRestartPoint, SetTimer and WaitKey text script | `ags221/DOCS/CHANGES.TXT:7` |
| SetRestartPoint | SetInvDimensions, SetRestartPoint, SetTimer and WaitKey text script | `ags221/DOCS/CHANGES.TXT:7` |
| SetTimer | SetInvDimensions, SetRestartPoint, SetTimer and WaitKey text script | `ags221/DOCS/CHANGES.TXT:7` |
| WaitKey | SetInvDimensions, SetRestartPoint, SetTimer and WaitKey text script | `ags221/DOCS/CHANGES.TXT:7` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetSoundVolume | Changed SetSoundVolume to not affect MP3/XM files. | `ags221/DOCS/CHANGES.TXT:22` |
| SetPlayerCharacter | Made SetPlayerCharacter not change room if the new character is in the | `ags221/DOCS/CHANGES.TXT:15` |
| SetSkipSpeech | Added "no timeout; only on mouse-click" option to SetSkipSpeech. | `ags221/DOCS/CHANGES.TXT:17` |
| NewRoom | Re-instated NewRoom in dialog_request. | `ags221/DOCS/CHANGES.TXT:19` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Windowed option for the Windows engine | Added windowed option for Windows engine | `ags221/DOCS/CHANGES.TXT:5` |
| WARNINGS.LOG replaces fatal exits for non-fatal errors | Less severe errors | `ags221/DOCS/CHANGES.TXT:12` |
| 15-bit colour code rewritten to avoid slowdowns | Rewrote a lot of code to avoid slowdowns in 15-bit colour mode. | `ags221/DOCS/CHANGES.TXT:14` |
| Save slots >=100 hidden from the save list | Made save game slots >=100 not appear in save list. | `ags221/DOCS/CHANGES.TXT:23` |
| Music volume ducked during speech | The music volume is now decreased while speech is played. | `ags221/DOCS/CHANGES.TXT:20` |
| FLIC player: press any key or click to skip | Added "press any key or click mouse to skip" option to FLIC player. | `ags221/DOCS/CHANGES.TXT:18` |

**Notes:** IsVoxAvailable is added here and later renamed IsSpeechVoxAvailable in 2.50. The changelog also lists many bug fixes; only function-behaviour changes named explicitly are recorded above.

### 2.22

- Date: December 2001
- Archive: `ags-archives/ags222`; changelog entry header: `ags222/DOCS/CHANGES.TXT:3` - VERSION 2.22, December 2001

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetMIDIPosition | Added GetMIDIPosition, IsButtonDown, SeekMIDIPosition, SetObjectBaseline, | `ags222/DOCS/CHANGES.TXT:4` |
| IsButtonDown | Added GetMIDIPosition, IsButtonDown, SeekMIDIPosition, SetObjectBaseline, | `ags222/DOCS/CHANGES.TXT:4` |
| SeekMIDIPosition | Added GetMIDIPosition, IsButtonDown, SeekMIDIPosition, SetObjectBaseline, | `ags222/DOCS/CHANGES.TXT:4` |
| SetObjectBaseline | Added GetMIDIPosition, IsButtonDown, SeekMIDIPosition, SetObjectBaseline, | `ags222/DOCS/CHANGES.TXT:4` |
| SetNormalFont | SetNormalFont, SetSpeechVolume, SetSpeechFont and SetSpeechStyle text | `ags222/DOCS/CHANGES.TXT:5` |
| SetSpeechVolume | SetNormalFont, SetSpeechVolume, SetSpeechFont and SetSpeechStyle text | `ags222/DOCS/CHANGES.TXT:5` |
| SetSpeechFont | SetNormalFont, SetSpeechVolume, SetSpeechFont and SetSpeechStyle text | `ags222/DOCS/CHANGES.TXT:5` |
| SetSpeechStyle | SetNormalFont, SetSpeechVolume, SetSpeechFont and SetSpeechStyle text | `ags222/DOCS/CHANGES.TXT:5` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| SetAreaLightLevel | Fixed SetAreaLightLevel adjustments not being saved in save games. | `ags222/DOCS/CHANGES.TXT:43` |
| SetScreenTransition | Fixed SetScreenTransition's effect only lasting for one transition. | `ags222/DOCS/CHANGES.TXT:39` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Text Box GUI control | Added Text Box GUI control. | `ags222/DOCS/CHANGES.TXT:8` |
| Dialog-script functions add-inv and set-speech-view | Added add-inv, set-speech-view dialog script functions. | `ags222/DOCS/CHANGES.TXT:7` |
| Text dumper for translation | Added text dumper to roomedit, to allow easy game translation | `ags222/DOCS/CHANGES.TXT:9` |
| datadir section in acsetup.cfg | Added datadir section to acsetup.cfg | `ags222/DOCS/CHANGES.TXT:23` |
| GlobalInts raised to 300 | Upped GlobalInts to 300. | `ags222/DOCS/CHANGES.TXT:25` |
| VOX file limit raised to 2000 | Upped vox file limit to 2000 files. | `ags222/DOCS/CHANGES.TXT:26` |
| 20 SetTimers available to scripts | Upped to 20 SetTimers for the script. | `ags222/DOCS/CHANGES.TXT:27` |
| Music search order MP3, WAV, MID, MOD, XM | Changed music search order to MP3, WAV, MID, MOD, XM. | `ags222/DOCS/CHANGES.TXT:31` |
| Split resource files (.001 ...) placed in parent folder | Split resource files (.001, .002, etc) are placed in parent folder. | `ags222/DOCS/CHANGES.TXT:32` |
| Script variables: system.windowed, game.following_room_timer, game.speech_text_gui, game.swap_portrait, game.text_shadow_color | Added game.following_room_timer, game.speech_text_gui, game.swap_portrait | `ags222/DOCS/CHANGES.TXT:18` |
| QFG4-style dialog options display | Added option for QFG4-like dialog options display | `ags222/DOCS/CHANGES.TXT:11` |
| 'table overflow' with >200 global script functions fixed | Fixed "table overflow" when having over 200 functions in global script. | `ags222/DOCS/CHANGES.TXT:52` |

**Notes:** Header 'VERSION 2.22, December 2001'. Adds the Text Box GUI control and the text dumper; script-level limit changes (GlobalInts 300, 20 timers, vox 2000).

### 2.30

- Date: January 2002 (header: 'VERSION 2.3, January 2002')
- Archive: `ags-archives/ags230`; changelog entry header: `ags230/DOCS/CHANGES.TXT:3` - VERSION 2.3, January 2002

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| ChangeCursorGraphic | Added ChangeCursorGraphic, GetCharacterAt, GetGUIAt, GetGUIObjectAt, | `ags230/DOCS/CHANGES.TXT:13` |
| GetCharacterAt | Added ChangeCursorGraphic, GetCharacterAt, GetGUIAt, GetGUIObjectAt, | `ags230/DOCS/CHANGES.TXT:13` |
| GetGUIAt | Added ChangeCursorGraphic, GetCharacterAt, GetGUIAt, GetGUIObjectAt, | `ags230/DOCS/CHANGES.TXT:13` |
| GetGUIObjectAt | Added ChangeCursorGraphic, GetCharacterAt, GetGUIAt, GetGUIObjectAt, | `ags230/DOCS/CHANGES.TXT:13` |
| IsGUIOn | IsGUIOn, IsKeyPressed, ListBoxAdd, ListBoxClear, ListBoxDirList, | `ags230/DOCS/CHANGES.TXT:14` |
| IsKeyPressed | IsGUIOn, IsKeyPressed, ListBoxAdd, ListBoxClear, ListBoxDirList, | `ags230/DOCS/CHANGES.TXT:14` |
| ListBoxAdd | IsGUIOn, IsKeyPressed, ListBoxAdd, ListBoxClear, ListBoxDirList, | `ags230/DOCS/CHANGES.TXT:14` |
| ListBoxClear | IsGUIOn, IsKeyPressed, ListBoxAdd, ListBoxClear, ListBoxDirList, | `ags230/DOCS/CHANGES.TXT:14` |
| ListBoxDirList | IsGUIOn, IsKeyPressed, ListBoxAdd, ListBoxClear, ListBoxDirList, | `ags230/DOCS/CHANGES.TXT:14` |
| ListBoxGetItemText | ListBoxGetItemText, ListBoxGetNumItems, ListBoxGetSelected, | `ags230/DOCS/CHANGES.TXT:15` |
| ListBoxGetNumItems | ListBoxGetItemText, ListBoxGetNumItems, ListBoxGetSelected, | `ags230/DOCS/CHANGES.TXT:15` |
| ListBoxGetSelected | ListBoxGetItemText, ListBoxGetNumItems, ListBoxGetSelected, | `ags230/DOCS/CHANGES.TXT:15` |
| ListBoxSaveGameList | ListBoxSaveGameList, ListBoxSetSelected, MoveToWalkableArea, ParseText, | `ags230/DOCS/CHANGES.TXT:16` |
| ListBoxSetSelected | ListBoxSaveGameList, ListBoxSetSelected, MoveToWalkableArea, ParseText, | `ags230/DOCS/CHANGES.TXT:16` |
| MoveToWalkableArea | ListBoxSaveGameList, ListBoxSetSelected, MoveToWalkableArea, ParseText, | `ags230/DOCS/CHANGES.TXT:16` |
| ParseText | ListBoxSaveGameList, ListBoxSetSelected, MoveToWalkableArea, ParseText, | `ags230/DOCS/CHANGES.TXT:16` |
| RawClearScreen | RawClearScreen, RawDrawImage, RawDrawLine, RawDrawTriangle, RawPrint, | `ags230/DOCS/CHANGES.TXT:17` |
| RawDrawImage | RawClearScreen, RawDrawImage, RawDrawLine, RawDrawTriangle, RawPrint, | `ags230/DOCS/CHANGES.TXT:17` |
| RawDrawLine | RawClearScreen, RawDrawImage, RawDrawLine, RawDrawTriangle, RawPrint, | `ags230/DOCS/CHANGES.TXT:17` |
| RawDrawTriangle | RawClearScreen, RawDrawImage, RawDrawLine, RawDrawTriangle, RawPrint, | `ags230/DOCS/CHANGES.TXT:17` |
| RawPrint | RawClearScreen, RawDrawImage, RawDrawLine, RawDrawTriangle, RawPrint, | `ags230/DOCS/CHANGES.TXT:17` |
| RawRestoreScreen | RawRestoreScreen, RawSaveScreen, RawSetColor, RunCharacterInteraction, | `ags230/DOCS/CHANGES.TXT:18` |
| RawSaveScreen | RawRestoreScreen, RawSaveScreen, RawSetColor, RunCharacterInteraction, | `ags230/DOCS/CHANGES.TXT:18` |
| RawSetColor | RawRestoreScreen, RawSaveScreen, RawSetColor, RunCharacterInteraction, | `ags230/DOCS/CHANGES.TXT:18` |
| RunCharacterInteraction | RawRestoreScreen, RawSaveScreen, RawSetColor, RunCharacterInteraction, | `ags230/DOCS/CHANGES.TXT:18` |
| RunHotspotInteraction | RunHotspotInteraction, RunObjectInteraction, Said, SaidUnknownWord, | `ags230/DOCS/CHANGES.TXT:19` |
| RunObjectInteraction | RunHotspotInteraction, RunObjectInteraction, Said, SaidUnknownWord, | `ags230/DOCS/CHANGES.TXT:19` |
| Said | RunHotspotInteraction, RunObjectInteraction, Said, SaidUnknownWord, | `ags230/DOCS/CHANGES.TXT:19` |
| SaidUnknownWord | RunHotspotInteraction, RunObjectInteraction, Said, SaidUnknownWord, | `ags230/DOCS/CHANGES.TXT:19` |
| SetCharacterBaseline | SetCharacterBaseline, SetCharacterIgnoreLight, | `ags230/DOCS/CHANGES.TXT:20` |
| SetCharacterIgnoreLight | SetCharacterBaseline, SetCharacterIgnoreLight, | `ags230/DOCS/CHANGES.TXT:20` |
| SetCharacterIgnoreWalkbehinds | SetCharacterIgnoreWalkbehinds, SetObjectClickable, | `ags230/DOCS/CHANGES.TXT:21` |
| SetObjectClickable | SetCharacterIgnoreWalkbehinds, SetObjectClickable, | `ags230/DOCS/CHANGES.TXT:21` |
| SetObjectIgnoreWalkbehinds | SetObjectIgnoreWalkbehinds, StopMusic and TintScreen text script | `ags230/DOCS/CHANGES.TXT:22` |
| StopMusic | SetObjectIgnoreWalkbehinds, StopMusic and TintScreen text script | `ags230/DOCS/CHANGES.TXT:22` |
| TintScreen | SetObjectIgnoreWalkbehinds, StopMusic and TintScreen text script | `ags230/DOCS/CHANGES.TXT:22` |
| on_event (script event) | Added on_event text script event function | `ags230/DOCS/CHANGES.TXT:27` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| FaceLocation / FaceCharacter | FaceLocation/FaceCharacter now use diagonal loops where available. | `ags230/DOCS/CHANGES.TXT:38` |

**Functions removed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| CallGlobalScript | Removed CallGlobalScript, CaptureScreen, CapturedPrint and EndCapture as | `ags230/DOCS/CHANGES.TXT:24` |
| CaptureScreen | Removed CallGlobalScript, CaptureScreen, CapturedPrint and EndCapture as | `ags230/DOCS/CHANGES.TXT:24` |
| CapturedPrint | Removed CallGlobalScript, CaptureScreen, CapturedPrint and EndCapture as | `ags230/DOCS/CHANGES.TXT:24` |
| EndCapture | Removed CallGlobalScript, CaptureScreen, CapturedPrint and EndCapture as | `ags230/DOCS/CHANGES.TXT:24` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Game and room format bump: engine can no longer run old games; re-save in RoomEdit | This version of AGS has undergone major changes, and so the engine can | `ags230/DOCS/CHANGES.TXT:4` |
| New pathfinder | New pathfinder, which should generate better routes. | `ags230/DOCS/CHANGES.TXT:7` |
| Global script functions callable directly from local scripts and script header | Added ability to call global script functions directly from local scripts, | `ags230/DOCS/CHANGES.TXT:8` |
| AGI-style basic text parser added | Added basic text parser, works similarly to the AGI one. | `ags230/DOCS/CHANGES.TXT:10` |
| List Box GUI control | Added List Box GUI control. | `ags230/DOCS/CHANGES.TXT:12` |
| Script header file included into all scripts | Added script header file, which is included into all scripts | `ags230/DOCS/CHANGES.TXT:56` |
| Hotspot limit raised to 19 | Upped limit to 19 hotspots | `ags230/DOCS/CHANGES.TXT:51` |
| MUSIC.VOX for background music | All background music MP3 files can now be put into a special MUSIC.VOX file, | `ags230/DOCS/CHANGES.TXT:31` |
| Game data file renamed AC2GAME.DAT -> <NAME>.AGS | you can rename AC2GAME.DAT to YOURNAME.AGS | `ags230/DOCS/CHANGES.TXT:40` |
| Allegro upgraded to 4.0 in both engines (from 3.1 DOS and 3.9.37 Win); MP3 player switched to ALMP3 v1.5 | upgraded both engines to Allegro 4.0 (from 3.1 DOS & 3.9.37 | `ags230/DOCS/CHANGES.TXT:80` |
| QFG4-style speech (black screen with talking view) | Added QFG4-style speech (black screen with talking view on left hand side). | `ags230/DOCS/CHANGES.TXT:36` |
| (INVNS) and (INVSHR) text tokens | (INVNS) | `ags230/DOCS/CHANGES.TXT:42` |
| New-room dialog-script command | Added new-room dialog script command. | `ags230/DOCS/CHANGES.TXT:58` |
| Idle loops no longer chosen at random | Idle loops are no longer chosen at random | `ags230/DOCS/CHANGES.TXT:54` |
| game.total_score script variable | Added game.total_score text script variable. | `ags230/DOCS/CHANGES.TXT:45` |

**Notes:** Header 'VERSION 2.3, January 2002'. Largest single-release delta so far: new pathfinder, text parser, list boxes, script header, on_event, ~40 new Raw*/ListBox*/Run*Interaction/Said functions, 4 removals (CallGlobalScript/CaptureScreen/CapturedPrint/EndCapture), and the toolchain note 'Internal info: upgraded both engines to Allegro 4.0 ... ALMP3 v1.5' (ags230/DOCS/CHANGES.TXT:81).

### 2.31

- Date: March 2002
- Archive: `ags-archives/ags231`; changelog entry header: `ags231/DOCS/CHANGES.TXT:3` - VERSION 2.31, March 2002

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| ChangeCursorHotspot | Added ChangeCursorHotspot, DisplayAtY, FileWriteRawLine, | `ags231/DOCS/CHANGES.TXT:4` |
| DisplayAtY | Added ChangeCursorHotspot, DisplayAtY, FileWriteRawLine, | `ags231/DOCS/CHANGES.TXT:4` |
| FileWriteRawLine | Added ChangeCursorHotspot, DisplayAtY, FileWriteRawLine, | `ags231/DOCS/CHANGES.TXT:4` |
| IsInterfaceEnabled | IsInterfaceEnabled, IsObjectMoving and UpdateInventory text script | `ags231/DOCS/CHANGES.TXT:5` |
| IsObjectMoving | IsInterfaceEnabled, IsObjectMoving and UpdateInventory text script | `ags231/DOCS/CHANGES.TXT:5` |
| UpdateInventory | IsInterfaceEnabled, IsObjectMoving and UpdateInventory text script | `ags231/DOCS/CHANGES.TXT:5` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| character[].animating | character[].animating is no longer 1 while idle animation is playing. | `ags231/DOCS/CHANGES.TXT:13` |
| FileOpen | Restricted FileOpen to only allow access to files in game directory. | `ags231/DOCS/CHANGES.TXT:44` |
| StopDialog | Fixed StopDialog not working at all. | `ags231/DOCS/CHANGES.TXT:16` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| '[' is a line-break character in GUI labels | as line break character to GUI labels. | `ags231/DOCS/CHANGES.TXT:7` |
| game.skip_display script variable | Added game.skip_display script variable. | `ags231/DOCS/CHANGES.TXT:8` |
| GUI drawn above all screen overlays | GUIs are now drawn on top of all screen overlays. | `ags231/DOCS/CHANGES.TXT:12` |
| Engine detects int used as a buffer by accident | The engine now attempts to spot you using an int as a buffer by accident. | `ags231/DOCS/CHANGES.TXT:11` |
| Dialog options window moves right for full-screen pictures | Moved dialog options window across to right when using full-screen pics. | `ags231/DOCS/CHANGES.TXT:43` |
| Dialog options GUI no longer too wide for short options | Fixed dialog options GUI being too wide when short options. | `ags231/DOCS/CHANGES.TXT:19` |

**Notes:** Small release: 6 new functions, a few behaviour changes (FileOpen restricted to the game directory, GUIs above overlays, animating flag semantics).

### 2.40

- Date: July 2002 (2.4; 2.4a and 2.4b July 2002)
- Archive: `ags-archives/ags240`; changelog entry header: `ags240/docs/CHANGES.TXT:25` - VERSION 2.4, July 2002

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| CallRoomScript | Added CallRoomScript, EndCutscene, GetMP3PosMillis, GetTranslation, | `ags240/docs/CHANGES.TXT:39` |
| EndCutscene | Added CallRoomScript, EndCutscene, GetMP3PosMillis, GetTranslation, | `ags240/docs/CHANGES.TXT:39` |
| GetMP3PosMillis | Added CallRoomScript, EndCutscene, GetMP3PosMillis, GetTranslation, | `ags240/docs/CHANGES.TXT:39` |
| GetTranslation | Added CallRoomScript, EndCutscene, GetMP3PosMillis, GetTranslation, | `ags240/docs/CHANGES.TXT:39` |
| IsTranslationAvailable | IsTranslationAvailable, MoveCharacterPath, PlayAmbientSound, | `ags240/docs/CHANGES.TXT:40` |
| MoveCharacterPath | IsTranslationAvailable, MoveCharacterPath, PlayAmbientSound, | `ags240/docs/CHANGES.TXT:40` |
| PlayAmbientSound | IsTranslationAvailable, MoveCharacterPath, PlayAmbientSound, | `ags240/docs/CHANGES.TXT:40` |
| PlayVideo | PlayVideo, SeekMP3PosMillis, SetCharacterProperty, SetLabelFont, | `ags240/docs/CHANGES.TXT:41` |
| SeekMP3PosMillis | PlayVideo, SeekMP3PosMillis, SetCharacterProperty, SetLabelFont, | `ags240/docs/CHANGES.TXT:41` |
| SetCharacterProperty | PlayVideo, SeekMP3PosMillis, SetCharacterProperty, SetLabelFont, | `ags240/docs/CHANGES.TXT:41` |
| SetLabelFont | PlayVideo, SeekMP3PosMillis, SetCharacterProperty, SetLabelFont, | `ags240/docs/CHANGES.TXT:41` |
| SetMouseBounds | SetMouseBounds, SetNextCursorMode, StartCutscene, StopAmbientSound, | `ags240/docs/CHANGES.TXT:42` |
| SetNextCursorMode | SetMouseBounds, SetNextCursorMode, StartCutscene, StopAmbientSound, | `ags240/docs/CHANGES.TXT:42` |
| StartCutscene | SetMouseBounds, SetNextCursorMode, StartCutscene, StopAmbientSound, | `ags240/docs/CHANGES.TXT:42` |
| StopAmbientSound | SetMouseBounds, SetNextCursorMode, StartCutscene, StopAmbientSound, | `ags240/docs/CHANGES.TXT:42` |
| StrGetCharAt | StrGetCharAt, StrToLowerCase, StrToUpperCase, and WaitMouseKey text | `ags240/docs/CHANGES.TXT:43` |
| StrToLowerCase | StrGetCharAt, StrToLowerCase, StrToUpperCase, and WaitMouseKey text | `ags240/docs/CHANGES.TXT:43` |
| StrToUpperCase | StrGetCharAt, StrToLowerCase, StrToUpperCase, and WaitMouseKey text | `ags240/docs/CHANGES.TXT:43` |
| WaitMouseKey | StrGetCharAt, StrToLowerCase, StrToUpperCase, and WaitMouseKey text | `ags240/docs/CHANGES.TXT:43` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| InterfaceOff / InterfaceOn renamed to GUIOff / GUIOn (old names kept working for now) | Changed names of functions InterfaceOff and InterfaceOn to GUIOff and | `ags240/docs/CHANGES.TXT:46` |
| DisplaySpeech | Added %d/%s support to DisplaySpeech. | `ags240/docs/CHANGES.TXT:59` |
| AnimateObject | Fixed AnimateObject flashing up frame 0 of loop 0. | `ags240/docs/CHANGES.TXT:66` |
| AreCharObjColliding | Fixed AreCharObjColliding returning 1 when object was off. | `ags240/docs/CHANGES.TXT:89` |
| SetObjectIgnoreWalkbehinds | Fixed SetObjectIgnoreWalkbehinds going behind all objects. | `ags240/docs/CHANGES.TXT:88` |
| GetSaveSlotDescription / ListBoxSaveGameList | Fixed GetSaveSlotDescription and ListBoxSaveGameList returning | `ags240/docs/CHANGES.TXT:90` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Graphical scripts removed; rooms using them keep working until re-edited | Graphical scripts have been removed from this version. | `ags240/docs/CHANGES.TXT:26` |
| Windows-based IDE (editor rewrite) | NEW! Windows-based IDE. | `ags240/docs/CHANGES.TXT:30` |
| TTF font support | Added TTF font support. | `ags240/docs/CHANGES.TXT:31` |
| Game translation support | Added support for game translations. | `ags240/docs/CHANGES.TXT:32` |
| MP3 speech files and sound effects | Added support for MP3 speech files and sound effects. | `ags240/docs/CHANGES.TXT:33` |
| AVI and MPG video playback (Windows engine only) | Added support for AVI and MPG video (Windows engine only). | `ags240/docs/CHANGES.TXT:34` |
| Sprite caching system | Added sprite caching system to decrease engine memory use. | `ags240/docs/CHANGES.TXT:35` |
| Sprite slots 6000 and 300 views | Increase limit to 6000 sprite slots, 300 views. | `ags240/docs/CHANGES.TXT:45` |
| Old-style translations removed; built-in messages moved to global slots 984-995 | Removed old-style translations, and moved remaining built-in messages | `ags240/docs/CHANGES.TXT:37` |
| Game data file renamed AC2GAME.DAT -> AC2GAME.AGS | Changed name of AC2GAME.DAT to AC2GAME.AGS to work with explorer better. | `ags240/docs/CHANGES.TXT:61` |
| (INVSHR) token; pick-up-character event; User Mode 8 & 9 events | (INVSHR) | `ags240/docs/CHANGES.TXT:54` |
| Alt+X replaces Ctrl+Alt+End as engine break key | Added Alt+X as the new engine break key | `ags240/docs/CHANGES.TXT:58` |
| Said parser optional words | Added [optional] words to Said parser. | `ags240/docs/CHANGES.TXT:53` |
| Walkable area 15 crash/zoom/light fixes | Fixed walkable area 15's zoom and light levels not working. | `ags240/docs/CHANGES.TXT:73` |

**Notes:** Header 'VERSION 2.4, July 2002'. 19 script functions added; InterfaceOff/InterfaceOn renamed to GUIOff/GUIOn (old names kept). Graphical scripts removed; new Windows IDE and TTF/translation/MP3 speech/AVI-MPG support. 2.4a and 2.4b are documented under sub_releases.

#### 2.40 - sub-release 2.4a (July 2002)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Fade-in implemented for hi-colour games | Implemented fade in with hi-color games. | `ags240/docs/CHANGES.TXT:16` |
| Screen edges ignored during Player Enters Screen | Screen edges are now ignored during Player Enters Screen | `ags240/docs/CHANGES.TXT:17` |
| Fonts drawn smaller in editor when Don't Scale Up is selected | Fonts now drawn smaller in editor if Don't Scale Up is selected. | `ags240/docs/CHANGES.TXT:21` |

#### 2.40 - sub-release 2.4b (July 2002)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| IsMusicVoxAvailable | Added IsMusicVoxAvailable text script function. | `ags240/docs/CHANGES.TXT:4` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Editor backs up old game and sprite files before saving | Editor makes backup copy of old game file and sprite file before saving | `ags240/docs/CHANGES.TXT:7` |
| Crash with messages longer than 350 characters fixed | Fixed crash with messages longer than 350 characters. | `ags240/docs/CHANGES.TXT:9` |

### 2.50

- Date: September 2002 (2.5; 2.5a, 2.5b same month)
- Archive: `ags-archives/ags250`; changelog entry header: `ags250/docs/CHANGES.TXT:3` - VERSION 2.5, September 2002

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| DisplayMessageAtY | Added DisplayMessageAtY, FileIsEOF, GetMessageText, GetTranslationName, | `ags250/docs/CHANGES.TXT:16` |
| FileIsEOF | Added DisplayMessageAtY, FileIsEOF, GetMessageText, GetTranslationName, | `ags250/docs/CHANGES.TXT:16` |
| GetMessageText | Added DisplayMessageAtY, FileIsEOF, GetMessageText, GetTranslationName, | `ags250/docs/CHANGES.TXT:16` |
| GetTranslationName | Added DisplayMessageAtY, FileIsEOF, GetMessageText, GetTranslationName, | `ags250/docs/CHANGES.TXT:16` |
| GetWalkableAreaAt | GetWalkableAreaAt, ListBoxSetTopItem, PlayMP3File, | `ags250/docs/CHANGES.TXT:17` |
| ListBoxSetTopItem | GetWalkableAreaAt, ListBoxSetTopItem, PlayMP3File, | `ags250/docs/CHANGES.TXT:17` |
| PlayMP3File | GetWalkableAreaAt, ListBoxSetTopItem, PlayMP3File, | `ags250/docs/CHANGES.TXT:17` |
| RawPrintMessageWrapped | RawPrintMessageWrapped, RunInventoryInteraction and SetFrameSound text | `ags250/docs/CHANGES.TXT:18` |
| RunInventoryInteraction | RawPrintMessageWrapped, RunInventoryInteraction and SetFrameSound text | `ags250/docs/CHANGES.TXT:18` |
| SetFrameSound | RawPrintMessageWrapped, RunInventoryInteraction and SetFrameSound text | `ags250/docs/CHANGES.TXT:18` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| IsVoxAvailable (renamed to IsSpeechVoxAvailable) | Renamed IsVoxAvailable to IsSpeechVoxAvailable to avoid confusion. | `ags250/docs/CHANGES.TXT:45` |
| SetNormalFont | SetNormalFont now affects built-in dialogs | `ags250/docs/CHANGES.TXT:49` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Graphical scripts and Animations completely removed: engine cannot run old rooms | Graphical scripts and Animations have been removed completely from | `ags250/docs/CHANGES.TXT:4` |
| Game decompilation declared impossible | It is now IMPOSSIBLE for your game to be de-compiled | `ags250/docs/CHANGES.TXT:6` |
| Interaction editor rewritten (absorbs graphical scripts) | Totally re-written interaction editor | `ags250/docs/CHANGES.TXT:10` |
| New built-in script editor (syntax highlighting, auto-complete) | New built-in script editor, with syntax highlighting, auto-complete | `ags250/docs/CHANGES.TXT:13` |
| OGG Vorbis support for music, speech and sound effects | Added OGG Vorbis support for music, speech and sound effects. | `ags250/docs/CHANGES.TXT:15` |
| Max characters 50 -> 150 | Increased maximum characters in a game from 50 to 150. | `ags250/docs/CHANGES.TXT:27` |
| Max frames per loop 20, loops per view 16 | Increased maximum frames per loop to 20 and loops per view to 16. | `ags250/docs/CHANGES.TXT:28` |
| Max options per dialog topic 15 -> 30 | Increased maximum options per dialog topic from 15 to 30. | `ags250/docs/CHANGES.TXT:29` |
| Max inventory items 99 -> 300 | Increased maximum inventory items from 99 to 300. | `ags250/docs/CHANGES.TXT:30` |
| GUI button/label limit 80 -> 150 | Increased GUI button/label limit from 80 to 150. | `ags250/docs/CHANGES.TXT:31` |
| Walk-behinds for 640x400 rooms are 640x400 res | Walk-behinds for 640x400 rooms are now 640x400 res | `ags250/docs/CHANGES.TXT:20` |
| Animating backgrounds each get their own palette (256-colour) | In 256-color games, animating backgrounds now each get a different | `ags250/docs/CHANGES.TXT:34` |
| MP3 decoder changed from Xing to mpg123 for licensing reasons | Changed MP3 decoder from Xing to mpg123 for licensing reasons. | `ags250/docs/CHANGES.TXT:81` |
| Mouse wheel and middle button support | Added mouse wheel and middle button support. | `ags250/docs/CHANGES.TXT:36` |
| set-globalint dialog script command | set-globalint | `ags250/docs/CHANGES.TXT:40` |
| 'player' alias in dialog script | alias to dialog script | `ags250/docs/CHANGES.TXT:26` |
| Raw function changes are saved in save games | Save games now save the changes made by Raw functions. | `ags250/docs/CHANGES.TXT:43` |
| 'Handle inventory clicks in script' option | Handle inventory clicks in script | `ags250/docs/CHANGES.TXT:38` |
| View-frame sound effect option | Added option to set a sound effect for a view frame | `ags250/docs/CHANGES.TXT:24` |
| 85 Hz no longer forced in Setup | Made running at 85 Hz an option in Setup rather than forcing it | `ags250/docs/CHANGES.TXT:41` |

**Notes:** Header 'VERSION 2.5, September 2002'. Two breaking notes at the top of the entry: graphical scripts/Animations removed, and decompilation declared impossible. IsVoxAvailable (added 2.21) is renamed IsSpeechVoxAvailable. Limits raised across the board; OGG added; MP3 decoder switched Xing -> mpg123. 2.5a and 2.5b are documented in ags251/docs/CHANGES.TXT (lines 65-80) and are listed under sub_releases.

#### 2.50 - sub-release 2.5a (September 2002)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Hi-res walk-behind bug in newly created rooms fixed | Fixed problem with hi-res walkbehinds in newly created rooms. | `ags251/docs/CHANGES.TXT:77` |
| Character import/export crash fixed | Fixed crash bug when importing characters. | `ags251/docs/CHANGES.TXT:78` |

#### 2.50 - sub-release 2.5b (September 2002)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| StrSetCharAt | Added StrSetCharAt text script function. | `ags251/docs/CHANGES.TXT:66` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Number keys 1-9 select dialog options | Added ability to use number keys 1-9 as shortcut to select dialog options. | `ags251/docs/CHANGES.TXT:67` |
| Text and image on GUI buttons | Added ability to have text and image on GUI buttons. | `ags251/docs/CHANGES.TXT:68` |
| Large global scripts no longer hit symbol table overflow | Fixed "symbol table overflow" with very large global scripts. | `ags251/docs/CHANGES.TXT:74` |

### 2.51

- Date: October 2002 (2.51; 2.51a same month)
- Archive: `ags-archives/ags251`; changelog entry header: `ags251/docs/CHANGES.TXT:8` - VERSION 2.51, October 2002

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| DisplaySpeechAt | Added DisplaySpeechAt, IsInteractionAvailable, SetLabelColor and | `ags251/docs/CHANGES.TXT:12` |
| IsInteractionAvailable | Added DisplaySpeechAt, IsInteractionAvailable, SetLabelColor and | `ags251/docs/CHANGES.TXT:12` |
| SetLabelColor | Added DisplaySpeechAt, IsInteractionAvailable, SetLabelColor and | `ags251/docs/CHANGES.TXT:12` |
| SetTextWindowGUI | SetTextWindowGUI text script functions; game.room_width and | `ags251/docs/CHANGES.TXT:13` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Plugin support (IAGSEngine) | Added support for plugins to allow people to extend AGS. | `ags251/docs/CHANGES.TXT:9` |
| Sprite mirroring in views | Added sprite mirroring support to views. | `ags251/docs/CHANGES.TXT:10` |
| Smooth scaling for walkable areas | Added smooth scaling for walkable areas. | `ags251/docs/CHANGES.TXT:11` |
| game.room_width and game.room_height variables | game.room_width and | `ags251/docs/CHANGES.TXT:13` |
| give-score dialog script command | Added give-score dialog script command. | `ags251/docs/CHANGES.TXT:15` |
| Replay recording and playback (unsupported) | Added replay recording and playback (currently unsupported). | `ags251/docs/CHANGES.TXT:16` |
| 'Number dialog options' and 'Dialog options go upwards' settings | Added 'Number dialog options' and 'Dialog options go upwards on GUI' game | `ags251/docs/CHANGES.TXT:17` |
| Max sprite folders 60 -> 80 | Increased max sprite folders from 60 to 80. | `ags251/docs/CHANGES.TXT:27` |
| Allegro version upgraded | Upgraded allegro version, to hopefully fix black screen issues. | `ags251/docs/CHANGES.TXT:63` |
| PlayVideo skip type 3 (key or mouse) | Added skip type 3 (key or mouse) to PlayVideo. | `ags251/docs/CHANGES.TXT:20` |
| Setup option to force letterbox mode | Added option to Setup to force letterbox mode | `ags251/docs/CHANGES.TXT:24` |
| Negative coordinates allowed in SetGUIPosition | Allow negative co-ordinates in SetGUIPosition | `ags251/docs/CHANGES.TXT:30` |
| 'Hide Border' option for text and list boxes | Hide Border | `ags251/docs/CHANGES.TXT:21` |

**Notes:** Header 'VERSION 2.51, October 2002'. Plugin support debuts here. ListBoxSetSelected now scrolls to the selection. 2.51a is a 3-line fix release listed under sub_releases.

#### 2.51 - sub-release 2.51a (October 2002)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Error loading wave files fixed | Fixed error loading wave files. | `ags251/docs/CHANGES.TXT:4` |
| Walk-behind area 15 baseline fixed | Fixed walk-behind area 15 not being able to set a baseline. | `ags251/docs/CHANGES.TXT:5` |

### 2.52

- Date: November 2002
- Archive: `ags-archives/ags252`; changelog entry header: `ags252/docs/CHANGES.TXT:3` - VERSION 2.52, November 2002

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| AnimateCharacterEx | Added AnimateCharacterEx, AnimateObjectEx, DeleteSaveSlot, GetInvAt, | `ags252/docs/CHANGES.TXT:4` |
| AnimateObjectEx | Added AnimateCharacterEx, AnimateObjectEx, DeleteSaveSlot, GetInvAt, | `ags252/docs/CHANGES.TXT:4` |
| DeleteSaveSlot | Added AnimateCharacterEx, AnimateObjectEx, DeleteSaveSlot, GetInvAt, | `ags252/docs/CHANGES.TXT:4` |
| GetInvAt | Added AnimateCharacterEx, AnimateObjectEx, DeleteSaveSlot, GetInvAt, | `ags252/docs/CHANGES.TXT:4` |
| GetRawTime | GetRawTime, IsObjectOn, RawDrawCircle text script functions. | `ags252/docs/CHANGES.TXT:5` |
| IsObjectOn | GetRawTime, IsObjectOn, RawDrawCircle text script functions. | `ags252/docs/CHANGES.TXT:5` |
| RawDrawCircle | GetRawTime, IsObjectOn, RawDrawCircle text script functions. | `ags252/docs/CHANGES.TXT:5` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| MoveCharacter functions | Fixed MoveCharacter functions resetting character frame to 0 if they were | `ags252/docs/CHANGES.TXT:27` |
| SetObjectIgnoreWalkbehinds / SetCharacterIgnoreWalkbehinds / GetLocationName / ProcessClick | Fixed GetLocationName/ProcessClick not obeying the SetObjectIgnoreWalkbehinds | `ags252/docs/CHANGES.TXT:31` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| RESTORE_GAME event added to on_event | Added RESTORE_GAME event to on_event | `ags252/docs/CHANGES.TXT:6` |
| game.score_sound variable | Added game.score_sound to allow dynamic changing of the score sound. | `ags252/docs/CHANGES.TXT:8` |
| Walk-behind speed optimisation | Implemented speed optimisation which should boost performance in all rooms that | `ags252/docs/CHANGES.TXT:9` |
| Animations can run backwards | Added ability to run animations backwards | `ags252/docs/CHANGES.TXT:11` |
| 'datafile' config option; PlayVideo uses the data directory | Added 'datafile' option to config file to allow playing game off CD | `ags252/docs/CHANGES.TXT:13` |
| IAGSEngine::GetRoomMask plugin API function | Added IAGSEngine::GetRoomMask plugin API function. | `ags252/docs/CHANGES.TXT:19` |
| Max GUIs 20 -> 30 | Increased max GUIs from 20 to 30. | `ags252/docs/CHANGES.TXT:20` |
| VOX files deleted on rebuild when sources are removed | VOX files are now removed on the rebuild | `ags252/docs/CHANGES.TXT:23` |
| 'Not enough memory to load masks' startup crash fixed | Fixed the infamous | `ags252/docs/CHANGES.TXT:17` |

**Notes:** Header 'VERSION 2.52, November 2002'. 7 script functions added, RESTORE_GAME on_event code added, max GUIs 20 -> 30.

### 2.53

- Date: January 2003 (documented inside ags254/docs/CHANGES.TXT; no ags253 archive exists)
- Archive: `ags-archives/ags254`; changelog entry header: `ags254/docs/CHANGES.TXT:61` - VERSION 2.53, January 2003

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetDialogOption | Added GetDialogOption, GetGraphicalVariable, IsChannelPlaying, | `ags254/docs/CHANGES.TXT:62` |
| GetGraphicalVariable | Added GetDialogOption, GetGraphicalVariable, IsChannelPlaying, | `ags254/docs/CHANGES.TXT:62` |
| IsChannelPlaying | Added GetDialogOption, GetGraphicalVariable, IsChannelPlaying, | `ags254/docs/CHANGES.TXT:62` |
| IsOverlayValid | IsOverlayValid, PlaySoundEx, RunAGSGame, SetChannelVolume, | `ags254/docs/CHANGES.TXT:63` |
| PlaySoundEx | IsOverlayValid, PlaySoundEx, RunAGSGame, SetChannelVolume, | `ags254/docs/CHANGES.TXT:63` |
| RunAGSGame | IsOverlayValid, PlaySoundEx, RunAGSGame, SetChannelVolume, | `ags254/docs/CHANGES.TXT:63` |
| SetChannelVolume | IsOverlayValid, PlaySoundEx, RunAGSGame, SetChannelVolume, | `ags254/docs/CHANGES.TXT:63` |
| SetCharacterSpeechView | SetCharacterSpeechView, SetDigitalMasterVolume, SetGameOption, | `ags254/docs/CHANGES.TXT:64` |
| SetDigitalMasterVolume | SetCharacterSpeechView, SetDigitalMasterVolume, SetGameOption, | `ags254/docs/CHANGES.TXT:64` |
| SetGameOption | SetCharacterSpeechView, SetDigitalMasterVolume, SetGameOption, | `ags254/docs/CHANGES.TXT:64` |
| SetMultitaskingMode | SetMultitaskingMode and StopChannel text script functions. | `ags254/docs/CHANGES.TXT:65` |
| StopChannel | SetMultitaskingMode and StopChannel text script functions. | `ags254/docs/CHANGES.TXT:65` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| DisplaySpeechBackground | DisplaySpeechBackground now returns the overlay number it uses. | `ags254/docs/CHANGES.TXT:86` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| 800x600 resolution support | Added 800x600 resolution support. | `ags254/docs/CHANGES.TXT:68` |
| Multiple sound channels; crossfading for music | Added multiple sound channel support. | `ags254/docs/CHANGES.TXT:78` |
| IAGSEngine plugin API additions (GetViewFrame, GetWalkbehindBaseline, GetAreaScaling, GetScriptFunctionAddress, GetTransparentColor, GetRawPixelColor, IsGamePaused) | Added IAGSEngine::GetViewFrame, GetWalkbehindBaseline, GetAreaScaling, | `ags254/docs/CHANGES.TXT:69` |
| Script compiler type mismatch detection | Script compiler now detects mismatch of string/int in function calls, | `ags254/docs/CHANGES.TXT:83` |
| Compiled game file format changed slightly | Changed internal compiled game file format slightly. | `ags254/docs/CHANGES.TXT:122` |
| Save game size decreased | Decreased save game size. | `ags254/docs/CHANGES.TXT:88` |
| TTF font renderer upgraded | Upgraded TTF font renderer, leading to much faster TTF rendering. | `ags254/docs/CHANGES.TXT:87` |
| Max script function parameters 10 -> 15 | Increased max parameters for script functions from 10 to 15. | `ags254/docs/CHANGES.TXT:97` |
| Max GlobalInts 300 -> 500 | Increased max GlobalInts from 300 to 500. | `ags254/docs/CHANGES.TXT:98` |
| Max frame rate raised 100 -> 1000 FPS | Changed maximum frame rate from 100 to 1000 FPS to help speed tests. | `ags254/docs/CHANGES.TXT:90` |
| Game folder name length 8 -> 15 characters | Allow 15 characters in game folder name instead of 8. | `ags254/docs/CHANGES.TXT:102` |
| Editor upgraded to a newer wxWindows | Upgraded editor wxWindows version | `ags254/docs/CHANGES.TXT:123` |
| Repeatedly_execute no longer runs before Player Enters Screen | Repeatedly_execute is now not called before Player Enters Screen in a room. | `ags254/docs/CHANGES.TXT:95` |
| Exact palette import option for 256-colour sprites | Added exact palette import option for sprites in 256-colour games. | `ags254/docs/CHANGES.TXT:80` |
| Interaction commands: Stop running more commands, Face Location, Pause command processor | Added "Stop running more commands", "Character - Face Location" and | `ags254/docs/CHANGES.TXT:75` |

**Notes:** No ags253 archive exists; the 2.53 entry survives in ags254/docs/CHANGES.TXT. Notable: 'Changed internal compiled game file format slightly' (ags254/docs/CHANGES.TXT:119), multiple sound channels, 800x600, and the RunAGSGame/PlaySoundEx/StopChannel family.

### 2.54

- Date: March 2003
- Archive: `ags-archives/ags254`; changelog entry header: `ags254/docs/CHANGES.TXT:3` - VERSION 2.54, March 2003

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| CentreGUI | Added CentreGUI, GetGlobalString, GetHotspotPointX, GetHotspotPointY, | `ags254/docs/CHANGES.TXT:8` |
| GetGlobalString | Added CentreGUI, GetGlobalString, GetHotspotPointX, GetHotspotPointY, | `ags254/docs/CHANGES.TXT:8` |
| GetHotspotPointX | Added CentreGUI, GetGlobalString, GetHotspotPointX, GetHotspotPointY, | `ags254/docs/CHANGES.TXT:8` |
| GetHotspotPointY | Added CentreGUI, GetGlobalString, GetHotspotPointX, GetHotspotPointY, | `ags254/docs/CHANGES.TXT:8` |
| HideMouseCursor | HideMouseCursor, SetButtonText, SetGlobalString, SetGUITransparency, | `ags254/docs/CHANGES.TXT:9` |
| SetButtonText | HideMouseCursor, SetButtonText, SetGlobalString, SetGUITransparency, | `ags254/docs/CHANGES.TXT:9` |
| SetGlobalString | HideMouseCursor, SetButtonText, SetGlobalString, SetGUITransparency, | `ags254/docs/CHANGES.TXT:9` |
| SetGUITransparency | HideMouseCursor, SetButtonText, SetGlobalString, SetGUITransparency, | `ags254/docs/CHANGES.TXT:9` |
| SetMousePosition | SetMousePosition and ShowMouseCursor text script functions. | `ags254/docs/CHANGES.TXT:10` |
| ShowMouseCursor | SetMousePosition and ShowMouseCursor text script functions. | `ags254/docs/CHANGES.TXT:10` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| Unhandled_event | Unhandled_event is now run if you use an inventory item on an | `ags254/docs/CHANGES.TXT:29` |
| SetFrameSound | Fixed SetFrameSound changes not being saved in save games. | `ags254/docs/CHANGES.TXT:39` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Lip-sync text reading for speech lines | Added lip-sync text reading for speech lines. | `ags254/docs/CHANGES.TXT:4` |
| Anti-aliased TTF fonts option | Added option to anti-alias TTF fonts. | `ags254/docs/CHANGES.TXT:5` |
| New Linux version of the AGS Engine (separate download, by Shawn Walker) | New Linux version of the AGS Engine, thanks to Shawn Walker. | `ags254/docs/CHANGES.TXT:6` |
| Characters stop walking through each other; 'Can be walked through' option | Added checks to stop characters walking through each other | `ags254/docs/CHANGES.TXT:13` |
| game.dialog_options_x / game.dialog_options_y | Added game.dialog_options_x and game.dialog_options_y | `ags254/docs/CHANGES.TXT:18` |
| game.narrator_speech | Added game.narrator_speech | `ags254/docs/CHANGES.TXT:20` |
| game.ambient_sounds_persist | Added game.ambient_sounds_persist | `ags254/docs/CHANGES.TXT:22` |
| Unofficial debug console (backtick key) | Added unofficial debug display console | `ags254/docs/CHANGES.TXT:24` |
| Max sprite folders 100 | Increased max sprite folders to 100. | `ags254/docs/CHANGES.TXT:28` |
| 240-height GUIs in 320x240 and 640x480 mode | Allow 240-height GUIs in 320x240 and 640x480 mode. | `ags254/docs/CHANGES.TXT:31` |
| Hi-colour fade in/out speed improved (by Matthew Leverton) | Improved hi-colour fade out/in speed, thanks to Matthew Leverton. | `ags254/docs/CHANGES.TXT:27` |
| StopMusic fades out old track when crossfading | StopMusic now fades out the old track if crossfading is enabled. | `ags254/docs/CHANGES.TXT:32` |
| 'GUIs turn off' option for disabled interface | option for when the player interface is disabled. | `ags254/docs/CHANGES.TXT:17` |
| Character anti-alias option (by Michael Bukin) | Added option to Setup to anti-alias scaled characters, thanks to | `ags254/docs/CHANGES.TXT:15` |

**Notes:** Header 'VERSION 2.54, March 2003'. 10 script functions added. The first Linux engine is announced in this entry as a separate download. Also adds the unofficial debug console and the 'Can be walked through' character option.

### 2.55

- Date: May 2003
- Archive: `ags-archives/ags255`; changelog entry header: `ags255/docs/CHANGES.TXT:3` - VERSION 2.55, May 2003

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| DisableRegion | Added DisableRegion, DisplayThought, EnableRegion, GetGameOption, | `ags255/docs/CHANGES.TXT:17` |
| DisplayThought | Added DisableRegion, DisplayThought, EnableRegion, GetGameOption, | `ags255/docs/CHANGES.TXT:17` |
| EnableRegion | Added DisableRegion, DisplayThought, EnableRegion, GetGameOption, | `ags255/docs/CHANGES.TXT:17` |
| GetGameOption | Added DisableRegion, DisplayThought, EnableRegion, GetGameOption, | `ags255/docs/CHANGES.TXT:17` |
| GetGameParameter | GetGameParameter, GetRegionAt, IsInventoryInteractionAvailable, | `ags255/docs/CHANGES.TXT:18` |
| GetRegionAt | GetGameParameter, GetRegionAt, IsInventoryInteractionAvailable, | `ags255/docs/CHANGES.TXT:18` |
| IsInventoryInteractionAvailable | GetGameParameter, GetRegionAt, IsInventoryInteractionAvailable, | `ags255/docs/CHANGES.TXT:18` |
| RunRegionInteraction | RunRegionInteraction, SetCharacterViewEx and ShakeScreenBackground | `ags255/docs/CHANGES.TXT:19` |
| SetCharacterViewEx | RunRegionInteraction, SetCharacterViewEx and ShakeScreenBackground | `ags255/docs/CHANGES.TXT:19` |
| ShakeScreenBackground | RunRegionInteraction, SetCharacterViewEx and ShakeScreenBackground | `ags255/docs/CHANGES.TXT:19` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Regions: new room area mask type taking light levels from walkable areas, with walk-on/walk-off interactions | as a new room area mask type | `ags255/docs/CHANGES.TXT:10` |
| GUIs can be named and referenced by name in scripts | GUIs can now be named, and those names used in the text script | `ags255/docs/CHANGES.TXT:4` |
| Plugin API additions (GetSpriteWidth, GetSpriteHeight, GetTextExtent, PrintDebugConsole, PlaySoundChannel, IsChannelPlaying) | Added plugin API functions GetSpriteWidth, GetSpriteHeight, | `ags255/docs/CHANGES.TXT:21` |
| Max objects per room 10 -> 15 | Increased max objects per room from 10 to 15. | `ags255/docs/CHANGES.TXT:23` |
| game.text_align variable | Added game.text_align variable | `ags255/docs/CHANGES.TXT:28` |
| CallTips in the script editor | Added basic CallTips to script editor. | `ags255/docs/CHANGES.TXT:34` |
| New Game Templates | Added support for New Game Templates | `ags255/docs/CHANGES.TXT:13` |
| No MOD/XM music => no MOD player loaded, all 6 sound channels free | If you have no mod/xm music, the player is now not loaded | `ags255/docs/CHANGES.TXT:40` |
| FileOpen may open files in sub-directories when FILE_READ | Allow FileOpen to open files in sub-directories if FILE_READ. | `ags255/docs/CHANGES.TXT:48` |
| Tiled sprite import order changes to left-to-right in rows | Tiled sprite import now goes from left to right in rows | `ags255/docs/CHANGES.TXT:46` |
| Drag-and-drop sprite reordering in the sprite manager | Added drag and drop support to sprite manager for moving sprites. | `ags255/docs/CHANGES.TXT:27` |

**Notes:** Header 'VERSION 2.55, May 2003'. Adds the region mask type (a room-area format addition), GUI script names, DisplayThought, and the GetGameParameter family (later obsoleted in 2.72).

### 2.56

- Date: August 2003 (2.56; 2.56a and 2.56b same month)
- Archive: `ags-archives/ags256`; changelog entry header: `ags256/docs/CHANGES.TXT:24` - VERSION 2.56, August 2003

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetCharacterProperty | Added GetCharacterProperty, GetCharacterPropertyText, | `ags256/docs/CHANGES.TXT:25` |
| GetCharacterPropertyText | Added GetCharacterProperty, GetCharacterPropertyText, | `ags256/docs/CHANGES.TXT:25` |
| GetHotspotProperty | GetHotspotProperty, GetHotspotPropertyText, GetInvProperty, | `ags256/docs/CHANGES.TXT:26` |
| GetHotspotPropertyText | GetHotspotProperty, GetHotspotPropertyText, GetInvProperty, | `ags256/docs/CHANGES.TXT:26` |
| GetInvProperty | GetHotspotProperty, GetHotspotPropertyText, GetInvProperty, | `ags256/docs/CHANGES.TXT:26` |
| GetInvPropertyText | GetInvPropertyText, GetObjectProperty, GetObjectPropertyText, | `ags256/docs/CHANGES.TXT:27` |
| GetObjectProperty | GetInvPropertyText, GetObjectProperty, GetObjectPropertyText, | `ags256/docs/CHANGES.TXT:27` |
| GetObjectPropertyText | GetInvPropertyText, GetObjectProperty, GetObjectPropertyText, | `ags256/docs/CHANGES.TXT:27` |
| GetRoomProperty | GetRoomProperty, GetRoomPropertyText, ListBoxRemove, | `ags256/docs/CHANGES.TXT:28` |
| GetRoomPropertyText | GetRoomProperty, GetRoomPropertyText, ListBoxRemove, | `ags256/docs/CHANGES.TXT:28` |
| ListBoxRemove | GetRoomProperty, GetRoomPropertyText, ListBoxRemove, | `ags256/docs/CHANGES.TXT:28` |
| SetCharacterBlinkView | SetCharacterBlinkView, SetGUIObjectPosition, SetGUISize, | `ags256/docs/CHANGES.TXT:29` |
| SetGUIObjectPosition | SetCharacterBlinkView, SetGUIObjectPosition, SetGUISize, | `ags256/docs/CHANGES.TXT:29` |
| SetGUISize | SetCharacterBlinkView, SetGUIObjectPosition, SetGUISize, | `ags256/docs/CHANGES.TXT:29` |
| SetRegionTint | SetRegionTint and StrContains script functions. | `ags256/docs/CHANGES.TXT:30` |
| StrContains | SetRegionTint and StrContains script functions. | `ags256/docs/CHANGES.TXT:30` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Custom Properties for hotspots, characters, rooms, objects and inventory | Added Custom Properties to allow you to easily specify options | `ags256/docs/CHANGES.TXT:31` |
| Multiple inventory items may be displayed multiple times | Added option to display multiple inventory items multiple times. | `ags256/docs/CHANGES.TXT:35` |
| Text parser can be combined with dialog options | Added option to have the text parser with dialog options | `ags256/docs/CHANGES.TXT:36` |
| RGB tint option for regions (alternative to light level) | Added RGB tint option for regions as an alternative to light level. | `ags256/docs/CHANGES.TXT:38` |
| Max sprite folders 500 | Increased max sprite folders to 500. | `ags256/docs/CHANGES.TXT:74` |
| Max sprites 15000 | Increased max sprites to 15000. | `ags256/docs/CHANGES.TXT:75` |
| Max dialog topics 500 | Increased max dialog topics to 500. | `ags256/docs/CHANGES.TXT:76` |
| Max cursors 20 | Increased max cursors to 20 | `ags256/docs/CHANGES.TXT:77` |
| goto-previous and lose-inv dialog commands | Added 'goto-previous' dialog script command | `ags256/docs/CHANGES.TXT:55` |
| 'Box out' and 'Crossfade' screen transitions | screen transitions. | `ags256/docs/CHANGES.TXT:57` |
| Hung-script detection and abort | Added feature to detect hung scripts and abort the game | `ags256/docs/CHANGES.TXT:64` |
| MIDI controller event support | Added MIDI controller event support | `ags256/docs/CHANGES.TXT:67` |
| Preliminary right-to-left text support | Added preliminary support for right-to-left text writing. | `ags256/docs/CHANGES.TXT:48` |
| Per-translation font and text direction options | Added options to translation files, to allow changing font and | `ags256/docs/CHANGES.TXT:46` |
| Script editor no longer modal | Script editor is no longer a modal window | `ags256/docs/CHANGES.TXT:79` |
| 'Persistent' GUI option | Persistent | `ags256/docs/CHANGES.TXT:60` |
| Blinking view for speech animation | Blinking | `ags256/docs/CHANGES.TXT:52` |

**Notes:** Header 'VERSION 2.56, August 2003'. 16 script functions added, dominated by the Custom Properties accessors. Limits: sprites 15000, dialog topics 500, cursors 20. 2.56a and 2.56b are separate entries at the top of the same file (lines 10-23 and 3-9).

#### 2.56 - sub-release 2.56a (August 2003)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| RawDrawRectangle | Added RawDrawRectangle text script function. | `ags256/docs/CHANGES.TXT:12` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| game.anim_background_speed | Added game.anim_background_speed | `ags256/docs/CHANGES.TXT:13` |
| Max fonts raised to 15 | Increased max fonts to 15. | `ags256/docs/CHANGES.TXT:17` |
| Region tints reworked | Changed the way region tints work | `ags256/docs/CHANGES.TXT:11` |
| Custom properties documented | Documented custom properties. | `ags256/docs/CHANGES.TXT:22` |

#### 2.56 - sub-release 2.56b (August 2003)

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| GetScalingAt | Added GetScalingAt text script function. | `ags256/docs/CHANGES.TXT:4` |

**Functions modified:** none named in the changelog.

### 2.60

- Date: December 2003 (header: 'VERSION 2.6, December 2003:')
- Archive: `ags-archives/ags261`; changelog entry header: `ags261/docs/CHANGES.TXT:194` - VERSION 2.6, December 2003:

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| AnimateButton | Added AnimateButton, ClaimEvent, DeleteSprite, DisplayTopBar, | `ags261/docs/CHANGES.TXT:195` |
| ClaimEvent | Added AnimateButton, ClaimEvent, DeleteSprite, DisplayTopBar, | `ags261/docs/CHANGES.TXT:195` |
| DeleteSprite | Added AnimateButton, ClaimEvent, DeleteSprite, DisplayTopBar, | `ags261/docs/CHANGES.TXT:195` |
| DisplayTopBar | Added AnimateButton, ClaimEvent, DeleteSprite, DisplayTopBar, | `ags261/docs/CHANGES.TXT:195` |
| GetInvGraphic | GetInvGraphic, GetTextHeight, GetTextWidth, LoadImageFile, | `ags261/docs/CHANGES.TXT:196` |
| GetTextHeight | GetInvGraphic, GetTextHeight, GetTextWidth, LoadImageFile, | `ags261/docs/CHANGES.TXT:196` |
| GetTextWidth | GetInvGraphic, GetTextHeight, GetTextWidth, LoadImageFile, | `ags261/docs/CHANGES.TXT:196` |
| LoadImageFile | GetInvGraphic, GetTextHeight, GetTextWidth, LoadImageFile, | `ags261/docs/CHANGES.TXT:196` |
| LoadSaveSlotScreenshot | LoadSaveSlotScreenshot, PlayMusicQueued, RawDrawFrameTransparent, | `ags261/docs/CHANGES.TXT:197` |
| PlayMusicQueued | LoadSaveSlotScreenshot, PlayMusicQueued, RawDrawFrameTransparent, | `ags261/docs/CHANGES.TXT:197` |
| RawDrawFrameTransparent | LoadSaveSlotScreenshot, PlayMusicQueued, RawDrawFrameTransparent, | `ags261/docs/CHANGES.TXT:197` |
| RawSetColorRGB | RawSetColorRGB, SetAmbientTint, SetAreaScaling, | `ags261/docs/CHANGES.TXT:198` |
| SetAmbientTint | RawSetColorRGB, SetAmbientTint, SetAreaScaling, | `ags261/docs/CHANGES.TXT:198` |
| SetAreaScaling | RawSetColorRGB, SetAmbientTint, SetAreaScaling, | `ags261/docs/CHANGES.TXT:198` |
| SetCharacterSpeedEx | SetCharacterSpeedEx, SetCharacterViewOffset, SetGUIClickable, | `ags261/docs/CHANGES.TXT:199` |
| SetCharacterViewOffset | SetCharacterSpeedEx, SetCharacterViewOffset, SetGUIClickable, | `ags261/docs/CHANGES.TXT:199` |
| SetGUIClickable | SetCharacterSpeedEx, SetCharacterViewOffset, SetGUIClickable, | `ags261/docs/CHANGES.TXT:199` |
| SetGUIObjectSize | SetGUIObjectSize, SetGUIZOrder, SetTextBoxFont, StopObjectMoving | `ags261/docs/CHANGES.TXT:200` |
| SetGUIZOrder | SetGUIObjectSize, SetGUIZOrder, SetTextBoxFont, StopObjectMoving | `ags261/docs/CHANGES.TXT:200` |
| SetTextBoxFont | SetGUIObjectSize, SetGUIZOrder, SetTextBoxFont, StopObjectMoving | `ags261/docs/CHANGES.TXT:200` |
| StopObjectMoving | SetGUIObjectSize, SetGUIZOrder, SetTextBoxFont, StopObjectMoving | `ags261/docs/CHANGES.TXT:200` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| 24/32-bit colour support | Added 24/32-bit colour support. | `ags261/docs/CHANGES.TXT:206` |
| Alpha channel support for 32-bit sprites | Added alpha channel support for 32-bit sprites. | `ags261/docs/CHANGES.TXT:207` |
| Room scripts can handle on_key_press and on_mouse_click | Added room script support for on_key_press and on_mouse_click | `ags261/docs/CHANGES.TXT:208` |
| PNG and TGA import in the Sprite Manager | Added ability to import PNG and TGA files in the Sprite Manager. | `ags261/docs/CHANGES.TXT:212` |
| GUI Z-order support | Added GUI Z-order support | `ags261/docs/CHANGES.TXT:215` |
| Script names for views | Added script names for views | `ags261/docs/CHANGES.TXT:228` |
| Plugin API additions (MarkRegionDirty, GetMouseCursor, GetRawColorComponents, MakeRawColorPixel, GetFontType, CreateDynamicSprite, DeleteDynamicSprite; hooks AGSE_FINALSCREENDRAW, AGSE_TRANSLATETEXT) | Added plugin API functions MarkRegionDirty, GetMouseCursor, | `ags261/docs/CHANGES.TXT:202` |
| Max GUIs 40, max GUI buttons 200 | Increased max GUIs to 40, max GUI buttons to 200. | `ags261/docs/CHANGES.TXT:238` |
| Max views 400 | Increased max views to 400. | `ags261/docs/CHANGES.TXT:239` |
| Max objects per room 20 | Increases max objects to 20 per room. | `ags261/docs/CHANGES.TXT:240` |
| system.vsync option | Added system.vsync script option | `ags261/docs/CHANGES.TXT:251` |
| Text script stack size raised to 4 KB | Increased text script stack size to 4 KB. | `ags261/docs/CHANGES.TXT:268` |
| Screenshots saved into save games | Added support for saving screenshots into save games. | `ags261/docs/CHANGES.TXT:214` |
| FOLLOW_EXACTLY in FollowCharacterEx | Added FOLLOW_EXACTLY feature to FollowCharacterEx | `ags261/docs/CHANGES.TXT:232` |
| Separate X and Y character walking speeds | Added ability to specify character X and Y walking speeds | `ags261/docs/CHANGES.TXT:220` |
| Automatic font outlining option | Added option to automatically outline fonts. | `ags261/docs/CHANGES.TXT:213` |
| IsSpeechVoxAvailable / IsMusicVoxAvailable return 0 without a sound card | IsSpeechVoxAvailable and IsMusicVoxAvailable now return 0 | `ags261/docs/CHANGES.TXT:259` |

**Notes:** No ags260 archive; the 'VERSION 2.6, December 2003:' entry is in ags261/docs/CHANGES.TXT. 21 script functions added; 24/32-bit colour and alpha-channel sprites are the headline engine changes. 'VERSION 2.6 Service Pack 1, January 2004:' sits immediately above it in the same file.

#### 2.60 - sub-release 2.6 SP1 (January 2004)

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| 16/32-bit BMP import fixed in editor | Fixed editor importing of some 16 and 32-bit BMP files | `ags261/docs/CHANGES.TXT:171` |
| 800x600 crash with smaller background fixed | Fixed crash in 800x600 games if a background smaller than | `ags261/docs/CHANGES.TXT:179` |
| New-room dialog script inside a room-interaction dialog crash fixed | Fixed crash if you used new-room dialog script command inside | `ags261/docs/CHANGES.TXT:181` |
| Test Game behaviour changed | Changed editor's Test Game code to try and fix problems some | `ags261/docs/CHANGES.TXT:191` |

### 2.61

- Date: May 2004
- Archive: `ags-archives/ags261`; changelog entry header: `ags261/docs/CHANGES.TXT:3` - VERSION 2.61, May 2004

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| AreThingsOverlapping | Added AreThingsOverlapping, DisableGroundLevelAreas, | `ags261/docs/CHANGES.TXT:4` |
| DisableGroundLevelAreas | Added AreThingsOverlapping, DisableGroundLevelAreas, | `ags261/docs/CHANGES.TXT:4` |
| EnableGroundLevelAreas | EnableGroundLevelAreas, FileIsError, HasPlayerBeenInRoom, | `ags261/docs/CHANGES.TXT:5` |
| FileIsError | EnableGroundLevelAreas, FileIsError, HasPlayerBeenInRoom, | `ags261/docs/CHANGES.TXT:5` |
| HasPlayerBeenInRoom | EnableGroundLevelAreas, FileIsError, HasPlayerBeenInRoom, | `ags261/docs/CHANGES.TXT:5` |
| RawDrawImageResized | RawDrawImageResized, RawDrawImageTransparent, | `ags261/docs/CHANGES.TXT:6` |
| RawDrawImageTransparent | RawDrawImageResized, RawDrawImageTransparent, | `ags261/docs/CHANGES.TXT:6` |
| SaveCursorForLocationChange | SaveCursorForLocationChange, SetCharacterFrame, SetGraphicalVariable, | `ags261/docs/CHANGES.TXT:7` |
| SetCharacterFrame | SaveCursorForLocationChange, SetCharacterFrame, SetGraphicalVariable, | `ags261/docs/CHANGES.TXT:7` |
| SetGraphicalVariable | SaveCursorForLocationChange, SetCharacterFrame, SetGraphicalVariable, | `ags261/docs/CHANGES.TXT:7` |
| SetGUIObjectEnabled | SetGUIObjectEnabled, SetInvItemName, SkipUntilCharacterStops script | `ags261/docs/CHANGES.TXT:8` |
| SetInvItemName | SetGUIObjectEnabled, SetInvItemName, SkipUntilCharacterStops script | `ags261/docs/CHANGES.TXT:8` |
| SkipUntilCharacterStops | SetGUIObjectEnabled, SetInvItemName, SkipUntilCharacterStops script | `ags261/docs/CHANGES.TXT:8` |

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| PlayAmbientSound | PlayAmbientSound now does not reset the sound if you play an ambient | `ags261/docs/CHANGES.TXT:95` |
| FaceCharacter | FaceCharacter(EGO,EGO) now does nothing rather than facing left. | `ags261/docs/CHANGES.TXT:98` |
| SetGlobalString | Fixed crash in SetGlobalString if you passed a very long string | `ags261/docs/CHANGES.TXT:129` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Script operators % ! ^ << >> added | Added operators % ! ^ << >> to scripting engine | `ags261/docs/CHANGES.TXT:10` |
| repeatedly_execute_always script event | Added repeatedly_execute_always script event function | `ags261/docs/CHANGES.TXT:12` |
| character[].z variable (levitation while keeping Y baseline) | Added character[].z variable | `ags261/docs/CHANGES.TXT:15` |
| OLE Automation support in the editor for editor-only plugins | Added OLE Automation support to editor | `ags261/docs/CHANGES.TXT:18` |
| Plugin API engine functions BlitSpriteRotated, BlitSpriteTranslucent, CanRunScriptFunctionNow, CallGameScriptFunction, DisableSound, GetDirectSound, UnrequestEventHook; events AGSE_SCRIPTDEBUG, AGSE_AUDIODECODE; entry point AGS_EngineShutdown | Added plugin API engine functions BlitSpriteRotated, | `ags261/docs/CHANGES.TXT:22` |
| game.speech_text_align | Added game.speech_text_align variable | `ags261/docs/CHANGES.TXT:30` |
| game.auto_use_walkto_points | Added game.auto_use_walkto_points variable | `ags261/docs/CHANGES.TXT:32` |
| game.inventory_greys_out | Added game.inventory_greys_out variable | `ags261/docs/CHANGES.TXT:34` |
| game.skip_speech_specific_key | Added game.skip_speech_specific_key variable | `ags261/docs/CHANGES.TXT:36` |
| system.viewport_width, system.viewport_height, system.version | Added system.viewport_width, system.viewport_height, system.version | `ags261/docs/CHANGES.TXT:39` |
| Max dialog messages 3000 | Increased max dialog messages to 3000. | `ags261/docs/CHANGES.TXT:60` |
| Max speech files 2000 -> 3000 | Increased max speech files from 2000 to 3000. | `ags261/docs/CHANGES.TXT:61` |
| Strings encrypted in compiled files | Encrypted strings in compiled files | `ags261/docs/CHANGES.TXT:77` |
| Save-game restore blocked if views were added since the save | Prevent the user restoring a save game if views have been added | `ags261/docs/CHANGES.TXT:87` |
| 'Mouse click only' skip speech style | skip speech style, which only allows | `ags261/docs/CHANGES.TXT:41` |
| CyclePalette rotates in both directions | CyclePalette now supports rotating the colours in both directions. | `ags261/docs/CHANGES.TXT:97` |
| goto-previous keeps a nested topic history | Changed goto-previous to save a nested history of previous topics | `ags261/docs/CHANGES.TXT:69` |
| Cancel button in InputBox and debug Ctrl+X box | Added Cancel button to the InputBox | `ags261/docs/CHANGES.TXT:55` |
| 'Don't automatically lose inventory' option removed (always on) | Don't automatically lose inventory | `ags261/docs/CHANGES.TXT:93` |

**Notes:** Header 'VERSION 2.61, May 2004'. 13 script functions added; scripting-engine changes (% ! ^ << >>, repeatedly_execute_always, character[].z), editor OLE Automation/plugins, and strings encrypted in compiled files.

### 2.62

- Date: November 2004
- Archive: `ags-archives/ags262`; changelog entry header: `ags262/docs/CHANGES.TXT:3` - VERSION 2.62, November 2004

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| AddInventoryToCharacter | Added AddInventoryToCharacter, FileWriteRawChar, GetButtonPic, | `ags262/docs/CHANGES.TXT:4` |
| FileWriteRawChar | Added AddInventoryToCharacter, FileWriteRawChar, GetButtonPic, | `ags262/docs/CHANGES.TXT:4` |
| GetButtonPic | Added AddInventoryToCharacter, FileWriteRawChar, GetButtonPic, | `ags262/docs/CHANGES.TXT:4` |
| GetHotspotName | GetHotspotName, GetObjectName, LoseInventoryFromCharacter, | `ags262/docs/CHANGES.TXT:5` |
| GetObjectName | GetHotspotName, GetObjectName, LoseInventoryFromCharacter, | `ags262/docs/CHANGES.TXT:5` |
| LoseInventoryFromCharacter | GetHotspotName, GetObjectName, LoseInventoryFromCharacter, | `ags262/docs/CHANGES.TXT:5` |
| NewRoomNPC | NewRoomNPC, RemoveObjectTint, SetFadeColor, SetNextScreenTransition, | `ags262/docs/CHANGES.TXT:6` |
| RemoveObjectTint | NewRoomNPC, RemoveObjectTint, SetFadeColor, SetNextScreenTransition, | `ags262/docs/CHANGES.TXT:6` |
| SetFadeColor | NewRoomNPC, RemoveObjectTint, SetFadeColor, SetNextScreenTransition, | `ags262/docs/CHANGES.TXT:6` |
| SetNextScreenTransition | NewRoomNPC, RemoveObjectTint, SetFadeColor, SetNextScreenTransition, | `ags262/docs/CHANGES.TXT:6` |
| SetObjectTint | SetObjectTint text script functions. | `ags262/docs/CHANGES.TXT:7` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| COM Plugin API access to Characters, GlobalMessages, Script #defines, GameDirectory, SaveGame and QuitGame | Added COM Plugin API access to Characters, GlobalMessages, | `ags262/docs/CHANGES.TXT:8` |
| GIF import and Quick Import GIF Frames | Added GIF image import | `ags262/docs/CHANGES.TXT:10` |
| Max sprites displayed at once 39 -> 50 | Increased max sprites displayed at once from 39 to 50 | `ags262/docs/CHANGES.TXT:14` |
| Max hotspots 30 | Increased max hotspots to 30. | `ags262/docs/CHANGES.TXT:17` |
| Max characters 300 | Increased max characters to 300. | `ags262/docs/CHANGES.TXT:18` |
| Max views 600 | Increased max views to 600. | `ags262/docs/CHANGES.TXT:19` |
| Max GUIs 50 and GUI buttons 250 | Increased max GUIs to 50 and max GUI Buttons to 250. | `ags262/docs/CHANGES.TXT:20` |
| characters[].idleview read variable | Added characters[].idleview variable | `ags262/docs/CHANGES.TXT:12` |
| Pixel-perfect click detection for scaled sprites | Pixel-perfect click detection now works with scaled sprites. | `ags262/docs/CHANGES.TXT:16` |
| Objects can use region tint/light levels and walkable-area scaling | Added option for objects to use region tint and light levels | `ags262/docs/CHANGES.TXT:21` |
| game.skipping_cutscene | Added game.skipping_cutscene variable | `ags262/docs/CHANGES.TXT:39` |
| game.abort_key | Added game.abort_key | `ags262/docs/CHANGES.TXT:41` |
| Sierra Portrait Position option supersedes game.swap_portrait | Added Sierra Portrait Position game option | `ags262/docs/CHANGES.TXT:36` |
| GetTime returns the current year | Added ability to get current year to GetTime. | `ags262/docs/CHANGES.TXT:11` |
| Display() no longer pauses the game | rather than pausing the game. | `ags262/docs/CHANGES.TXT:44` |
| 2.61 regression: speeds reset when upgrading a pre-2.55 game | Fixed bug in 2.61 which was resetting all character movement | `ags262/docs/CHANGES.TXT:48` |
| Read-only variables such as mouse.x enforced as read-only | Read-only variables such as mouse.x are now enforced as such. | `ags262/docs/CHANGES.TXT:43` |

**Notes:** Header 'VERSION 2.62, November 2004'. 11 script functions added; COM plugin API extended; a batch of limit increases (hotspots 30, characters 300, views 600, GUIs 50, buttons 250, sprites 50 on screen).

### 2.70

- Date: May 2005 (header: 'VERSION 2.7, May 2005')
- Archive: `ags-archives/ags270`; changelog entry header: `ags270/docs/CHANGES.TXT:3` - VERSION 2.7, May 2005

**Functions added:** none named in the changelog.

**Functions modified / behaviour changed**

| Function | Quote from the changelog | Citation |
|---|---|---|
| StrCopy | StrCopy now works with copying into char buffers less than 200 bytes | `ags270/docs/CHANGES.TXT:122` |
| PlaySound | PlaySound now returns the channel number that the sound is playing on. | `ags270/docs/CHANGES.TXT:127` |
| player | is now kept updated to reflect the current | `ags270/docs/CHANGES.TXT:53` |
| SaveGameSlot / SaveGameDialog | SaveGameSlot/SaveGameDialog are now delayed-response functions | `ags270/docs/CHANGES.TXT:94` |

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Object-based scripting for Characters, Objects, Hotspots, Regions, Inventory Items, GUIs, Overlays, Files and the mouse | Added object-based functions for Characters, Objects, Hotspots, | `ags270/docs/CHANGES.TXT:4` |
| Named character pointers (cEgo, cBman, ...) | Added named pointers to each character | `ags270/docs/CHANGES.TXT:8` |
| Struct member functions, including static members | Added struct member function support, including static member | `ags270/docs/CHANGES.TXT:10` |
| Script array bounds checking | Added script array bounds checking. | `ags270/docs/CHANGES.TXT:12` |
| Script modules (export/import of code) | Added script module support | `ags270/docs/CHANGES.TXT:13` |
| Optional parameters in text scripts | Added support for optional parameters to text script. | `ags270/docs/CHANGES.TXT:19` |
| Enums in script | Added support for enums to script | `ags270/docs/CHANGES.TXT:20` |
| Simple struct inheritance; protected/read-only members | Added simple inheritance support to structs | `ags270/docs/CHANGES.TXT:26` |
| float data type and trigonometry functions | Added float data type | `ags270/docs/CHANGES.TXT:31` |
| Left-to-right operator precedence option | Added left-to-right operator precedence option. | `ags270/docs/CHANGES.TXT:30` |
| 'Enforce object-based scripting' option disables old-style commands | Enforce object-based scripting | `ags270/docs/CHANGES.TXT:33` |
| sprite file indexing to speed up load | Added sprite file indexing to speed up load time | `ags270/docs/CHANGES.TXT:35` |
| #ifdef / #ifndef / #endif / #undef / #error preprocessor directives | Added #ifdef, #ifndef, #endif, #undef and #error preprocessor | `ags270/docs/CHANGES.TXT:43` |
| DEBUG and STRICT predefined macros | Added DEBUG and STRICT pre-defined macros | `ags270/docs/CHANGES.TXT:45` |
| MOD music player switched from JGMOD to DUMB; IT format supported | Changed MOD music player from JGMOD to DUMB | `ags270/docs/CHANGES.TXT:83` |
| Max sprites 30000; overlays 20; custom properties 30 | Increased max sprites to 30000. | `ags270/docs/CHANGES.TXT:80` |
| Unlimited GUI controls | Removed limits on the total number of GUI controls | `ags270/docs/CHANGES.TXT:86` |
| intro.crm renamed room0.crm | Renamed intro.crm to room0.crm | `ags270/docs/CHANGES.TXT:128` |
| Split resources put sprites into the .001 file | If Split Resources Files is checked, the sprites are now put into the | `ags270/docs/CHANGES.TXT:107` |
| Dynamic sprites persisted in save games | Dynamic sprites are now persisted in save games. | `ags270/docs/CHANGES.TXT:92` |
| Script call stack on error | Added script call stack when an error occurs | `ags270/docs/CHANGES.TXT:47` |
| Local variables initialized to 0 | Local variables are now automatically initialized to 0. | `ags270/docs/CHANGES.TXT:69` |
| Improved script type checking | Improved script type checking | `ags270/docs/CHANGES.TXT:66` |
| Two room-changing calls in one script now error | If two room-changing functions are called in one script, an error | `ags270/docs/CHANGES.TXT:87` |
| Script compile speed significantly improved | Significantly improved script compile speed. | `ags270/docs/CHANGES.TXT:104` |
| Multi-word words in the text parser | Added support for multi-word words in text parser. | `ags270/docs/CHANGES.TXT:72` |

**Notes:** Header 'VERSION 2.7, May 2005'. The object-based scripting release: query-style properties for Characters/Objects/Hotspots/Regions/Inventory/GUIs/Overlays/Files/mouse, named pointers, structs with inheritance, enums, float, script modules, macros, and a new compiler. JGMOD -> DUMB for MOD music.

### 2.71

- Date: December 2005
- Archive: `ags-archives/ags271`; changelog entry header: `ags271/docs/CHANGES.TXT:3` - VERSION 2.71, December 2005

**Functions added**

| Function | Quote from the changelog | Citation |
|---|---|---|
| Game.GetMODPattern | Added Game.GetMODPattern, ListBox.InsertItemAt and Maths.ArcTan2 | `ags271/docs/CHANGES.TXT:17` |
| ListBox.InsertItemAt | Added Game.GetMODPattern, ListBox.InsertItemAt and Maths.ArcTan2 | `ags271/docs/CHANGES.TXT:17` |
| Maths.ArcTan2 | Added Game.GetMODPattern, ListBox.InsertItemAt and Maths.ArcTan2 | `ags271/docs/CHANGES.TXT:17` |

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Friendly string support (built-ins return String) | Added friendly string support | `ags271/docs/CHANGES.TXT:4` |
| == and != operators for strings | Added == and != operator support for strings. | `ags271/docs/CHANGES.TXT:10` |
| Sprite file compression option | Added option to compress the sprite file to reduce disk usage. | `ags271/docs/CHANGES.TXT:6` |
| Max speech files per game 10000 | Increased max speech files per game to 10000. | `ags271/docs/CHANGES.TXT:9` |
| Pointer variables in structs | Added support for having pointer variables in structs. | `ags271/docs/CHANGES.TXT:11` |
| Dynamic sprite CreateFromExistingSprite / CreateFromBackground / Crop / Resize / Rotate / Flip / SaveToFile, plus ColorDepth/Width/Height | Added new Dynamic Sprite features: CreateFromExistingSprite, | `ags271/docs/CHANGES.TXT:14` |
| Game.GetMODPattern, ListBox.InsertItemAt, Maths.ArcTan2 | Added Game.GetMODPattern, ListBox.InsertItemAt and Maths.ArcTan2 | `ags271/docs/CHANGES.TXT:17` |
| Object.IgnoreScaling and Character.Scaling; Character.IgnoreScaling renamed ManualScaling | Added Object.IgnoreScaling and Character.Scaling properties | `ags271/docs/CHANGES.TXT:21` |
| const string support | Added const string support | `ags271/docs/CHANGES.TXT:23` |
| 'noloopcheck' keyword | noloopcheck | `ags271/docs/CHANGES.TXT:34` |
| GP_ISFRAMEFLIPPED for GetGameParameter | Added GP_ISFRAMEFLIPPED option to GetGameParameter. | `ags271/docs/CHANGES.TXT:36` |
| Speech/ and Music/ sub-folders in the editor | sub-folders to store speech | `ags271/docs/CHANGES.TXT:29` |
| Editor sprite caching | Added editor sprite caching | `ags271/docs/CHANGES.TXT:7` |
| Lazy evaluation for && and \|\| | Implemented lazy evaluation for && and \|\| operators. | `ags271/docs/CHANGES.TXT:40` |
| Arrays and structs officially supported and documented | Arrays and structs are now officially supported | `ags271/docs/CHANGES.TXT:42` |
| DOS engine discontinued; 'Target DOS' option removed | Removed "Target DOS" option from the menu, since the DOS engine is | `ags271/docs/CHANGES.TXT:73` |
| Insert and Delete keys get keycodes | Insert and Delete keys now have allocated keycodes | `ags271/docs/CHANGES.TXT:50` |
| setup.exe renamed setup.dat | Renamed the setup.exe in the AGS distribution to setup.dat | `ags271/docs/CHANGES.TXT:65` |
| 'Player Enters Screen' events renamed 'Player Enters Room' | Renamed "Player Enters Screen" events to "Player Enters Room" | `ags271/docs/CHANGES.TXT:67` |
| Underscores allowed in GUI and view names | Underscores can now be used in GUI and view names | `ags271/docs/CHANGES.TXT:60` |
| Operator precedence fix: + no longer binds tighter than - | Fixed + having a higher precedence than - and thus 5 - 3 + 2 giving | `ags271/docs/CHANGES.TXT:100` |

**Notes:** Header 'VERSION 2.71, December 2005'. Friendly strings; dynamic sprite methods; pointer members; lazy &&/||; and the removal of the DOS engine ('Removed "Target DOS" option from the menu, since the DOS engine is no longer available.', ags271/docs/CHANGES.TXT:71).

### 2.72

- Date: July 2006
- Archive: `ags-archives/ags272`; changelog entry header: `ags272/docs/CHANGES.TXT:3` - VERSION 2.72, July 2006

**Functions added:** none named in the changelog.

**Functions modified:** none named in the changelog.

**Format / engine / data changes**

| Change | Quote from the changelog | Citation |
|---|---|---|
| Graphic filters: 2x/3x scalers, Hq2x/Hq3x | Added support for graphic filters, and added a standard 2x and 3x | `ags272/docs/CHANGES.TXT:6` |
| Plugin API AGSE_ONSPRITELOAD plus managed-object/mouse/movement-path functions | Added plugin API AGSE_ONSPRITELOAD function | `ags272/docs/CHANGES.TXT:8` |
| ListBox.ScrollDown/ScrollUp/RowCount/HideBorder/HideScrollArrows | Added ListBox.ScrollDown, ScrollUp, RowCount, HideBorder and | `ags272/docs/CHANGES.TXT:14` |
| System.Gamma / SupportsGammaControl replace old system.* variables | Added System.Gamma and SupportsGammaControl | `ags272/docs/CHANGES.TXT:17` |
| Room.Width/Height/ColorDepth/LeftEdge/RightEdge/BottomEdge/TopEdge/MusicOnLoad | Added Room.Width, Height, ColorDepth, LeftEdge, RightEdge, BottomEdge, | `ags272/docs/CHANGES.TXT:19` |
| Movement speeds slower than 1 (-2 = 1/2, -3 = 1/3, ...) | Added ability to use movement speeds slower than 1 | `ags272/docs/CHANGES.TXT:21` |
| Dialog topics can be named; RunDialog et al. ported to OO functions | Added ability to name dialog topics | `ags272/docs/CHANGES.TXT:23` |
| GUI control z-order (BringToFront/SendToBack) | Added GUI Control z-order support | `ags272/docs/CHANGES.TXT:26` |
| Game.SetSaveGameDirectory (incl. My Documents) | Added Game.SetSaveGameDirectory command | `ags272/docs/CHANGES.TXT:29` |
| Game.SpeechFont / Game.NormalFont replace SetSpeechFont / SetNormalFont | Added Game.SpeechFont and Game.NormalFont properties | `ags272/docs/CHANGES.TXT:33` |
| Game.Name, Game.FileName, Object.Loop, Object.Frame | Added Game.Name, Game.FileName, Object.Loop and Object.Frame properties. | `ags272/docs/CHANGES.TXT:36` |
| String.AsFloat; Game.StopSound; writable ViewFrame.Graphic; Region tint getters | Added String.AsFloat property | `ags272/docs/CHANGES.TXT:41` |
| game.read_dialog_option_color | Added game.read_dialog_option_color | `ags272/docs/CHANGES.TXT:48` |
| Sound channels 6 -> 8; more than one ambient sound | Increased sound channels from 6 to 8 | `ags272/docs/CHANGES.TXT:51` |
| GetGameParameter obsoleted | Obsoleted GetGameParameter | `ags272/docs/CHANGES.TXT:56` |
| SetFrameSound obsoleted; ViewFrame.Sound writable | Obsoleted SetFrameSound | `ags272/docs/CHANGES.TXT:59` |
| savegameindex[] obsoleted; ListBox.SaveGameSlots[]; max save games 20 -> 50 | Obsoleted savegameindex[] array | `ags272/docs/CHANGES.TXT:61` |
| DirectSound Hardware Mixer option in Setup | Added DirectSound Hardware Mixer option to Setup. | `ags272/docs/CHANGES.TXT:67` |
| PlayVideo pauses on alt-tab | PlayVideo now pauses the video if the player alt+tabs | `ags272/docs/CHANGES.TXT:95` |
| player.ChangeRoom allowed in game_start | player.ChangeRoom in game_start is now allowed | `ags272/docs/CHANGES.TXT:97` |
| 'Enforce new-style strings' disables old-style string functions | Enforce new-style strings | `ags272/docs/CHANGES.TXT:92` |
| Max GUI label text 2048 characters | Increased permitted length of GUI label text from 200 to 2048 | `ags272/docs/CHANGES.TXT:63` |
| Script editor line length 300 -> 500 characters | Increased script editor line length limit from 300 to 500 characters. | `ags272/docs/CHANGES.TXT:68` |

**Notes:** Header 'VERSION 2.72, July 2006'. Final 2.x release: graphic filters (Hq2x/Hq3x), OO-ification of the remaining system variables (System.*, Room.*), GetGameParameter/SetFrameSound/savegameindex[] obsoleted, sound channels 6 -> 8, max save games 20 -> 50.

