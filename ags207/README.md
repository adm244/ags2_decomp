# Adventure Game Studio 2.07

## Basic information

April 2000 (2.07); SR-1..SR-4 May 2000 (see `DOCS/CHANGES.TXT` in the 2.07 archive)

- Build: 2.07.073 (measured in the image: `ACI version 2.07.073`,
  `Compiled on May 19 2000 at 21:56:55`)
- Script engine: SeeR 0.94a
- Original DOS image: `orig/ac.coff` (unpacked from the shipped
  executable with `tools/djp_unpack.py`, header-normalised with
  `tools/fix_coff.py`)
- Original Windows image: none shipped

Observation while disassembling: the 2.07 image is coded in MSVC 6 idioms
(`push ebp; mov ebp,esp`, `leave; ret` epilogues, `mov esi,esi` /
`lea esi,[esi+0x0]` alignment padding, `setle`/`setg` + `movzx` 0/1
materialisation). This matters when instruction matching is attempted -
GCC 2.8 output will not line up with it.

## Reverse engineering status

The previous scaffold of this directory contained a misaligned
`orig/ac_symbols.txt` (256 lines) and a stale `orig/ac_exports.txt`
(missing all 16 new names); `tools/export_table.py` is also unreliable on
2.07 because the export name strings live inside `.text`. Both files were
regenerated from the image (see `work/ags207/DELTA.md` section 0 for the
two tool caveats).

- `orig/ac_exports.txt`: **102 entries** - `character` and `player` (which
  are registered outside `setup_script_exports` in every version, not part
  of the measured stream) followed by the **100 registrations of 2.07 in
  program order**, recovered from the `push fn32 / push str32 / call
  scAdd_External_Symbol` stream at 0x19183..0x19879. 95 functions + 5
  object exports (`interface`, `game`, `gs_globals`, `mouse`, `system`).
  16 of the 100 are new in 2.07. Order is verified: the entries compile
  from `setup_script_exports()` in `src/ac.cpp` in exactly this order.
- `orig/ac_symbols.txt`: **293 entries** (`name;start;end`, decimal,
  `end` = the last byte of the function, matching `diff_symbol.sh`
  `--stop-address=$((END+1))`):
  - **95 script-export functions measured from `orig/ac.coff`**: `start`
    is the address pushed in the registration stream, `end` is the final
    `ret` of the function, both read from the image.
  - **198 non-export functions** taken from the symtransfer report
    (`work/sym/ags-207_report.json`) with status `exact`; every one of
    them starts with a `push ebp` prologue in the 2.07 image.
  - **11 aliases**: symtransfer matched a script export function under its
    C source name (`scSetPal` = `SetPalette`, `__sc_displayspeech` =
    `DisplaySpeech`, `restore_game_dialog` = `RestoreGameDialog`,
    `save_game_dialog` = `SaveGameDialog`, `set_mouse_cursor` =
    `SetMouseCursor`, `set_default_cursor` = `SetDefaultCursor`,
    `set_cursor_mode` = `SetCursorMode`, `play_flc_file` = `PlayFlic`,
    `play_audio_clip_by_index` = `PlaySound`, `__Rand` = `Random`,
    `_sc_strcat` = `StrCat`); both names are listed with the same range.
  - **Not recovered / dropped**: the 7 `changed`, 9 `exact-ambiguous` and
    20 `modified` entries of the symtransfer report, because their
    address mapping cannot be trusted on 2.07 - `GetCursorMode` was
    mapped to 0x13060 (the new `GetCurrentMusic`), `GetInvName` to
    0x13024 (the new `SetSoundVolume`), `FileClose` to 0xd78c (real
    `FileClose` export is 0x134a4), and `load_new_room` to 0x7f8c (the
    new `redo_walkable_areas` helper). Four duplicate names in the report
    (`draw` x3, `pressedon`) were also dropped. These still need fresh RE.
- Transfer breakdown of the raw symtransfer run (263 base symbols):
  `{"exact": 227, "modified": 20, "exact-ambiguous": 9, "changed": 7}`.

## Source status

`src/` is **the ags206 tree plus the measured 2.07 delta** (nothing is
instruction-matched yet). The delta was applied from
`work/ags207/DELTA.md`; everything below was transcribed from
`orig/ac.coff`, not from a source leak.

### GameState (`src/acruntim.h`)

