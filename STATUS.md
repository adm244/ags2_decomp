# AGS 2.x status

> **This file is generated from the measured JSON files. Do not edit it by hand.**
>
> It is built by `tools/status_report.py` from the measured sweep and target
> JSON files committed in `research/` and `work/`. Regenerate it with:
>
> ```
> python3 tools/status_report.py
> ```
>
> `python3 tools/status_report.py --check` is the guard against drift. It
> recomputes this file from the data and exits non-zero if the committed
> content differs, if two files of the same authority claim different numbers
> for a version, or if a total does not equal the sum of its parts. Run it
> before committing a change to any measured JSON file.
>
> No number here is estimated, interpolated or carried over from a neighbouring
> version. A cell is written `— (not measured)` when no file on disk
> carries that measurement.

This file replaces the hand-written upstream progress table (RE/SR/IM
percentages); that table was a claim, not a measurement, and is not
reproduced here.

## How to read the table

- **binaries**: the executables present in `/workspace/bin/<dir>` where
  the report was generated (`/workspace/bin` missing -> `— (not measured)`).
- **tree**: `yes` when the version has a source tree with `src/` in this
  repository.
- **builds**: build outcome from a build transcript or a measured build note;
  `yes — objects built (no build transcript)` when the only evidence is the
  object symbols in a sweep; `— (not measured)` otherwise.
- **engine fns**: engine functions found in the built objects.
- **matched / mismatched**: instruction-matched / differing engine functions.
- **not-in-objects**: named symbols with no compiled counterpart (unmeasured,
  not matched).
- **targets**: entries of the version target list (mismatched + not-in-objects);
  when no target list exists on disk, the number of measured sweep rows that
  are not matches, counted from that sweep's results.
- **numbers source** / **build source**: the exact file each number came from.

Source preference: a runner-measured gate file (`research/targets_gate_*.json`)
wins over a local target list (`research/targets_*.json`), which wins over a
local sweep (`work/sweep_*.json`), because a runner measurement cannot be
shadowed by a stale local judge; inside one kind the newest measurement wins.
Every sweep/target JSON in the tree is read; only files tracked in git drive
the table, so this document is reproducible from the committed revision
(untracked and unversioned files are listed on stdout only).

## Per-version table

| Version | binaries | tree | builds | engine fns | matched | mismatched | not-in-objects | targets | numbers source | build source |
|---|---|---|---|---|---|---|---|---|---|---|
| 2.00 | yes — ac.exe | yes — ags200/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.01 | yes — ac.exe | yes — ags201/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.02 | yes — ac.exe | yes — ags202/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.03 | yes — ac.exe | yes — ags203/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.04 | yes — ac.exe | yes — ags204/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.05 | yes — ac.exe | yes — ags205/src | yes | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | work/BUILD_NOTES.md |
| 2.06 | yes — ac.exe | yes — ags206/src | yes — objects built (no build transcript) | 299 | 299 | 0 | 317 | 317 | work/sweep_final_verify.json | work/sweep_final_verify.json |
| 2.07 | yes — ac.exe | yes — ags207/src | yes — objects built (no build transcript) | 322 | 283 | 39 | 338 | 377 | research/targets_gate_207.json | work/sweep_207_anchored.json |
| 2.10 | yes — ac.exe | no (only orig/) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.11 | yes — ac.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.12 | yes — ac.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.14 SR-5 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.15 SR-3 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.20 | yes — acdos.exe, acwin.exe | yes — ags220/src | no — ac.o fails (partial objects built) | 334 | 199 | 135 | 389 | 524 | research/targets_gate_220.json | work/build_220.log |
| 2.21 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.22 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.30 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.31 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.40b | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.50 | yes — acdos.exe, acwin.exe | yes — ags250/src | no — ac.o fails (partial objects built) | 374 | 161 | 213 | 399 | 612 | research/targets_gate_250.json | work/build_250.log |
| 2.51a | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.52 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.54 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.55 | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.56d | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.61 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.62 | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.70 | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.71 | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.72 | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |

