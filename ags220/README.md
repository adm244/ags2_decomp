# Adventure Game Studio 220

## Basic information

May 2001 (build string in the binary: **2.20.154**, compiled 27 May 2001)

- Engine shipped: DOS **and** Windows
- Script engine: **AGSScript / SCOM3** (the text script compiler and interpreter
  were completely rewritten in 2.20; SeeR 0.94a is gone)
- Original DOS image: `orig/ac.coff` (unpacked from the shipped executable
  with `tools/djp_unpack.py`, header-normalised with `tools/fix_coff.py`;
  identical to `/workspace/unpacked/ags-22/acdos.coff`, md5
  `2c98f7f8cb7458d654b0ffe6c504ad6f`, 1 099 264 bytes)
- Original Windows image: `orig/acwin.exe` (PE32, ACI version 2.20.154)
- Measured globals: `play` (GameState) = 0xC52AC, sizeof **0x468**;
  `game` (GameStruct) = 0xB2C28, sizeof **0xBF84**; `palette` = 0xC5714
  (= play + 0x468)

## Reverse engineering status

- `orig/ac_symbols.txt`: 221 functions, transferred from 2.06 with
  `tools/symtransfer.py` (normalised instruction matching).
- Transfer breakdown: {"exact": 201, "exact-ambiguous": 8, "changed": 8, "modified": 14}
- **The transferred symbol list is from 2.06 and has not been re-checked
  against the 2.20 image** (the 2.07 list was measured to be misaligned; treat
  this one as unverified for offsets). It does not contain the 76 functions
  added in 2.07/2.20.
- `orig/ac_exports.txt`: the **161 measured script exports** of 2.20 in
  registration order (153 functions + 6 data objects in `setup_script_exports`,
  plus the computed `character` and `player`).
- `orig/ac_export_symbols.txt`: the same 161 exports with their measured
  implementation addresses and registration sites
  (source: `/workspace/research/export_chain.md` section 2.20, derived only
  from the five COFF images).
- `orig/ac_exports_raw.txt`: raw string dump of the scaffold, not an export list.

Export chain (per `export_chain.md`): 2.07 -> 2.20 adds **61** registrations
(60 functions + the data object `palette`) and removes **2**
(`GetPalette`, `SetPalette`). 16 of the 77 "NEW" rows in
`work/ags220/DELTA.md` (ChangeCharacterView, FileReadInt, FileWriteInt,
GetCurrentMusic, LoseInventory, MoveCharacterDirect, PauseGame,
RemoveWalkableArea, RestoreWalkableArea, SetLabelText, SetMusicMasterVolume,
SetMusicRepeat, SetMusicVolume, SetSoundVolume, ShakeScreen, UnPauseGame) are
already 2.07 exports; the report's "2.06 and 2.07 identical (86)" baseline is
wrong (2.07 = 102 named registrations).

## Source status

`src/` is the **ags206 tree (commit 6cab7c6) plus the measured 2.07 and 2.20
deltas** (`work/ags207/DELTA.md` and `work/ags220/DELTA.md`). Nothing is
instruction-matched yet and the tree **does not build as-is**: the 2.20
SCOM3/AGSScript rewrite is not documented by any of the delta reports (only
the changelog says the compiler and interpreter were rewritten), and several
2.20 callees changed signature (see the header of the new-functions block in
`ac.cpp`).

### What was applied

`src/acruntim.h`
- `GameState` = 2.20 layout (0x468): inserted `sierra_inv_color` (+0xF8, inferred
  name, default 7) and `talkanim_speed` (+0xFC, proved, default 5); background
  block moved +8 (`bg_frame` 0x100, `bg_anim_delay` 0x104, `wait_counter` 0x108);
  `next_screen_transition` at 0x10C replaces 2.06's `no_fade` (2.20 never
  writes -1); `bg_frame_locked` 0x110; `globalscriptvars` 0x114; new tail
  `cur_music_number` 0x2A4, `music_repeat` 0x2A8, `inv_order[100]` 0x2AC,
  `char_sprwidth[50]` 0x374, `char_sprheight[50]` 0x3D8, `music_master_volume`
  0x43C, `walkable_areas_on[16]` 0x440, `screen_flipped` 0x450,
  `offsets_locked` 0x452, `entered_at_x/y` 0x454/0x458, `want_speech` 0x45C,
  `skip_display` 0x460, `stop_dialog_at_end` (char) 0x464.
- `DIALOG_RUNNING` / `DIALOG_STOP` constants.

`src/acroom.h`
- `InterfaceElement` rewritten to the 2.20 size **0x184** with the measured
  anchors (x +0x28, y +0x2C, numcontrols +0x3C, control pointer table +0x94);
  the rest is placeholder. `MAX_GUIS` 20, `MAXCONTROLS` 60.
- `InventoryItemInfo` = **0x14** (2.06: 0x44), field 0 = picture.
- Option constants: `OPT_FIXEDINVCURSOR` 14 (2.07), `OPT_NOLOSEINV` 15,
  `OPT_NOSCALEFNT` 16, `OPT_FADETYPE` 19 (replaces OPT_INSTANTCHANGE).
