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

- **build**: the build number measured out of the binary of that
  version, with the release it belongs to. The version column is the
  name of the directory we publish; the build column is what the
  binary says, read from its `ACI version X.YY.ZZZ` string. The
  measurement is in `research/build_numbers.json` and in
  `research/build_numbers.md`; a directory named 2.07 holds build
  2.07.073, which is 2.07 SR-4, not the base release.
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

| Version | build | binaries | tree | builds | engine fns | matched | mismatched | not-in-objects | targets | numbers source | build source |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 2.00 | 2.00.028 (2.00) | yes — ac.exe | yes — ags200/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.01 | 2.01.031 (2.01) | yes — ac.exe | yes — ags201/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.02 | 2.02.035 (2.02) | yes — ac.exe | yes — ags202/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.03 | 2.03.039 (2.03) | yes — ac.exe | yes — ags203/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.04 | 2.04.042 (2.04) | yes — ac.exe | yes — ags204/src | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.05 | 2.05.046 (2.05 SR-2) | yes — ac.exe | yes — ags205/src | yes | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | work/BUILD_NOTES.md |
| 2.06 | 2.06.054 (2.06 SR-1) | yes — ac.exe | yes — ags206/src | yes — objects built (no build transcript) | 299 | 299 | 0 | 317 | 317 | work/quality/after_206.json | work/quality/after_206.json |
| 2.07 | 2.07.073 (2.07 SR-4) | yes — ac.exe | yes — ags207/src | yes — objects built (no build transcript) | 322 | 283 | 39 | 338 | 377 | research/targets_gate_207.json | work/sweep_207_anchored.json |
| 2.10 | 2.10.088 (2.10) | yes — ac.exe | yes — ags210/src | yes — objects built (no build transcript) | 309 | 256 | 53 | 349 | 402 | research/targets_210.json | work/sweep_210.json |
| 2.11 | 2.11.089 (2.11) | yes — ac.exe | yes — ags211/src | yes — objects built (no build transcript) | 309 | 256 | 53 | 349 | 402 | research/targets_211.json | work/sweep_211.json |
| 2.12 | 2.12.097 (2.12) | yes — ac.exe | yes — ags212/src | yes — objects built (no build transcript) | 307 | 249 | 58 | 355 | 413 | research/targets_212.json | work/sweep_212.json |
| 2.14 SR-5 | 2.14.119 (2.14 SR-5) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.15 SR-3 | 2.15.132 (2.15 SR-3) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.20 | 2.20.154 (2.20) | yes — acdos.exe, acwin.exe | yes — ags220/src | no — ac.o fails (partial objects built) | 334 | 199 | 135 | 389 | 524 | research/targets_gate_220.json | work/build_220.log |
| 2.21 | 2.21.168 (2.21) | yes — acdos.exe, acwin.exe | yes — ags221/src | yes — objects built (no build transcript) | 330 | 188 | 142 | 394 | 536 | research/targets_221.json | work/sweep_221.json |
| 2.22 | 2.22.181 (2.22) | yes — acdos.exe, acwin.exe | yes — ags222/src | yes — objects built (no build transcript) | 329 | 176 | 153 | 404 | 557 | research/targets_222.json | work/sweep_222.json |
| 2.30 | 2.30.221 (2.30) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.31 | 2.31.246 (2.31) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.40b | 2.40.325 (2.4b) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.50 | 2.50.390 (2.5) | yes — acdos.exe, acwin.exe | yes — ags250/src | no — ac.o fails (partial objects built) | 374 | 161 | 213 | 399 | 612 | research/targets_gate_250.json | work/build_250.log |
| 2.51a | 2.51.440 (2.51a) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.52 | 2.52.455 (2.52) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.54 | 2.54.522 (2.54) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.55 | 2.55.560 (2.55) | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.56d | 2.56.627 (2.56d) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.61 | 2.61.747 (2.61) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.62 | 2.62.772 (2.62) | yes — acdos.exe, acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.70 | 2.70.864 (2.7) | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.71 | 2.71.894 (2.71) | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |
| 2.72 | 2.72.920 (2.72) | yes — acwin.exe | no | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) |

