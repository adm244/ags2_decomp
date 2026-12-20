# AGS 2.x DECOMPILATION — AUTHORITATIVE STATUS (2026-12-20)

Supersedes the 2026-12-19 table (which still claimed 2.06 at 281/297 = 94.61%,
2.07 at 230/254, and 2.20/2.50 at zero matched, and predated the hidden-body
audit). Every number below was re-read from the file named in the last column
on 2026-12-20, after merging `1c8aece` (the runner-measured lists measured with
the repo judge); no number is carried over from an earlier document, and every
cell that has no measured value says `— (not measured)`.

## Executive summary (10 lines)

1. **30** AGS 2.x versions are in `/workspace/bin` (2.00–2.72); **10** have a source tree
   (2.00–2.07, 2.20, 2.50) and the other **20** are binaries only.
2. Totals: **7 fully decompiled** (2.00–2.05 upstream, 2.06 measured), **3 partially**
   (2.07, 2.20, 2.50), **0 at zero**, **20 untouched**.
3. **2.06 is CLOSED**: 299/299 engine functions, 27,784/27,784 instructions, 0 mismatched
   (`work/sweep_final.json`, re-confirmed byte-for-byte by `work/sweep_final_verify.json`).
4. **2.07**: 322 engine functions, 283 matched / 39 mismatched, 16,402 of 24,126 instructions,
   338 not-in-objects (`research/targets_207.json`); the runner twin agrees on every number.
5. **2.20**: 334 / 199 / 135, 6,866 of 18,065 instructions, 389 not-in-objects, 524 targets —
   `research/targets_220.json` and the runner twin `research/targets_gate_220.json` now agree
   exactly (the earlier 198/136 gate list predated commit `32891c6`).
6. **2.50**: 374 / 161 / 213, 4,729 of 20,812 instructions, 399 not-in-objects, 612 targets of
   which 79 are `*_body` (`research/targets_gate_250.json`, runner-measured with the repo judge);
   `draw_text_centre` is a MATCH now. The local list `research/targets_250.json` is one sweep
   behind (160 / 214, 613 targets) and is NOT the canonical one.
7. **144 hidden bodies** (64 in 2.20, 80 in 2.50) recovered by `research/hidden_bodies.md`;
   only DisplaySpeech reaches a built object, and it MISMATCHES in both versions.
8. **One-bit shift class** (`research/shift1_class.json`): 0 pure cases in 2.20, 1 in 2.50
   (`draw_text_centre`) plus 10 mixed cases in 2.50; the fold is in the repo judge and is what
   turns 2.50 into 161/213 (TRAPS 48).
9. **Builds**: 2.05 and 2.06 build; 2.07 objects build; **2.20 and 2.50 are PARTIAL**
   (`ac.o` fails, the rest builds under `make -k`); the 20 binary-only versions have no tree.
10. **Missing builds**: 11 recovered from inside archived AGS games (`research/missing_builds.md`,
    `recovered/`, `/workspace/dl/missing2/`); 2.13 is absent after an executable-level sweep of
    811 archive.org items. Toolchain = release `toolchain-djgpp281` (`toolchain/SHA256SUMS`);
    TRAPS = 48 entries.

## 1. Per-version table (all 30 versions of the 2.x family)

- **binaries** = what is in `/workspace/bin/<dir>`; **tree** = scaffolded source tree in this fork;
  **builds** = a compile was run and its result recorded; **engine fns** = engine functions found in
  the built objects; **matched / mismatched** = instruction-matched / differing functions;
  **not-in-objects** = named symbols with no compiled counterpart (unmeasured, not matched);
  **targets** = entries of the version target list (mismatched + not-in-objects).
- `— (not measured)` means no file on disk carries this value. It is never an estimate.

