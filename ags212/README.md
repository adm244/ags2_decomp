# Adventure Game Studio 2.12

## Basic information

August 2000

- Script engine: SeeR 0.94a
- Original DOS image: `orig/ac.coff` (1004032 bytes, md5 `dbb1a64211f81c9cb340fe0fa778df72`), copied from `/workspace/unpacked/ags-212/ac.coff`
- Original Windows image: not used (the sweep measures the DOS COFF)

## Reverse engineering status

- `orig/ac_symbols.txt`: **662 entries** from the anchored pipeline (commit `bb17acf`):
  112 export functions anchored at their measured registration addresses,
  the rest transferred from the base table. Report: `orig/ac_symbols_report.json`.
  The table was NOT edited by the scaffold or the build; it is the measurement input.

## Source status

`src/` is the **ags207 tree plus the deltas documented in `research/version_deltas.json`**
(citations verified against this version own `DOCS/CHANGES.TXT`).

### What was applied

- none named in the 2.12 changelog
- Random 0..MAX inherited from 2.10 - APPLIED in __Rand (src/ac.cpp)

### What was NOT applied (no body evidence; nothing invented)

Script exports added in this version, named in the changelog and present in the anchored
table, with no source body in the tree:

- `SetCharacterSpeed`
- `SetTalkingColor`
- `AreCharactersColliding`
- `DisableHotspot`
- `EnableHotspot`
- `StrFormat`
- `FlipScreen`
- `SeekMODPattern`
- `InputBox`
- `GetLocationType`
- `CallGlobalScript`
- `GetTime`
- `SetButtonPic`
- `StringToInt`
- `CreateTextOverlay`
- `MoveOverlay`
- `RemoveOverlay`

They stay in the target list as `not_in_objects`. Their bodies, and the struct fields they
need (character talking colour, per-hotspot enable flags, input box state, ...), are not
documented by the delta corpus, so no approximate implementation was written.

## Measured sweep (DJGPP 2.8.1 under DOSBox)

- Build: **yes** (10/10 objects compiled, warnings only).
- Sweep: `tools/sweep.py --version 2.12`, raw output `work/sweep_212.json`.

| metric | value |
|---|---|
| symbols swept | 662 |
| engine functions (in objects) | 307 |
| matched | 249 |
| mismatched | 58 |
| not_in_objects | 355 |
| instructions matched | 10309 / 21241 |
| targets in `research/targets_212.json` | 413 |

Nothing was added to `src/` after the sweep: every mismatch is in the target list and the
padding differences are reported by `tools/sweep.py`, never hidden.