- `OriGameStruct` rebuilt so that the measured anchors hold:
  options +0x1E, script `interface` object +0x200, numcharacters +0x4638,
  chars +0x463C, playercharacter +0x7CFC, numinvitems +0x8538, invinfo +0x8558,
  size **0xBF84**. Everything in an `unknown_*` member is filler: the 2.20 head
  (0x2000 larger than 2.06) could not be reconstructed (DELTA 5.3 #3).

`src/ac.cpp`
- 76 new script functions (the 60 added in 2.20 + the 16 added in 2.07 with
  their 2.20 bodies), `palette` data export and `UpdatePalette`;
  `GetPalette` / `SetPalette` removed.
- `setup_script_exports()` rewritten to the 161 measured registrations
  (159 in the table + `character` / `player` registered in `load_game_file`).
- 2.20 semantics for the shared functions: `update_music_volume` uses
  `play.music_master_volume + music_volume*30` clamped 0..255;
  `play.cur_music_number`; `stopmusic` sets it to -1; GUI code uses the
  heap `guis[]` / `numguis` and `controls[]->`; `game.options[19]` copied
  into `play.next_screen_transition` before every room change;
  `OPT_NOLOSEINV` skip in `run_event_block`; `get/set_graph_variable` use
  `play.globalscriptvars`; reset initial values; verbatim quit strings
  including the original typos (`SetSoundVolume` in SetMusicMasterVolume,
  `SetBackgrondFrame`, `SetTAlkingColor`, `SetLabelTexT`, `SetCharTransparent` /
  `SetObjectTransparent` saying "object").

### Static verification (done)

The headers were checked with `g++ -m32 -c` + `static_assert` against the
measured values (no link, stub libc/seer headers):

| item | measured | computed |
|---|---|---|
| sizeof(GameState) | 0x468 | 0x468 |
| sizeof(GameStruct) | 0xBF84 | 0xBF84 |
| sizeof(InterfaceElement) | 0x184 | 0x184 |
| sizeof(InventoryItemInfo) | 0x14 | 0x14 |
| sizeof(CharacterInfo) | 0x140 | 0x140 |
| GameStruct.options | 0x1E | 0x1E |
| GameStruct.iface (script `interface`) | 0x200 | 0x200 |
| GameStruct.numcharacters | 0x4638 | 0x4638 |
| GameStruct.chars | 0x463C | 0x463C |
| GameStruct.playercharacter | 0x7CFC | 0x7CFC |
| GameStruct.numinvitems | 0x8538 | 0x8538 |
| GameStruct.invinfo | 0x8558 | 0x8558 |

Every GameState offset of the DELTA table (0x000, 0x014, 0x0DC, 0x0E0, 0x0E4,
0x0F4, 0x0F8, 0x0FC, 0x100, 0x104, 0x108, 0x10C, 0x110, 0x114, 0x2A4, 0x2A8,
0x2AC, 0x374, 0x3D8, 0x43C, 0x440, 0x450, 0x452, 0x454, 0x458, 0x45C, 0x460,
0x464) is asserted and passes. All 76 new/2.07 export names resolve to a
function definition in `ac.cpp`; the 161 registrations are unique.

## What is NOT derived

- The **2.20 head of GameStruct** (between `options[20]` and `numcharacters`):
  only the anchors above are real; the 0x2000 growth is unexplained
  (DELTA 5.3 #3). `game.iface` is modelled as the stale pointer registered as
  the script object.
- The real **2.20 GUI control objects** (only the offsets touched by the
  exports are known: label text +0x20, slider min/max/value +0x20/+0x24/+0x28,
  button pictures +0x54..+0x60). `InterfaceButton` is a placeholder type.
- Where the **inventory item name** lives (the 0x14 record has none).
- The **clear palette / dissolve transition** routine (transition 2).
- The **save/restore** of 2.20 beyond the exported `SaveGameSlot` writer
  (transcribed from the report; parts marked ??? could not be transcribed)
  and `RestoreGameSlot` wrapper.
- The **SCOM3/AGSScript** engine and its data structures (not measured by any
  delta report). `src/scriptrt.cpp` and the SeeR includes are the 2.06 ones.
- Helper identities only known by address (DELTA 5.2).

## Notes on the delta reports

- `work/ags220/DELTA.md` lists `char_sprwidth[100]` / `char_sprheight[100]`; the
  measured spans (0x374..0x3D8 and 0x3D8..0x43C) are 0x64 bytes = **50** shorts
  each (MAX_CHARACTERS). The header uses 50.
- `work/ags220/DELTA.md` export baseline is wrong (see above); the header now
  follows `/workspace/research/export_chain.md`.
- `work/ags207/DELTA.md` says 2.07 FileWrite/FileWriteInt use a 3-byte int
  helper (0xa3568); the 2.20 report shows `putw` for FileWriteInt. The 2.20
  transcription is used here; the discrepancy is unresolved.
- `SetMusicMasterVolume`: both reports record the quit string saying
  "!SetSoundVolume"; kept verbatim.
- `work/ags220/DELTA.md` 4.2 says "the option array keeps its size and position";
  in the modelled header `options[20]` is at +0x1E as measured, the rest of the
  head is filler.