```
2.06                                   2.07
globalscriptvars[100] 0x10c..0x29c     unchanged 0x000..0x29c
inv_order[100]        0x29c            cur_music_number    +0x29c (NEW)
                                       music_repeat        +0x2a0 (NEW)
                                       inv_order[100]      +0x2a4 (MOVED +8)
                                       char_scaled_width[50]  +0x36c (NEW, name provisional)
                                       char_scaled_height[50] +0x3d0 (NEW, name provisional)
                                       music_master_volume  +0x434 (NEW)
                                       walkable_areas_on[16] +0x438 (NEW)
sizeof 0x364                           sizeof 0x448  (play = 0xcbc7c, 0xcbc7c+0x448 = 0xcc0c4)
```

Field offsets and the total size were re-checked statically against the
header (a struct-layout walk of `GameState` gives 0x29c / 0x2a0 / 0x2a4 /
0x36c / 0x3d0 / 0x434 / 0x438 and 0x448), matching the DELTA table.

### 16 new script exports (`src/ac.cpp`)

`ChangeCharacterView` (0x1478c), `FileReadInt` (0x135d8),
`FileWriteInt` (0x13588), `GetCurrentMusic` (0x13060), `LoseInventory`
(0x10ff8), `MoveCharacterDirect` (0x145b8), `PauseGame` (0x13870),
`RemoveWalkableArea` (0x12cdc), `RestoreWalkableArea` (0x12d5c),
`SetLabelText` (0x13918), `SetMusicMasterVolume` (0x12fb0),
`SetMusicRepeat` (0x13074), `SetMusicVolume` (0x12f48),
`SetSoundVolume` (0x13024), `ShakeScreen` (0x13e48), `UnPauseGame`
(0x1387c). All 16 are registered in `setup_script_exports()` at the
positions measured in the binary.

The `quit()` strings are embedded verbatim, including the two bugs of the
original binary: `SetMusicMasterVolume` says
`!SetSoundVolume: invalid volume - must be from 0-100`, and `SetLabelText`
says `SetLabelTexT: invalid object number`. Every string was compared
byte-for-byte against the 2.07 image.

Behavioural deltas vs 3.2.1 that are reproduced as measured: `SetMusicVolume`
accepts 1..5 (not -3..5), `UnPauseGame` decrements unconditionally,
`MoveCharacterDirect` passes 0 as the 5th argument of `walk_character`,
`LoseInventory` takes a plain 0..99 item number and always acts on the
player character.

### Other measured changes applied

- version texts: `AC_VERSION_TEXT "2.07 "`, `ACI_VERSION_TEXT "2.07.073"`.
- music: `stopmusic()` clears `play.cur_music_number`;
  `update_music_volume()` starts from `play.music_master_volume` and clamps
  the result to 0..255; `newmusic()` returns early when `mnum ==
  play.cur_music_number`, stores `play.cur_music_number` before loading,
  passes `play.music_repeat` as the loop flag to `play_midi`, `play_sample`
  and `play_mod`, and tries `music%d.s3m` after `.mod` and `.xm`.
- initialiser: `play.cur_music_number = -1`, `play.music_repeat = 1`,
  `play.music_master_volume = 160` and `walkable_areas_on[16] = 1`.
- script file format: `FileWrite`/`FileRead` no longer use `putw`/`getw`;
  integers are written and read as **three little-endian bytes**
  (`write_int3` / `read_int3`, helpers 0xa3568 / 0xa3738). `FileWriteInt`
  writes the tag byte `'I'` then the 3 bytes; `FileReadInt` checks the tag.
  `FileRead` range check is unchanged in wording
  (`!FileRead: file was not written by FileWrite`, length must be 1..199).
- walkable areas: `redo_walkable_areas()` (helper 0x7f8c) rebuilds
  `thisroom.walls` from a pristine copy kept by `load_new_room()`
  (global 0xc99f0) and blanks every pixel whose area has
  `play.walkable_areas_on[area] == 0`; `RemoveWalkableArea`/`RestoreWalkableArea`
  clear/set that flag and call it.
- `OPT_DONTCHANGEINVCURSOR` (index 14, measured at `game.options[14]`) is a
  new constant in `src/acroom.h` and gates the three
  `game.mcurs[MODE_USE]` assignments in `__actual_invscreen()`.
- `SaveGameDialog` is registered before `SaveScreenShot`, as in the 2.07
  (and 2.06) binary. The committed 2.06 source has these two swapped relative
  to its own binary - left untouched in `ags206`, fixed here.

