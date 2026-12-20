# Quality measurement — style-only changes under the gate (2026-12-20)

The claim: **a style-only change does not move the instruction stream**.
This report records the changes and the gate evidence.

Instrument: `tools/judge.py` / `tools/sweep.py` (DJGPP GCC 2.8.1 in DOSBox,
full rebuild with `--rebuild`, then a sweep of every anchored symbol). The
before files are `work/quality/baseline_206.json` and
`work/quality/baseline_220.json`; the after files are
`work/quality/after_206.json` and `work/quality/after_220.json`.

## Whole-tree result

| version | before | after |
|---|---|---|
| 2.06 | 299/299 match, 27,784/27,784 instructions | **299/299 match, 27,784/27,784 instructions** |
| 2.20 | 199 match / 135 mismatch, 6,866/18,065 instructions | **199 match / 135 mismatch, 6,866/18,065 instructions** |

No symbol changed its verdict in either version (the status of all 616 and 723
swept symbols is identical before and after).

## Functions improved, with the before / after match evidence

**2.06 (`ags206/orig/ac_symbols_resolved.txt`)**

| function | file | style change | before | after |
|---|---|---|---|---|
| `update_invorder` | ac.cpp | local `ff` -> `item`; declaration moved to the top of the block; anchor comment | match 26/26 insns | match 26/26 |
| `set_mouse_cursor` | ac.cpp | parameter `newcurs` -> `cursor_number`; anchor comment | match 38/38 | match 38/38 |
| `cd_installed` | cdrom32.cpp | `0x1500`/`0x15ff` -> named MSCDEX constants; header comment | match 22/22 | match 22/22 |
| `cd_getversion` | cdrom32.cpp | `0x150C`/`0x0100` -> named constants; anchor comment | match 17/17 | match 17/17 |
| `cd_getdriveletters` | cdrom32.cpp | `0x150D` -> constant | match 27/27 | match 27/27 |
| `cd_sendrequest` | cdrom32.cpp | `0x1510` -> constant | match 40/40 | match 40/40 |
| `cd_isplayingaudio` | cdrom32.cpp | `0x0200` -> `CDS_AUDIO_PLAYING` | match 16/16 | match 16/16 |
| `intr` | mouse32.cpp | parameters `numm`/`rrr` -> `interrupt_number`/`registers`; anchor comment | match 34/34 | match 34/34 |
| `mchangestyle` | mouse32.cpp | default `0x7700` -> `L_GREY_` (same value) | match 14/14 | match 14/14 |
| `wgetmode` | wgt2allg.h | spec comment on the BIOS call (`0x0f00`) | match 13/13 | match 13/13 |
| `checkpassword`, `readheader` | wgt2allg.h | stub comments | match 6/6, 4/4 | match 6/6, 4/4 |

**2.20 (`ags220/orig/ac_symbols.txt`)**

| function | file | style change | before | after |
|---|---|---|---|---|
| `update_invorder` | ac.cpp | same as 2.06 | match 26/26 | match 26/26 |
| `set_mouse_cursor` | ac.cpp | same as 2.06 | mismatch 38/38 | mismatch 38/38 (unchanged) |
| `cd_installed` | cdrom32.cpp | same as 2.06 | match 22/22 | match 22/22 |
| `cd_getversion` | cdrom32.cpp | same as 2.06 | match 17/17 | match 17/17 |
| `cd_getdriveletters` | cdrom32.cpp | same as 2.06 | match 27/27 | match 27/27 |
| `cd_sendrequest` | cdrom32.cpp | same as 2.06 | match 40/40 | match 40/40 |
| `cd_isplayingaudio` | cdrom32.cpp | same as 2.06 | match 16/16 | match 16/16 |
| `intr` | mouse32.cpp | same as 2.06 | match 34/34 | match 34/34 |
| `mchangestyle` | mouse32.cpp | same as 2.06 | match 14/14 | match 14/14 |
| `wgetmode` | wgt2allg.h | same as 2.06 | match 13/13 | match 13/13 |
| `checkpassword`, `readheader` | wgt2allg.h | stub comments | match 6/6, 4/4 | match 6/6, 4/4 |

`CSCIGetVersion` (acdialog.cpp) returns a named constant (`CSCI_API_VERSION` =
`0x0100`) instead of the literal; it is not in any anchored table, so the gate
does not compare it.

## What was changed without a per-function gate

These are preprocessor-only edits; the full sweep of each version (above) is
the proof that the objects are unchanged:

- the MSCDEX flags moved from `ac.cpp` and `cdrom32.cpp` into the new
  `cdrom32.h` (one definition instead of two);
- `acdialog.cpp`: `MAXCONTROLS` (20) renamed `MAX_DIALOG_CONTROLS` so that it
  no longer collides with `acroom.h`'s `MAXCONTROLS` (60);
- `Clib32.cpp` renamed `clib32.cpp` (the object is `CLIB32.O`; the Makefiles
  and `tools/accept_loop.py` follow);
- file headers added to 8 files per version; stale `TODO` removed in
  `routefnd.cpp`; stub comments in `libamp.cpp` (not compiled by `build.mk`);
- a tab replaced by spaces in `mouse32.cpp`.

## The trap this measurement produced

Swapping two local declarations inside one declaration statement
(`int want_horiz=1,useloop=0;` -> `int useloop=0,want_horiz=1;` in
`fix_player_sprite`) **breaks the match**: the original initializes
`[ebp-0x4]` with 1 and `[ebp-0x8]` with 0, the swapped source with the
values reversed (first difference at normalized instruction 4, original
`0xa34c..0xa4a8`). Recorded as TRAPS 52. Moving a declaration to the top of
the same block (`update_invorder`) does not change anything.

## Static checker counts (`tools/quality_check.py`)

| run | findings |
|---|---|
| before the changes (both trees, committed tree) | 79 total: stub-without-evidence 32, magic-number 20, file-header 16, duplicate-macro 5, raw-address 4, naming-file 2 |
| after the changes (both trees) | 4 total: duplicate-macro 4 (`PCKD` in `cdrom32.cpp` + `acroom.h`; `MAXCURSORS` in `mouse32.cpp` + `mousew32.cpp`, each counted once per version) |