9 of 30 versions have a tracked measurement.

## Build numbers

The version label of a directory is a name we publish; the build
number is a measurement taken from the binary itself (the
`ACI version X.YY.ZZZ` string of the image). The table below is read
from `research/build_numbers.json`, which holds one record per
binary we hold, with its sha256 and its compile date.

| Version | directory | measured build | release | kind | compiled | sha256 |
|---|---|---|---|---|---|---|
| 2.00 | ags-200x | 2.00.028 | 2.00 | base release | Sep 17 1999 at 15:38:58 | 7349e4b0855fbbbe18789c6ef2df605369e77aae575b6d4965735a51dc58acbf |
| 2.01 | ags-201 | 2.01.031 | 2.01 | base release | Sep 24 1999 at 15:53:21 | 0583e021475882f87bb687799faf2785322ba15c90b78d6bdeede77bfbf46a57 |
| 2.02 | ags-202 | 2.02.035 | 2.02 | base release | Oct  2 1999 at 16:49:08 | 8147c8a6d9136416710a771adc3429b913fb03efc99da6e35780a6e09774cd19 |
| 2.03 | ags-203 | 2.03.039 | 2.03 | base release | Nov 22 1999 at 11:23:35 | 2727891fc5961e8334fe29ccf362bca090dabed8e5be55c5ef8e3314b7e263ab |
| 2.04 | ags-204 | 2.04.042 | 2.04 | base release | Jan  8 2000 at 20:35:16 | 724177fccfcee247b6457a5db54b3643ef888e6fc0f0dfbabf1b224a91d36aa3 |
| 2.05 | ags-205 | 2.05.046 | 2.05 SR-2 | sub-release | Feb 17 2000 at 18:30:18 | f8ef30a2ef9fd1575d04b87761139df8db9210a8c403b638be1573f8abbd8d1d |
| 2.06 | ags-206 | 2.06.054 | 2.06 SR-1 | sub-release | Mar  9 2000 at 13:34:37 | 55ef320bd402e593393b8a57147a2441f50ccf13b89d08c049097e8fa7dab1cc |
| 2.07 | ags-207 | 2.07.073 | 2.07 SR-4 | sub-release | May 19 2000 at 21:56:55 | 73d23009a2a584873652d2b0236c85f85883d7cfbfdf30c181dbc21edf731af3 |
| 2.10 | ags-210 | 2.10.088 | 2.10 | base release | Jul 22 2000 at 19:30:11 | 41fe9890c4a21eccbf19e471ac31e8e6ac1bda1b250447deff9c89559275bf0d |
| 2.11 | ags-211 | 2.11.089 | 2.11 | base release | Jul 23 2000 at 16:59:13 | 52f92f92b60d58c454b815376448b90f939df6b072e6d9a565c5749c0c612ef7 |
| 2.12 | ags-212 | 2.12.097 | 2.12 | base release | Aug 22 2000 at 18:42:10 | 7045a1d083659e62a8043a38eab3e335abd6816ea1bfdf7eee1b3da41e3c2c52 |
| 2.14 SR-5 | ags-214-sr5 | 2.14.119 | 2.14 SR-5 | sub-release | Feb 14 2001 at 17:02:48 | 0efde332f779505fce9f788658f4de018b9e8ad00e032b718ca7a9b67a7e7268 |
| 2.15 SR-3 | ags-215-sr3 | 2.15.132 | 2.15 SR-3 | sub-release | Mar 29 2001 at 17:34:51 | cdd8fc04f46ebd09117c0d0c7406bc99e86be34ad7bb39d13741c6bdde1de0e8 |
| 2.20 | ags-22 | 2.20.154 | 2.20 | base release | May 27 2001 at 16:25:39 | f9266a7555a22ffc8f24ab32acbd8dda5079c942ba5bcd19655777aed4d72c3d |
| 2.21 | ags-221 | 2.21.168 | 2.21 | base release | Aug  6 2001 at 23:05:28 | c5e4115feef2220767e11f8c3997729c0574160a3a78acfcce3da4336d9a4766 |
| 2.22 | ags-222 | 2.22.181 | 2.22 | base release | Dec 13 2001 at 23:11:03 | 5d65c72e5b08f68f843c983ac04e87772e8a2335e83262c3b38c5c32bad0bf61 |
| 2.30 | ags-23 | 2.30.221 | 2.30 | base release | Jan 25 2002 at 01:12:47 | 6dca0da51ff8e919583e01af829bf0519c86089d21ee6ce932cb06a0d307dc75 |
| 2.31 | ags-231 | 2.31.246 | 2.31 | base release | Mar 21 2002 at 16:10:57 | 07d697e75c703d71c042cdea4753058e595850e853930db070cfc3fc31b6ff00 |
| 2.40b | ags-24b | 2.40.325 | 2.4b | sub-release | Jul 21 2002 at 02:14:52 | 242941e53db172866abacadd90a7408cbe22f7fe186d0e692571d30f0a84ed71 |
| 2.50 | ags-25 | 2.50.390 | 2.5 | base release | Sep 13 2002 at 19:35:33 | 992da2f2fdfa6181d7332b9a9cc93c098769289129c1f52215c50d7b07c04a8b |
| 2.51a | ags-251a | 2.51.440 | 2.51a | sub-release | Oct 25 2002 at 23:45:02 | 04b95873cc4e49875068d82557b80a8df122228f48a4691766294aa8bb65a716 |
| 2.52 | ags-252 | 2.52.455 | 2.52 | base release | Nov 24 2002 at 17:18:30 | 1d19c0f9b5dc36edf808404adb1c02827acb2d9c6f92e7877b5a4fd9e22304b6 |
| 2.54 | ags-254 | 2.54.522 | 2.54 | base release | Mar 17 2003 at 19:48:44 | 7f0e523b82575e978511c4a8c924bd3a6587aea9c204fba22a2e3c12a4ec5265 |
| 2.55 | ags-255 | 2.55.560 | 2.55 | base release | Jun  1 2003 at 16:07:46 | 3b68b83ad89f332fdac3211a3dcaf7ceb58efb6dca669deb8c63bae1b01f7d70 |
| 2.56d | ags-256d | 2.56.627 | 2.56d | sub-release | Sep  5 2003 at 17:43:55 | d25a107911f5b00afa2d253710896bbd3490b4dd34b012a82851666de1c61712 |
| 2.61 | ags-261 | 2.61.747 | 2.61 | base release | May 30 2004 at 17:42:09 | 8bef55eef5df1f002cc092dce80e096d80f1109317d2a42d4a106cb48731bde1 |
| 2.62 | ags-262 | 2.62.772 | 2.62 | base release | Nov  2 2004 at 19:19:29 | f1a8d6af963d4a30d824f2cdb5123334e8ad9f5125728568fbda41e8ce8ea5c8 |
| 2.70 | ags-27 | 2.70.864 | 2.7 | base release | May 21 2005 at 18:40:12 | 3b3ae7ae9a85601c0c3cd0ac0588fbf0f7e20e5919739cbc483ca9b1b7ebd5dd |
| 2.71 | ags-271 | 2.71.894 | 2.71 | base release | Dec 10 2005 at 17:45:07 | c15e80a27b93999d46991152e5311213f9e3c0af1a3a745a7bd49bb09f8bad9d |
| 2.72 | ags-272 | 2.72.920 | 2.72 | base release | Jul  4 2006 at 19:17:44 | bea7a8554b3124ef58f3df9f20b14d7df115eee5df2dcf60b0e9a8daba5f2a80 |