### Corrections to the DELTA helper table (transcription vs disassembly)

The C transcriptions in DELTA section 3.4 were followed; three helper names
in its summary table are imprecise and were renamed in the source:

- 0x17e0 is `wnewblock(x1,y1,x2,y2)` (the AGS wrapper that allocates and
  blits from `abuf`), not Allegro `create_bitmap`: `ShakeScreen` calls
  `wnewblock(0,0,scrnwid-1,scrnhit-1)`.
- 0x2384 is `wputblock(xx,yy,block,xray)` (draws into `abuf`), not a
  "raw_zoom_blit"; `ShakeScreen` calls `wputblock(0, amount, tty, 0)`.
- 0xa49d4 is Allegro `rest(long)` (the BIOS wait loop), not a custom
  `delay`.
- The screen-buffer global swapped by `ShakeScreen` is `abuf` (0xc9b14);
  the source it swaps in is `screen` (0xdafa4). This is consistent:
  `wputblock` draws into `abuf`.

`set_volume` argument order was checked against
`deps/allegro/src/sound.c` (`set_volume(int digi_volume, int midi_volume)`):
`SetSoundVolume` calls `set_volume(newvol, -1)` (digital volume) and the
fallback branch of `update_music_volume` keeps the 2.06 call
`set_volume(-1, newvol)` (MIDI volume). No contradiction between DELTA and
the 2.06 tree.

### Known gaps - measured 2.07 code that is NOT in `src/` yet

- `play.char_scaled_width[50]` / `char_scaled_height[50]`: only the two
  GameState fields are declared (offsets and element type measured). The
  2.07 code that fills them (0xca81..0xcc98, "fixed bug with hit-testing on
  scaled characters") and its readers (hit-test 0x11fd6/0x12008, speech
  position 0xf1a4/0xf1d9, "speech above the character head") are **not**
  reconstructed.
- The **GUI system** that replaces the 2.06 interface system in 2.07: only
  a minimal `GUIMain` record (stride 0x184, `+0x3c` numcontrols,
  `+0x94` control pointers, `+0x10c` type/number array - the fields
  `SetLabelText` touches), a `GUIMain *guis` pointer and `game.numguis`
  were added. The new GUI click handler at 0x18640 (the second
  `game.options[14]` reader), GUI drawing, the script-visible GUI API, etc.
  are not reconstructed; `src/` still uses the 2.06 `game.iface[]` code.
- `game.numguis`: the measured position is `game+0xa7ec` (0xc8644); it is
  appended at the end of `GameStruct` provisionally. The reconstructed
  `GameStruct` (inherited from 2.05/2.06) does not reproduce the measured
  game-relative offsets at all (`interface` 0x200, `numcharacters` 0x2638,
  `playercharacter` 0x7cfc), so that placement is unverified.
- The file-scope int at 0xc9a68: 2.07 still writes it in `PlayMusic`
  exactly where 2.06 wrote its `cur_music_number` global (mnum in the MIDI
  branch, 0 in the MOD branch). It is kept in `src/ac.cpp` as the existing
  global `cur_music_number`, side by side with the new GameState member
  `play.cur_music_number` (which is the script-visible one). Its source
  name in 2.07 is unresolved.
- Names proposed by role and not provable from any available source:
  `char_scaled_width`/`char_scaled_height`, `OPT_DONTCHANGEINVCURSOR`,
  `redo_walkable_areas`, `pristine_walls`, `guis`, `write_int3`,
  `read_int3`. The `GUIMain` member names are provisional too.
- 7 changed / 9 exact-ambiguous / 20 modified functions still need RE.

### What was verified statically

- `sizeof(GameState)` and all new field offsets (computed from
  `src/acruntim.h`) equal the measured 0x448 / 0x29c / 0x2a0 / 0x2a4 /
  0x36c / 0x3d0 / 0x434 / 0x438.
- `setup_script_exports()` registers the 100 measured names in the measured
  order (checked against the registration stream recovered from the image).
- All 16 new functions exist in `src/ac.cpp` and are registered.
- All 13 `quit()` strings of the new code match the image byte-for-byte.
- `GUIMain` is 0x184 bytes with numcontrols/controls/controltype at
  0x3c/0x94/0x10c.

Not verified: compilation (no DJGPP/MSVC toolchain in this environment and
no build was attempted) and instruction matching (nothing matched yet).