4 of 30 versions have a tracked measurement.

## Sources and reconciliation

Every tracked file for a version is compared with the chosen source. A file that differs is recorded here with its exact numbers; a divergence is resolved by authority, never by editing a JSON file.

### 2.06

- Chosen: `work/sweep_final_verify.json`.
- Why: newest tracked measurement for this version (generated 2026-12-19 13:01:09).
- Numbers: engine 299, matched 299, mismatched 0, not-in-objects 317, targets 317.
- Agreeing tracked files: `work/sweep_final.json`.
- Superseded or divergent tracked files (recorded, not errors):
  - `research/targets_206.json`: engine 297, matched 281, mismatched 16, not-in-objects — (not measured), targets 16. Differences from the chosen source (chosen vs this file): engine fns 299 vs 297, matched 299 vs 281, mismatched 0 vs 16, targets 317 vs 16, insns matched 27784 vs 21649, insns total 27784 vs 26332. Reason: mismatch-only target list: it lists 16 mismatching entries and carries no not-in-objects counter; older measurement (generated 2026-12-19 12:09:15).
  - `work/sweep_baseline.json`: engine 297, matched 281, mismatched 16, not-in-objects 317, targets 333. Differences from the chosen source (chosen vs this file): engine fns 299 vs 297, matched 299 vs 281, mismatched 0 vs 16, targets 317 vs 333, insns matched 27784 vs 21649, insns total 27784 vs 26332. Reason: older measurement (generated 2026-12-19 12:09:15).

### 2.07

- Chosen: `research/targets_gate_207.json`.
- Why: runner-measured gate file (research/targets_gate_*.json): preferred over any local target list or sweep for the same version because a runner measurement cannot be shadowed by a stale local judge; its generated_from `work/sweep_gate.json` is not present in this tree (the runner artifact is not committed).
- Numbers: engine 322, matched 283, mismatched 39, not-in-objects 338, targets 377.
- Agreeing tracked files: `work/sweep_207_anchored.json`.
- Superseded or divergent tracked files (recorded, not errors):
  - `research/targets_2.07.json`: engine 322, matched 283, mismatched 39, not-in-objects 338, targets 39. Differences from the chosen source (chosen vs this file): targets 377 vs 39. Reason: local file of lower authority than the runner-measured gate file; mismatch-only target list: it lists 39 mismatching entries and omits the 338 not-in-objects declared in its counts; measurement generated 2026-12-19 13:02:31.
  - `research/targets_207.json`: engine 322, matched 283, mismatched 39, not-in-objects 338, targets 39. Differences from the chosen source (chosen vs this file): targets 377 vs 39. Reason: local file of lower authority than the runner-measured gate file; mismatch-only target list: it lists 39 mismatching entries and omits the 338 not-in-objects declared in its counts; measurement generated 2026-12-19 13:02:31.
  - `work/sweep_207.json`: engine 254, matched 230, mismatched 24, not-in-objects 39, targets 63. Differences from the chosen source (chosen vs this file): engine fns 322 vs 254, matched 283 vs 230, mismatched 39 vs 24, not-in-objects 338 vs 39, targets 377 vs 63, insns matched 16402 vs 13176, insns total 24126 vs 15451. Reason: local file of lower authority than the runner-measured gate file; measurement generated 2026-12-19 12:28:07.

### 2.20

- Chosen: `research/targets_gate_220.json`.
- Why: runner-measured gate file (research/targets_gate_*.json): preferred over any local target list or sweep for the same version because a runner measurement cannot be shadowed by a stale local judge; its generated_from `work/sweep_gate.json` is not present in this tree (the runner artifact is not committed).
- Numbers: engine 334, matched 199, mismatched 135, not-in-objects 389, targets 524.
- Agreeing tracked files: `research/targets_220.json`, `work/sweep_220.json`.
- Superseded or divergent tracked files: none.

### 2.50

