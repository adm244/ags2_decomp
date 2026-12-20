# 2.07 FULL-TREE MATCH SWEEP (2026-12-19)

Method: `tools/sweep207.py` — a thin driver that imports `tools/sweep206.py`
and `tools/judge.py` unchanged and only repoints the paths to the 2.07 tree:
ORIG = `ags2_decomp/ags207/orig/ac.coff`, SYMBOLS/RESOLVED =
`ags2_decomp/ags207/orig/ac_symbols.txt`, objects = `/workspace/doswork/ags207/src/*.O`.
Same extraction, normalization, padding and reachability rules as the 2.06 sweep;
nothing in the oracle was weakened.

Build: `/workspace/doswork/ags207` = copy of the ags206 build tree with `src/`
replaced by `ags2_decomp/ags207/src`. `build.mk` in the build tree was trimmed to
compile the 10 objects only (no link). One DOSBox run (after waiting for the other
agent's instance to exit), 60 s, `SW207.LOG`: 10 `g++ -c` lines, **no errors and no
warnings**. Objects: AC.O 325,904 B (+7,496 vs 2.06's 318,408).

## Numbers

| metric | value |
|---|---|
| symbols in `ags207/orig/ac_symbols.txt` | 293 |
| engine functions found in the built objects | 254 |
| functions instruction-matched | **230 / 254 = 90.55%** |
| instructions inside matched functions | **13,176 / 15,451 = 85.28%** |
| matched functions that differ only in padding (encoding and/or gap) | 65 |
| engine functions that MISMATCH | 24 |
| symbols with no compiled counterpart | 39 (17 are type/struct symbols, 22 are functions: RestartGame, RestoreGameDialog, SaveGameDialog, *Cursor*, PlayFlic, PlaySound, AddInventory, PlayMusic, SetPalette, GetPalette, Random, Debug, CDAudio, StrCat, StrComp, StrLen, StrCopy, InventoryScreen) |

**Denominator caveat.** The 2.06 sweep ran on `ac_symbols_resolved.txt` (614 names,
297 engine functions); the 2.07 list has 293 names, 254 engine functions. On the
233 names present in BOTH sweeps the comparison is: 2.06 204/216 match (94.4%),
2.07 **205/216 match (94.9%)**; `RunDialog` and `GetLanguageString` went mismatch ->
match, `GetLocationName` went match -> mismatch. The other 60 names are 2.07's
script-export names: 25 match, 13 mismatch, 22 not_in_objects.

## The 24 mismatching engine functions

| # | function | object | orig insns | built insns | first diff @ | original (norm) | built (norm) |
|---|---|---|---|---|---|---|---|
| 1 | `printchar` | AC.O | 6 | 134 | 2 | `mov eax,[ebp+0x8]` | `sub esp,0x14` |
| 2 | `wgettextwidth` | AC.O | 41 | 40 | 36 | `imul edx,DWORD PTR ds:G` | `mov eax,edx` |
| 3 | `wgettextheight` | AC.O | 47 | 46 | 42 | `imul edx,DWORD PTR ds:G` | `mov eax,edx` |
| 4 | `wremap` | AC.O | 117 | 117 | 4 | `mov [ebp-0x4],0x0` | `mov [ebp-0x4],0x1` |
| 5 | `fix_player_sprite` | AC.O | 97 | 97 | 5 | `mov [ebp-0x8],0x0` | `mov [ebp-0x8],0xffffffff` |
| 6 | `DisplaySpeech` | AC.O | 20 | 427 | 2 | `cmp [ebp+0x8],0x0` | `sub esp,0x34` |
| 7 | `AreCharObjColliding` | AC.O | 304 | 306 | 2 | `sub esp,0x24` | `sub esp,0x2c` |
| 8 | `LoseInventory` | AC.O | 46 | 36 | 2 | `push ebx` | `cmp [ebp+0x8],0x0` |
| 9 | `RemoveWalkableArea` | AC.O | 20 | 16 | 3 | `setle dl` | `jle T` |
| 10 | `RestoreWalkableArea` | AC.O | 20 | 16 | 3 | `setle dl` | `jle T` |
| 11 | `SetMusicMasterVolume` | AC.O | 21 | 16 | 2 | `push ebx` | `cmp [ebp+0x8],0x0` |
| 12 | `SetSoundVolume` | AC.O | 20 | 17 | 2 | `mov eax,[ebp+0x8]` | `cmp [ebp+0x8],0x0` |
| 13 | `FileReadInt` | AC.O | 20 | 22 | 2 | `mov eax,[ebp+0x8]` | `sub esp,0x4` |
| 14 | `InterfaceOn` | AC.O | 72 | 34 | 2 | `mov eax,[ebp+0x8]` | `cmp [ebp+0x8],0x0` |
| 15 | `InterfaceOff` | AC.O | 72 | 34 | 2 | `mov eax,[ebp+0x8]` | `cmp [ebp+0x8],0x0` |
| 16 | `SetLabelText` | AC.O | 91 | 82 | 2 | `sub esp,0x4` | `push ebx` |
| 17 | `NewRoomEx` | AC.O | 25 | 33 | 4 | `mov edx,[ebp+0x10]` | `cmp [ebp+0xc],0x13f` |
| 18 | `ShakeScreen` | AC.O | 66 | 65 | 29 | `mov edx,eax` | `and eax,0x1` |
| 19 | `GetLocationName` | AC.O | 339 | 239 | 3 | `push esi` | `cmp DWORD PTR ds:G,0x0` |
| 20 | `FaceLocation` | AC.O | 79 | 77 | 69 | `jmp T` | `mov eax,[ebp-0x4]` |
| 21 | `draw_box` | ACSETUP.O | 200 | 200 | 56 | `push T` | `push G` |
| 22 | `setupmain` | ACSETUP.O | 466 | 466 | 278 | `push 0x9` | `push 0x8` |
| 23 | `clibfilesize` | CLIB32.O | 41 | 41 | 30 | `mov ecx,[eax+edx*1+0x328]` | `...[+0x148]` |
| 24 | `cliboffset` | CLIB32.O | 45 | 45 | 32 | `mov eax,[eax+edx*1+0x328]` | `...[+0x148]` |

## SYMBOL-BOUNDARY errors: 2 of the 24

Both target slices were re-identified against the binary (string refs + the hash of
the normalized instruction stream against every built object symbol, 479 functions):

1. **`printchar`** — the table entry 8064-8469 starts on a 6-instruction setter
   (`push ebp; mov ebp,esp; mov eax,[ebp+0x8]; mov ds:0xb54b4,eax; leave; ret` — the
   same body as built `wtextbackground`/`wtexttransparent`). The real 2.07
   `printchar` starts 16 bytes later at **8080 (0x1f90)** (`sub esp,0x18`, 180
   reachable insns, ends 0x21b3). Even at 8080 it still differs from the built
   function (`sub esp,0x14`, 134 insns) — the 2.06 finding repeats.
2. **`DisplaySpeech`** — the table entry 63140-63196 is the 20-insn
   `__sc_displayspeech` wrapper (string `!DisplaySpeech: invalid character specified`)
   and is an EXACT match for the built `__sc_displayspeech` (same entry shares the
   range). The real `DisplaySpeech` body starts at **61164 (0xeeec)** (`sub esp,0x34;
   push edi; push esi; push ebx`, 494 reachable insns to 0xf5df) and has NO entry in
   `ac_symbols.txt` (2.06's resolved list had it at 60608, 476 insns). Even at 61164 it
   differs from the built function (427 insns).

All other 22 target slices are complete functions whose own strings/behaviour name
them (e.g. `!LoseInventory: invalid inventory number`, `!InterfaceOn: invalid GUI
specified`, `SetLabelTexT: invalid object number`), they start with an entry prologue
and end with `leave; ret`, none matched any other built symbol, and no alternative
start in [start-0x40, start+0x300] matches the built stream. They are CODE differences.

## Nature of the 22 code differences (for the fixers)

- **Bitwise-or vs logical-or in the range guard** (the `shr eax,0x1f` + `setcc`/`or`
  idiom in the original vs `jl`/`jg` in the built object): `LoseInventory`,
  `RemoveWalkableArea`, `RestoreWalkableArea`, `SetSoundVolume`,
  `SetMusicMasterVolume`, and the `NewRoomEx` / `InterfaceOn` / `InterfaceOff` guards.
  The original was compiled from `if ((a<0) | (a>N))`, the source in the tree says
  `||` (or an equivalent structure).
- **`InterfaceOn` / `InterfaceOff`**: original is 72 insns indexing
  `guis[ifn]` (stride 388, reads `on` at +0x90 and `popup` at +0x40, no `ifn--`) and
  its message is `!InterfaceOn: invalid GUI specified`; built is 34 insns on
  `game.iface[ifn]` with `ifn--` and `!InterfaceOn: invalid interface specified`. Real
  2.07 behavioural delta.
- **`GetLocationName`**: matched in 2.06 (239/239); the 2.07 original is 339 insns
  (extra `push esi`/callee-saved registers and body) vs the unchanged 239 built.
- **`AreCharObjColliding`** (304 vs 306, frame 0x24 vs 0x2c), **`SetLabelText`**
  (91 vs 82, frame `sub esp,0x4`), **`FileReadInt`** (20 vs 22, built has an extra
  local / `sub esp,0x4`), **`ShakeScreen`** (66 vs 65 @29), **`FaceLocation`**
  (79 vs 77 @69), **`NewRoomEx`** (25 vs 33; the original tests the two coordinates
  branchlessly with `shr edx,0x1f`, the built compares `[ebp+0xc]` with 0x13f).
- **`wgettextwidth` / `wgettextheight`**: original has `imul edx,DWORD PTR ds:0xb54ac`
  (font scale) where built has `mov eax,edx` (2.07 scale added; same as 2.06).
- **`wremap`** (loop init 0 vs 1), **`fix_player_sprite`** (init 0 vs -1): same as 2.06.
- **`draw_box`**: only the relocation classification — the original pushes
  0x21c6c (a .text address, border_top_left) where the built object pushes its .data
  array: `push T` vs `push G` (same as 2.06).
- **`setupmain`**: `push 0x9` (original) vs `push 0x8` (built) at the dotextmenu call.
- **`clibfilesize` / `cliboffset`: struct field `+0x328` (original) vs `+0x148` (built) —
  the same clib struct-size difference seen in 2.06.

## Carried over from 2.06 (10 of the 24) vs new in 2.07 (14)

- Still mismatching from 2.06: printchar*, wgettextwidth, wgettextheight, wremap,
  fix_player_sprite, DisplaySpeech*, draw_box, setupmain, clibfilesize, cliboffset.
- Fixed since 2.06: RunDialog (25/25), GetLanguageString (28/28).
- New mismatches in 2.07: GetLocationName + the 13 script-export names
  AreCharObjColliding, LoseInventory, RemoveWalkableArea, RestoreWalkableArea,
  SetMusicMasterVolume, SetSoundVolume, FileReadInt, InterfaceOn, InterfaceOff,
  SetLabelText, NewRoomEx, ShakeScreen, FaceLocation.
- Not evaluated in 2.07 (absent from the 293-name table): load_new_room,
  draw_screen_background, mainloop, main.

## Files

- `work/sweep_207.tsv`, `work/sweep_207.json` (same columns/keys as the 2.06 sweep)
- `ags2_decomp/research/targets_207.json` (24 targets, same shape as targets_206.json)
- `work/sweep_207.log` (stdout of the sweep)
- Build tree: `/workspace/doswork/ags207`; batch `sw207.bat`, conf `sw207.conf`,
  log `SW207.LOG` (DOS 8.3 truncates the done marker to `SW207DON.TXT`).
- Sweep driver: `/workspace/tools/sweep207.py` (reuses sweep206.py + judge.py).