The per-tree `orig/BUILD.md` files carry the same measurement for
every tree of this repository.

## Sources and reconciliation

Every tracked file for a version is compared with the chosen source. A file that differs is recorded here with its exact numbers; a divergence is resolved by authority, never by editing a JSON file.

### 2.06

- Chosen: `work/quality/after_206.json`.
- Why: newest tracked measurement for this version (generated 2026-12-20 02:02:20).
- Numbers: engine 299, matched 299, mismatched 0, not-in-objects 317, targets 317.
- Agreeing tracked files: `work/quality/baseline_206.json`, `work/sweep_final.json`, `work/sweep_final_verify.json`.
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

### 2.10

- Chosen: `research/targets_210.json`.
- Why: newest tracked measurement for this version (generated 2026-12-20 02:03:21); generated_from `work/sweep_210.json`.
- Numbers: engine 309, matched 256, mismatched 53, not-in-objects 349, targets 402.
- Agreeing tracked files: `work/sweep_210.json`.
- Superseded or divergent tracked files: none.

### 2.11

- Chosen: `research/targets_211.json`.
- Why: newest tracked measurement for this version (generated 2026-12-20 02:05:20); generated_from `work/sweep_211.json`.
- Numbers: engine 309, matched 256, mismatched 53, not-in-objects 349, targets 402.
- Agreeing tracked files: `work/sweep_211.json`.
- Superseded or divergent tracked files: none.