- Chosen: `research/targets_gate_250.json`.
- Why: runner-measured gate file (research/targets_gate_*.json): preferred over any local target list or sweep for the same version because a runner measurement cannot be shadowed by a stale local judge; its generated_from `work/sweep_gate.json` is not present in this tree (the runner artifact is not committed).
- Numbers: engine 374, matched 161, mismatched 213, not-in-objects 399, targets 612.
- Agreeing tracked files: none.
- Superseded or divergent tracked files (recorded, not errors):
  - `research/targets_250.json`: engine 374, matched 160, mismatched 214, not-in-objects 399, targets 613. Differences from the chosen source (chosen vs this file): matched 161 vs 160, mismatched 213 vs 214, targets 612 vs 613, insns matched 4729 vs 4707. Reason: local file of lower authority than the runner-measured gate file; measurement generated 2026-12-19 13:47:10.
  - `work/sweep_250.json`: engine 374, matched 160, mismatched 214, not-in-objects 399, targets 613. Differences from the chosen source (chosen vs this file): matched 161 vs 160, mismatched 213 vs 214, targets 612 vs 613, insns matched 4729 vs 4707. Reason: local file of lower authority than the runner-measured gate file; measurement generated 2026-12-19 13:47:10.

No sweep or target file exists for the remaining 26 versions; every numeric cell for them is `— (not measured)`.

## Identity checks

Identities verified for each chosen source:

1. matched + mismatched = engine functions
2. matched + mismatched + not-in-objects = anchors accounted (the sweep
   `total`, or the `total` of the sweep named in `generated_from`, or for a
   gate file whose runner sweep is not in the tree, the newest tracked sweep
   for that version)
3. targets = mismatched + not-in-objects

### Chosen source

| Version | identity | left side | right side | holds |
|---|---|---|---|---|
| 2.06 | matched + mismatched = engine functions | 299 + 0 = 299 | 299 | yes |
| 2.06 | matched + mismatched + not-in-objects = anchors accounted | 299 + 0 + 317 = 616 | 616 | yes |
| 2.06 | targets = mismatched + not-in-objects | 317 | 0 + 317 = 317 | yes |
| 2.07 | matched + mismatched = engine functions | 283 + 39 = 322 | 322 | yes |
| 2.07 | matched + mismatched + not-in-objects = anchors accounted | 283 + 39 + 338 = 660 | 660 | yes |
| 2.07 | targets = mismatched + not-in-objects | 377 | 39 + 338 = 377 | yes |
| 2.20 | matched + mismatched = engine functions | 199 + 135 = 334 | 334 | yes |
| 2.20 | matched + mismatched + not-in-objects = anchors accounted | 199 + 135 + 389 = 723 | 723 | yes |
| 2.20 | targets = mismatched + not-in-objects | 524 | 135 + 389 = 524 | yes |
| 2.50 | matched + mismatched = engine functions | 161 + 213 = 374 | 374 | yes |
| 2.50 | matched + mismatched + not-in-objects = anchors accounted | 161 + 213 + 399 = 773 | 773 | yes |
| 2.50 | targets = mismatched + not-in-objects | 612 | 213 + 399 = 612 | yes |

Anchors accounted per version: 2.06 616 (`work/sweep_final_verify.json`); 2.07 660 (`work/sweep_207_anchored.json`); 2.20 723 (`work/sweep_220.json`); 2.50 773 (`work/sweep_250.json`).

### Identities that do not hold

- 2.06 `research/targets_206.json`: targets = mismatched + not-in-objects gives 16 vs 16 + 317 = 333 (not-in-objects 317 from its generated_from sweep work/sweep_baseline.json) — does not hold. Scope: mismatch-only target list (only the mismatching functions are listed); this is a list-scope difference, not an arithmetic error.
- 2.07 `research/targets_2.07.json`: targets = mismatched + not-in-objects gives 39 vs 39 + 338 = 377 (not-in-objects 338 from this file) — does not hold. Scope: mismatch-only target list (only the mismatching functions are listed); this is a list-scope difference, not an arithmetic error.
- 2.07 `research/targets_207.json`: targets = mismatched + not-in-objects gives 39 vs 39 + 338 = 377 (not-in-objects 338 from this file) — does not hold. Scope: mismatch-only target list (only the mismatching functions are listed); this is a list-scope difference, not an arithmetic error.


