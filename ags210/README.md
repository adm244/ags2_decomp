# Adventure Game Studio 2.10

## Basic information

July 2000 (changelog header: "VERSION 2.1, July 2000")

- Script engine: SeeR 0.94a
- Original DOS image: `orig/ac.coff` (1001472 bytes, md5 `aae771a255a016737945f55ae2daba56`), copied from `/workspace/unpacked/ags-210/ac.coff`
- Original Windows image: not used (the sweep measures the DOS COFF)

## Reverse engineering status

- `orig/ac_symbols.txt`: **658 entries** from the anchored pipeline (commit `bb17acf`):
  106 export functions anchored at their measured registration addresses,
  the rest transferred from the base table. Report: `orig/ac_symbols_report.json`.
  The table was NOT edited by the scaffold or the build; it is the measurement input.

## Source status

`src/` is the **ags207 tree plus the deltas documented in `research/version_deltas.json`**
(citations verified against this version own `DOCS/CHANGES.TXT`).

### What was applied

- unhandled_event (called on inventory use even when a response exists) - call site not located in the tree, NOT applied
- Random: returns 0..MAX instead of 0..MAX-1 - APPLIED in __Rand (src/ac.cpp)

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

They stay in the target list as `not_in_objects`. Their bodies, and the struct fields they
need (character talking colour, per-hotspot enable flags, input box state, ...), are not
documented by the delta corpus, so no approximate implementation was written.

## Measured sweep (DJGPP 2.8.1 under DOSBox)

- Build: **yes** (10/10 objects compiled, warnings only).
- Sweep: `tools/sweep.py --version 2.10`, raw output `work/sweep_210.json`.

| metric | value |
|---|---|
| symbols swept | 658 |
| engine functions (in objects) | 309 |
| matched | 256 |
| mismatched | 53 |
| not_in_objects | 349 |
| instructions matched | 11758 / 21161 |
| targets in `research/targets_210.json` | 402 |

Nothing was added to `src/` after the sweep: every mismatch is in the target list and the
padding differences are reported by `tools/sweep.py`, never hidden.