### 2.12

- Chosen: `research/targets_212.json`.
- Why: newest tracked measurement for this version (generated 2026-12-20 02:07:26); generated_from `work/sweep_212.json`.
- Numbers: engine 307, matched 249, mismatched 58, not-in-objects 355, targets 413.
- Agreeing tracked files: `work/sweep_212.json`.
- Superseded or divergent tracked files: none.

### 2.20

- Chosen: `research/targets_gate_220.json`.
- Why: runner-measured gate file (research/targets_gate_*.json): preferred over any local target list or sweep for the same version because a runner measurement cannot be shadowed by a stale local judge; its generated_from `work/sweep_gate.json` is not present in this tree (the runner artifact is not committed).
- Numbers: engine 334, matched 199, mismatched 135, not-in-objects 389, targets 524.
- Agreeing tracked files: `research/targets_220.json`, `work/quality/after_220.json`, `work/quality/baseline_220.json`, `work/sweep_220.json`.
- Superseded or divergent tracked files: none.

### 2.21

- Chosen: `research/targets_221.json`.
- Why: newest tracked measurement for this version (generated 2026-12-20 02:09:04); generated_from `work/sweep_221.json`.
- Numbers: engine 330, matched 188, mismatched 142, not-in-objects 394, targets 536.
- Agreeing tracked files: `work/sweep_221.json`.
- Superseded or divergent tracked files: none.

### 2.22

- Chosen: `research/targets_222.json`.
- Why: newest tracked measurement for this version (generated 2026-12-20 02:10:33); generated_from `work/sweep_222.json`.
- Numbers: engine 329, matched 176, mismatched 153, not-in-objects 404, targets 557.
- Agreeing tracked files: `work/sweep_222.json`.
- Superseded or divergent tracked files: none.

### 2.50

- Chosen: `research/targets_gate_250.json`.
- Why: runner-measured gate file (research/targets_gate_*.json): preferred over any local target list or sweep for the same version because a runner measurement cannot be shadowed by a stale local judge; its generated_from `work/sweep_gate.json` is not present in this tree (the runner artifact is not committed).
- Numbers: engine 374, matched 161, mismatched 213, not-in-objects 399, targets 612.
- Agreeing tracked files: none.
- Superseded or divergent tracked files (recorded, not errors):
  - `research/targets_250.json`: engine 374, matched 160, mismatched 214, not-in-objects 399, targets 613. Differences from the chosen source (chosen vs this file): matched 161 vs 160, mismatched 213 vs 214, targets 612 vs 613, insns matched 4729 vs 4707. Reason: local file of lower authority than the runner-measured gate file; measurement generated 2026-12-19 13:47:10.
  - `work/sweep_250.json`: engine 374, matched 160, mismatched 214, not-in-objects 399, targets 613. Differences from the chosen source (chosen vs this file): matched 161 vs 160, mismatched 213 vs 214, targets 612 vs 613, insns matched 4729 vs 4707. Reason: local file of lower authority than the runner-measured gate file; measurement generated 2026-12-19 13:47:10.