| Version | binaries (`/workspace/bin`) | tree | builds | engine fns | matched | mismatched | not-in-objects | targets | what is missing | source of the numbers |
|---|---|---|---|---|---|---|---|---|---|---|
| 2.00 | yes — `ags-200x/ac.exe` | `ags200` | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | nothing pending per the upstream table; not re-measured in this audit | `ags2_decomp/STATUS.md` (upstream table: RE/SR/IM 100%) |
| 2.01 | yes — `ags-201/ac.exe` | `ags201` | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | nothing pending per the upstream table; not re-measured in this audit | `ags2_decomp/STATUS.md` (upstream table: RE/SR/IM 100%) |
| 2.02 | yes — `ags-202/ac.exe` | `ags202` | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | nothing pending per the upstream table; not re-measured in this audit | `ags2_decomp/STATUS.md` (upstream table: RE/SR/IM 100%) |
| 2.03 | yes — `ags-203/ac.exe` | `ags203` | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | nothing pending per the upstream table; not re-measured in this audit | `ags2_decomp/STATUS.md` (upstream table: RE/SR/IM 100%) |
| 2.04 | yes — `ags-204/ac.exe` | `ags204` | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | nothing pending per the upstream table; not re-measured in this audit | `ags2_decomp/STATUS.md` (upstream table: RE/SR/IM 100%) |
| 2.05 | yes — `ags-205/ac.exe` | `ags205` | yes — measured under DJGPP 2.8.1 / DOSBox | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | nothing pending per the upstream table; build measured, sweep not re-run | `work/BUILD_NOTES.md` (build); `ags2_decomp/STATUS.md` (upstream table: 100%) |
| **2.06** | yes — `ags-206/ac.exe` | `ags206` | yes | **299** | **299** | **0** | **317** | 0 (CLOSED — nothing left to draft; 616 sweep rows = 299 match + 317 not-in-objects) | **nothing — closed** | `work/sweep_final.json` (12:44) and `work/sweep_final_verify.json` (13:01) |
| **2.07** | yes — `ags-207/ac.exe` | `ags207` | yes — objects built, source of the sweep | **322** | **283** | **39** | **338** | 39 in the mismatch list (`research/targets_207.json`); 377 in the gate list (39 mismatch + 338 not-in-objects) | 39 mismatching functions = 16,402 of 24,126 instructions not yet matched; 338 symbols have no compiled counterpart; the 39 are drafted 39/39 but none is committed to `src/` | `research/targets_207.json` (anchored re-sweep, `work/sweep_207_anchored.json`); twin `research/targets_gate_207.json` agrees |
| 2.10 | yes — `ags-210/ac.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.11 | yes — `ags-211/ac.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.12 | yes — `ags-212/ac.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.14 SR-5 | yes — `ags-214-sr5/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep. Extra builds recovered: 2.14.110 (base) and 2.14.118 (SR-4, candidate) inside archived games | `research/missing_builds.md` (recovered builds only) |
| 2.15 SR-3 | yes — `ags-215-sr3/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep. Extra builds recovered: 2.15.124 (base) and 2.15.130 (SR-2) | `research/missing_builds.md` (recovered builds only) |
| **2.20** | yes — `ags-22/acdos.exe` + `acwin.exe` | `ags220` (scaffold) | **partial** — `ac.o` fails (`RoomObject.transparency`, `scrnheight`, SCOM3/AGSScript); rest built with `make -k` | **334** | **199** | **135** | **389** | **524** | 135 mismatching functions = 6,866 of 18,065 instructions; 389 not-in-objects; 63 of the 64 hidden bodies have no built object (unmeasured); `ac.o` does not compile | `research/targets_220.json` (13:49, `work/sweep_220.json`); twin `research/targets_gate_220.json` (runner-measured) agrees on all numbers; build: `work/build_220.log` |
| 2.21 | yes — `ags-221/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.22 | yes — `ags-222/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.30 | yes — `ags-23/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.31 | yes — `ags-231/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.40b | yes — `ags-24b/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep. Extra Win32 builds recovered: 2.40.311 and 2.40.321 (2.4a) | `research/missing_builds.md` (recovered builds only) |
| **2.50** | yes — `ags-25/acdos.exe` + `acwin.exe` | `ags250` (scaffold) | **partial** — `ac.o` fails (`acroom.h:1309`, `blit` arity); rest built with `make -k` | **374** | **161** | **213** | **399** | **612** (79 are `*_body`) | 213 mismatching functions = 4,729 of 20,812 instructions not matched; 399 not-in-objects; 78 of the 79 `*_body` entries have no built object; `ac.o` does not compile; 10 mismatches still carry folded 1-bit shift pairs alongside real diffs | `research/targets_gate_250.json` (runner-measured with the repo judge; 612 targets) — canonical. `research/targets_250.json` is one sweep behind (160 / 214, 4,707 of 20,812, 613 targets); build: `work/build_250.log` |
| 2.51a | yes — `ags-251a/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.52 | yes — `ags-252/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.54 | yes — `ags-254/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.55 | yes — `ags-255/acwin.exe` (Windows only) | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.56d | yes — `ags-256d/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.61 | yes — `ags-261/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.62 | yes — `ags-262/acdos.exe` + `acwin.exe` | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.70 | yes — `ags-27/acwin.exe` (Windows only) | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.71 | yes — `ags-271/acwin.exe` (Windows only) | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |
| 2.72 | yes — `ags-272/acwin.exe` (Windows only) | no | no (no tree) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | — (not measured) | no tree, no build, no sweep — nothing measured | — (not measured) |

Totals: 30 versions; 7 fully decompiled (2.00–2.05 upstream + 2.06 measured), 3 partially
(2.07, 2.20, 2.50), 0 at zero, 20 untouched.

## 2. Derived rates (arithmetic on the cells above, no new measurement)

| Version | matched / engine fns | instructions matched / total | source |
|---|---|---|---|
| 2.06 | 299/299 = 100% | 27,784/27,784 = 100% | `work/sweep_final.json` |
| 2.07 | 283/322 = 87.89% | 16,402/24,126 = 67.99% | `research/targets_207.json` |
| 2.20 | 199/334 = 59.58% | 6,866/18,065 = 38.01% | `research/targets_220.json` = `research/targets_gate_220.json` |
| 2.50 | 161/374 = 43.05% | 4,729/20,812 = 22.72% | `research/targets_gate_250.json` |
| 2.00–2.05 | — (not measured) | — (not measured) | — |

## 3. Where the disk and the brief disagree (all recorded, none smoothed)

1. **2.50 is 161/213 only in the runner list.** `research/targets_gate_250.json` (commit `3077847`)
   says 374 / 161 / 213, 4,729 of 20,812 instructions, 399 not-in-objects, 612 targets, 79
   `*_body`. `research/targets_250.json` (13:47) still says 374 / 160 / 214, 4,707 of 20,812,
   613 targets, because it was swept before the shift1 fold was in the judge (TRAPS 48: the CLI
   sweep shadowed the repo judge). This table uses the runner list; the stale local list is named
   here so nobody drafts `draw_text_centre` (a MATCH since the fold).
2. **2.20 used to disagree, and no longer does.** Before the merge of `1c8aece`,
   `research/targets_gate_220.json` read 198 / 136 (326 not-in-objects) against
   `research/targets_220.json` 199 / 135 (389 not-in-objects): the gate file predated commit
   `32891c6` (the entry-43 corrections, CallGlobalScript matches) and the hidden-body tables.
   After the merge both files say 334 / 199 / 135, 6,866 of 18,065, 389 not-in-objects, 524 targets.
3. **2.50 target count is 612 (runner) and 613 (stale local).** Both hold 79 `*_body` entries;
   the difference is the single entry the fold turned into a match.
4. **2.06 is closed, not at 281/297.** `work/sweep_final.json` and its twin
   `work/sweep_final_verify.json` both say 299/299 engine functions and 27,784/27,784
   instructions with 0 mismatched. `research/targets_206.json` still holds the old 281/16 list;
   it is the input of the closing sweep, not its result.
5. **TRAPS 48 shadowing.** `sweep206.py`, `sweep207.py`, `accept_loop.py`,
   `parasite_batch.py` and `parasite_check.py` imported `/workspace/tools/judge.py` (no
   `normalize_shift1`) instead of the repo judge, so any local number produced by them before
   the fix is one judge behind. `work/sweep_final.json` (12:44) and its 13:01 verification
   predate the fix. The repo judge is strictly more permissive (it only adds the 1-bit shift
   fold), so a function recorded as matching under the shadowed judge still matches and 2.06's
   299/299 is not endangered — but a post-fix re-run of 2.06 is not on disk.
6. **2.00–2.05 are not measured here.** Their "100%" comes from the upstream table in
   `ags2_decomp/STATUS.md`, which is a claim, not a sweep result. All their sweep cells are
   written `— (not measured)`.

## 4. Supporting artefacts (all on disk)

| Item | File |
|---|---|
| 2.06 closing sweep | `work/sweep_final.json`; twin `work/sweep_final_verify.json` |
| 2.07 target list | `research/targets_207.json` (from `work/sweep_207_anchored.json`); twin `research/targets_gate_207.json` agrees |
| 2.20 target list | `research/targets_220.json` (from `work/sweep_220.json`); twin `research/targets_gate_220.json` agrees |
| 2.50 target list | `research/targets_gate_250.json` (runner, canonical); `research/targets_250.json` (local, one sweep behind) |
| Hidden-body audit (144 bodies: 64 + 80) | `research/hidden_bodies.md` |
| One-bit shift class (2.20: 0 pure; 2.50: 1 pure + 10 mixed) | `research/shift1_class.json` |
| Missing builds (11 recovered, 2.13 absent, 811 items swept = 340 + 471) | `research/missing_builds.md`; `recovered/`; `/workspace/dl/missing2/` |
| Toolchain (DJGPP 2.8.1, DOSBox-Staging 0.83.1, run2.exe) | release `toolchain-djgpp281`; sha256 in `toolchain/SHA256SUMS` |
| Known failure catalogue (48 entries) | `TRAPS.md` |