## Array recomputation

The declared counters of every tracked measurement file were recomputed from its raw array (`results` statuses for a sweep; `first_diff` / `object_insns` presence for a target list): 15 of 15 files agree, and no file declares a total that differs from the number of rows it carries.

## All tracked files

Declared numbers and identity results for every tracked sweep/target file (chosen or not). Anchors accounted is the sweep `total` of the file or of the sweep named in its `generated_from`. When a target list carries no not-in-objects counter, the identities use the not-in-objects of the sweep named in its `generated_from`.

| File | Version | engine | matched | mismatched | not-in-objects | targets | targets scope | matched+mismatched=engine | sum=anchors | targets=mismatched+not-in-objects |
|---|---|---|---|---|---|---|---|---|---|---|
| research/targets_206.json | 2.06 | 297 | 281 | 16 | — (not measured) | 16 | mismatch-only | yes (281 + 16 = 297 = 297) | yes (281 + 16 + 317 = 614 = 614) | NO (16 != 16 + 317 = 333) |
| work/sweep_baseline.json | 2.06 | 297 | 281 | 16 | 317 | 333 | sweep rows not matched | yes (281 + 16 = 297 = 297) | yes (281 + 16 + 317 = 614 = 614) | yes (333 = 16 + 317 = 333) |
| work/sweep_final.json | 2.06 | 299 | 299 | 0 | 317 | 317 | sweep rows not matched | yes (299 + 0 = 299 = 299) | yes (299 + 0 + 317 = 616 = 616) | yes (317 = 0 + 317 = 317) |
| work/sweep_final_verify.json | 2.06 | 299 | 299 | 0 | 317 | 317 | sweep rows not matched | yes (299 + 0 = 299 = 299) | yes (299 + 0 + 317 = 616 = 616) | yes (317 = 0 + 317 = 317) |
| research/targets_2.07.json | 2.07 | 322 | 283 | 39 | 338 | 39 | mismatch-only | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | NO (39 != 39 + 338 = 377) |
| research/targets_207.json | 2.07 | 322 | 283 | 39 | 338 | 39 | mismatch-only | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | NO (39 != 39 + 338 = 377) |
| research/targets_gate_207.json | 2.07 | 322 | 283 | 39 | 338 | 377 | combined | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | yes (377 = 39 + 338 = 377) |
| work/sweep_207.json | 2.07 | 254 | 230 | 24 | 39 | 63 | sweep rows not matched | yes (230 + 24 = 254 = 254) | yes (230 + 24 + 39 = 293 = 293) | yes (63 = 24 + 39 = 63) |
| work/sweep_207_anchored.json | 2.07 | 322 | 283 | 39 | 338 | 377 | sweep rows not matched | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | yes (377 = 39 + 338 = 377) |
| research/targets_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | combined | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| research/targets_gate_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | combined | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| work/sweep_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | sweep rows not matched | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| research/targets_250.json | 2.50 | 374 | 160 | 214 | 399 | 613 | combined | yes (160 + 214 = 374 = 374) | yes (160 + 214 + 399 = 773 = 773) | yes (613 = 214 + 399 = 613) |
| research/targets_gate_250.json | 2.50 | 374 | 161 | 213 | 399 | 612 | combined | yes (161 + 213 = 374 = 374) | yes (161 + 213 + 399 = 773 = 773) | yes (612 = 213 + 399 = 612) |
| work/sweep_250.json | 2.50 | 374 | 160 | 214 | 399 | 613 | sweep rows not matched | yes (160 + 214 = 374 = 374) | yes (160 + 214 + 399 = 773 = 773) | yes (613 = 214 + 399 = 613) |

## Files read but not used

- `research/targets_207_missing.json`: auxiliary target subset (no counters); 1 target entry.
- `work/tmp_one.json`: unversioned scratch.