No sweep or target file exists for the remaining 21 versions; every numeric cell for them is `— (not measured)`.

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
| 2.10 | matched + mismatched = engine functions | 256 + 53 = 309 | 309 | yes |
| 2.10 | matched + mismatched + not-in-objects = anchors accounted | 256 + 53 + 349 = 658 | 658 | yes |
| 2.10 | targets = mismatched + not-in-objects | 402 | 53 + 349 = 402 | yes |
| 2.11 | matched + mismatched = engine functions | 256 + 53 = 309 | 309 | yes |
| 2.11 | matched + mismatched + not-in-objects = anchors accounted | 256 + 53 + 349 = 658 | 658 | yes |
| 2.11 | targets = mismatched + not-in-objects | 402 | 53 + 349 = 402 | yes |
| 2.12 | matched + mismatched = engine functions | 249 + 58 = 307 | 307 | yes |
| 2.12 | matched + mismatched + not-in-objects = anchors accounted | 249 + 58 + 355 = 662 | 662 | yes |
| 2.12 | targets = mismatched + not-in-objects | 413 | 58 + 355 = 413 | yes |
| 2.20 | matched + mismatched = engine functions | 199 + 135 = 334 | 334 | yes |
| 2.20 | matched + mismatched + not-in-objects = anchors accounted | 199 + 135 + 389 = 723 | 723 | yes |
| 2.20 | targets = mismatched + not-in-objects | 524 | 135 + 389 = 524 | yes |
| 2.21 | matched + mismatched = engine functions | 188 + 142 = 330 | 330 | yes |
| 2.21 | matched + mismatched + not-in-objects = anchors accounted | 188 + 142 + 394 = 724 | 724 | yes |
| 2.21 | targets = mismatched + not-in-objects | 536 | 142 + 394 = 536 | yes |
| 2.22 | matched + mismatched = engine functions | 176 + 153 = 329 | 329 | yes |
| 2.22 | matched + mismatched + not-in-objects = anchors accounted | 176 + 153 + 404 = 733 | 733 | yes |
| 2.22 | targets = mismatched + not-in-objects | 557 | 153 + 404 = 557 | yes |
| 2.50 | matched + mismatched = engine functions | 161 + 213 = 374 | 374 | yes |
| 2.50 | matched + mismatched + not-in-objects = anchors accounted | 161 + 213 + 399 = 773 | 773 | yes |
| 2.50 | targets = mismatched + not-in-objects | 612 | 213 + 399 = 612 | yes |

Anchors accounted per version: 2.06 616 (`work/quality/after_206.json`); 2.07 660 (`work/sweep_207_anchored.json`); 2.10 658 (`research/targets_210.json`); 2.11 658 (`research/targets_211.json`); 2.12 662 (`research/targets_212.json`); 2.20 723 (`work/quality/after_220.json`); 2.21 724 (`research/targets_221.json`); 2.22 733 (`research/targets_222.json`); 2.50 773 (`work/sweep_250.json`).

### Identities that do not hold

