# Adventure Game Studio 250

## Basic information

September 2002

- Engine shipped: DOS + Windows
- Script engine: AGSScript / SCOM3 (SeeR was dropped in 2.20)
- Build strings in both images: `2.50 ` and `ACI version 2.50.390`; compiled Sep 13 2002
  (DOS 19:35:33, Windows 19:35:25)
- Original DOS image: `orig/ac.coff` (md5 9b987994d150919990fe022f08ed6f65, 2,044,928 bytes;
  unpacked from the shipped executable with `tools/djp_unpack.py`, header-normalised with
  `tools/fix_coff.py`)
- Original Windows image: `orig/acwin.exe`
- Toolchain: DJGPP. The DOS image carries `Allegro 4.0.0, djgpp` (2.05/2.06 shipped Allegro
  3.1); JGMOD and libamp are still linked. The MP3 decoder library cannot be identified from
  the image's strings (no `mpg123` string; `Xing` is still present as the VBR tag name).
- Limits measured in this version: `sizeof(GameState)` 0xD84, MAX_INV 300,
  MAX_CHARACTERS 150, MAX_SPRITES 6000, MAXGSVALUES 300, `game.options` `int[22]`.

## Reverse engineering status

- `orig/ac_symbols.txt`: 181 entries (178 distinct names), transferred from the previous
  scaffolded version with `tools/symtransfer.py` (normalised instruction matching). It covers
  the library-side code (vga256/wset*/mouse/clib27/lzw) plus only 19 of the 249 script
  exports. The one entry that can be checked against a measured 2.50 address agrees
  (`is_valid_character` 0x3bec8).
- `orig/ac_exports.txt`: the 2.50 script export names in registration order (`character`,
  `player` + the 249 `setup_script_exports` entries).
- `orig/ac_export_addrs.txt`: the same table with the measured facts per row:
  `name;vma;cfg_extent;kind;name_string_vma;registration_site` (derived from the image here;
  see `/workspace/research/export_chain.md`).
- **Could not be derived:** a fresh 2.50 function symbol list. The 170 exports that 2.06 lacks
  have measured addresses (and CFG extents for the 70 with no C transcription) but no names
  beyond the export name; the 79 exports 2.06 already had, and every non-export engine
  function, have no 2.50 extent measured. There is no Windows symbol file (2.06 has none
  either). Fresh RE is needed for per-function symbols.

## Source status

`src/` is the committed 2.06 tree (`ags206`, commit 6cab7c6) with the three measured deltas
applied in order — 2.06→2.07, 2.07→2.20, and the 2.06→2.50 map. **Nothing is
instruction-matched yet**, and the tree does not build here (2.50 links Allegro 4.0.0 and a
different MP3 decoder than the `deps/` tree carries; `Makefile.dj` is still the 2.06 one).

- `src/acruntim.h`: 2.50 `GameState`, sizeof 0xD84 with compile-time asserts; the 2.20
  GUI/viewport globals.
- `src/acroom.h`: `CharacterInfo` 0x30C (incl. the 2.20 follow/idle fields), `InterfaceGUI`
  0x184, `Control`, `ObjectInfo` 0x20, the flat 2.50 `GameStruct` with `int options[22]`
  at +0x34, `invinfo[300]` at +0x26B4, `mcurs[10]` at +0x76A8; `OPT_*` 13..21.
- `src/cscomp.h`: the AGSScript/SCOM interface that replaced SeeR in 2.20.
- `src/ac.cpp`: 249 registrations in the measured order, the 7 removed names dropped, and the
  172 added exports (99 C transcriptions from the DELTA reports, 70 disassembly-only stubs,
  the 2 data exports `palette` and `savegameindex`).
- Verification: `python3 tools/verify_250.py` — 8 checks, all PASS (layout asserts, export
  table against the measured chain, definitions, delta block counts, and a `g++ -fsyntax-only`
  parse of the export block against the headers).
- Full report — evidence, what is only transcribed and not re-derived, the unresolved items,
  and the claims in `work/ags250/DELTA.md` that measurement contradicts:
  `docs/source_delta_250.md`.