- 2.06 `research/targets_206.json`: targets = mismatched + not-in-objects gives 16 vs 16 + 317 = 333 (not-in-objects 317 from its generated_from sweep work/sweep_baseline.json) — does not hold. Scope: mismatch-only target list (only the mismatching functions are listed); this is a list-scope difference, not an arithmetic error.
- 2.07 `research/targets_2.07.json`: targets = mismatched + not-in-objects gives 39 vs 39 + 338 = 377 (not-in-objects 338 from this file) — does not hold. Scope: mismatch-only target list (only the mismatching functions are listed); this is a list-scope difference, not an arithmetic error.
- 2.07 `research/targets_207.json`: targets = mismatched + not-in-objects gives 39 vs 39 + 338 = 377 (not-in-objects 338 from this file) — does not hold. Scope: mismatch-only target list (only the mismatching functions are listed); this is a list-scope difference, not an arithmetic error.


## Array recomputation

The declared counters of every tracked measurement file were recomputed from its raw array (`results` statuses for a sweep; `first_diff` / `object_insns` presence for a target list): 29 of 29 files agree, and no file declares a total that differs from the number of rows it carries.

## All tracked files

Declared numbers and identity results for every tracked sweep/target file (chosen or not). Anchors accounted is the sweep `total` of the file or of the sweep named in its `generated_from`. When a target list carries no not-in-objects counter, the identities use the not-in-objects of the sweep named in its `generated_from`.

| File | Version | engine | matched | mismatched | not-in-objects | targets | targets scope | matched+mismatched=engine | sum=anchors | targets=mismatched+not-in-objects |
|---|---|---|---|---|---|---|---|---|---|---|
| research/targets_206.json | 2.06 | 297 | 281 | 16 | — (not measured) | 16 | mismatch-only | yes (281 + 16 = 297 = 297) | yes (281 + 16 + 317 = 614 = 614) | NO (16 != 16 + 317 = 333) |
| work/quality/after_206.json | 2.06 | 299 | 299 | 0 | 317 | 317 | sweep rows not matched | yes (299 + 0 = 299 = 299) | yes (299 + 0 + 317 = 616 = 616) | yes (317 = 0 + 317 = 317) |
| work/quality/baseline_206.json | 2.06 | 299 | 299 | 0 | 317 | 317 | sweep rows not matched | yes (299 + 0 = 299 = 299) | yes (299 + 0 + 317 = 616 = 616) | yes (317 = 0 + 317 = 317) |
| work/sweep_baseline.json | 2.06 | 297 | 281 | 16 | 317 | 333 | sweep rows not matched | yes (281 + 16 = 297 = 297) | yes (281 + 16 + 317 = 614 = 614) | yes (333 = 16 + 317 = 333) |
| work/sweep_final.json | 2.06 | 299 | 299 | 0 | 317 | 317 | sweep rows not matched | yes (299 + 0 = 299 = 299) | yes (299 + 0 + 317 = 616 = 616) | yes (317 = 0 + 317 = 317) |
| work/sweep_final_verify.json | 2.06 | 299 | 299 | 0 | 317 | 317 | sweep rows not matched | yes (299 + 0 = 299 = 299) | yes (299 + 0 + 317 = 616 = 616) | yes (317 = 0 + 317 = 317) |
| research/targets_2.07.json | 2.07 | 322 | 283 | 39 | 338 | 39 | mismatch-only | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | NO (39 != 39 + 338 = 377) |
| research/targets_207.json | 2.07 | 322 | 283 | 39 | 338 | 39 | mismatch-only | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | NO (39 != 39 + 338 = 377) |
| research/targets_gate_207.json | 2.07 | 322 | 283 | 39 | 338 | 377 | combined | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | yes (377 = 39 + 338 = 377) |
| work/sweep_207.json | 2.07 | 254 | 230 | 24 | 39 | 63 | sweep rows not matched | yes (230 + 24 = 254 = 254) | yes (230 + 24 + 39 = 293 = 293) | yes (63 = 24 + 39 = 63) |
| work/sweep_207_anchored.json | 2.07 | 322 | 283 | 39 | 338 | 377 | sweep rows not matched | yes (283 + 39 = 322 = 322) | yes (283 + 39 + 338 = 660 = 660) | yes (377 = 39 + 338 = 377) |
| research/targets_210.json | 2.10 | 309 | 256 | 53 | 349 | 402 | combined | yes (256 + 53 = 309 = 309) | yes (256 + 53 + 349 = 658 = 658) | yes (402 = 53 + 349 = 402) |
| work/sweep_210.json | 2.10 | 309 | 256 | 53 | 349 | 402 | sweep rows not matched | yes (256 + 53 = 309 = 309) | yes (256 + 53 + 349 = 658 = 658) | yes (402 = 53 + 349 = 402) |
| research/targets_211.json | 2.11 | 309 | 256 | 53 | 349 | 402 | combined | yes (256 + 53 = 309 = 309) | yes (256 + 53 + 349 = 658 = 658) | yes (402 = 53 + 349 = 402) |
| work/sweep_211.json | 2.11 | 309 | 256 | 53 | 349 | 402 | sweep rows not matched | yes (256 + 53 = 309 = 309) | yes (256 + 53 + 349 = 658 = 658) | yes (402 = 53 + 349 = 402) |
| research/targets_212.json | 2.12 | 307 | 249 | 58 | 355 | 413 | combined | yes (249 + 58 = 307 = 307) | yes (249 + 58 + 355 = 662 = 662) | yes (413 = 58 + 355 = 413) |
| work/sweep_212.json | 2.12 | 307 | 249 | 58 | 355 | 413 | sweep rows not matched | yes (249 + 58 = 307 = 307) | yes (249 + 58 + 355 = 662 = 662) | yes (413 = 58 + 355 = 413) |
| research/targets_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | combined | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| research/targets_gate_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | combined | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| work/quality/after_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | sweep rows not matched | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| work/quality/baseline_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | sweep rows not matched | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| work/sweep_220.json | 2.20 | 334 | 199 | 135 | 389 | 524 | sweep rows not matched | yes (199 + 135 = 334 = 334) | yes (199 + 135 + 389 = 723 = 723) | yes (524 = 135 + 389 = 524) |
| research/targets_221.json | 2.21 | 330 | 188 | 142 | 394 | 536 | combined | yes (188 + 142 = 330 = 330) | yes (188 + 142 + 394 = 724 = 724) | yes (536 = 142 + 394 = 536) |
| work/sweep_221.json | 2.21 | 330 | 188 | 142 | 394 | 536 | sweep rows not matched | yes (188 + 142 = 330 = 330) | yes (188 + 142 + 394 = 724 = 724) | yes (536 = 142 + 394 = 536) |
| research/targets_222.json | 2.22 | 329 | 176 | 153 | 404 | 557 | combined | yes (176 + 153 = 329 = 329) | yes (176 + 153 + 404 = 733 = 733) | yes (557 = 153 + 404 = 557) |
| work/sweep_222.json | 2.22 | 329 | 176 | 153 | 404 | 557 | sweep rows not matched | yes (176 + 153 = 329 = 329) | yes (176 + 153 + 404 = 733 = 733) | yes (557 = 153 + 404 = 557) |
| research/targets_250.json | 2.50 | 374 | 160 | 214 | 399 | 613 | combined | yes (160 + 214 = 374 = 374) | yes (160 + 214 + 399 = 773 = 773) | yes (613 = 214 + 399 = 613) |
| research/targets_gate_250.json | 2.50 | 374 | 161 | 213 | 399 | 612 | combined | yes (161 + 213 = 374 = 374) | yes (161 + 213 + 399 = 773 = 773) | yes (612 = 213 + 399 = 612) |
| work/sweep_250.json | 2.50 | 374 | 160 | 214 | 399 | 613 | sweep rows not matched | yes (160 + 214 = 374 = 374) | yes (160 + 214 + 399 = 773 = 773) | yes (613 = 214 + 399 = 613) |

## Files read but not used

- `research/targets_207_missing.json`: auxiliary target subset (no counters); 1 target entry.
- `work/tmp_one.json`: unversioned scratch.

