# AGS 2.x DECOMPILATION — AUTHORITATIVE STATUS (2026-12-19)

## Executive summary (10 lines)
1. Family covered: 30 AGS 2.x versions (2.00–2.72), all 30 binaries collected by the owner's Drive folder `ags-engines` (30 dirs, 45 executables).
2. Fully decompiled (inherited upstream baseline, IM 100% per repo `STATUS.md`): **6** versions — 2.00, 2.01, 2.02, 2.03, 2.04, 2.05. Not re-measured this session.
3. Partially decompiled: **2** — 2.06 (281/297 engine functions instruction-matched, 94.61%) and 2.07 (230/254 matched, 90.55%).
4. With a scaffolded tree but ZERO instruction-matched functions: **2** — 2.20 and 2.50.
5. With binaries but no source tree and nothing measured: **20** versions (2.10–2.72).
6. Builds: 2.05 and 2.06 build under DJGPP 2.8.1/DOSBox (measured, ~35–45 s per ac.cpp compile). 2.20 does NOT build (SCOM3/AGSScript layer not reconstructed). 2.07 and 2.50: build not verified.
7. Sweep numbers below are MEASURED on disk: 2.06 from `work/sweep_baseline.json` (12:09), 2.07 from `work/sweep_207.json` (12:28, in flight, uncertified).
8. 2.06 instruction coverage: 21,649 / 26,332 instructions inside matched functions (82.22%); 16 engine mismatches + 317 symbols with no object counterpart (djgpp/allegro runtime).
9. 2.07: 230 matched, 24 mismatch, 39 not-in-objects; 13,176/15,451 instructions (85.28%).
10. Nothing in this table was invented: absent numbers are written `— (not measured)`.

## Per-version table (2.x family)

Columns: bin = binaries present under `/workspace/bin`; tree = source tree in the fork; build = verified build; fn found = engine functions found in the built objects; matched / mismatch / not-in-obj = functions instruction-matched, mismatching, and named symbols with no compiled counterpart. `—` = NOT MEASURED / absent.

| Version | bin | tree | build | fn found | matched | mismatch | not in obj | source of numbers |
|---|---|---|---|---|---|---|---|---|
| 2.00 | yes | ags200 | yes (upstream) | — | 100% | 0 | — | upstream repo STATUS.md |
| 2.01 | yes | ags201 | yes (upstream) | — | 100% | 0 | — | upstream repo STATUS.md |
| 2.02 | yes | ags202 | yes (upstream) | — | 100% | 0 | — | upstream repo STATUS.md |
| 2.03 | yes | ags203 | yes (upstream) | — | 100% | 0 | — | upstream repo STATUS.md |
| 2.04 | yes | ags204 | yes (upstream) | — | 100% | 0 | — | upstream repo STATUS.md |
| 2.05 | yes | ags205 | yes (measured 2026-12-19) | 614 symbols | 100% | 0 | — | upstream repo STATUS.md |
| 2.06 | yes | ags206 | YES (measured) | 297 | **281** | 16 | 317 (of 614) | work/sweep_baseline.json |
| 2.07 | yes | ags207 | not verified | 254 | **230** | 24 | 39 | work/sweep_207.json (in flight) |
| 2.10 | yes | — | — | — | — | — | — | — |
| 2.11 | yes | — | — | — | — | — | — | — |
| 2.12 | yes | — | — | — | — | — | — | — |
| 2.14 | yes | — | — | — | — | — | — | — |
| 2.15 | yes | — | — | — | — | — | — | — |
| 2.20 | yes | ags220 | NO (SCOM3 missing) | — | 0 | — | — | HANDOFF.md |
| 2.21 | yes | — | — | — | — | — | — | — |
| 2.22 | yes | — | — | — | — | — | — | — |
| 2.30 | yes | — | — | — | — | — | — | — |
| 2.31 | yes | — | — | — | — | — | — | — |
| 2.40 | yes | — | — | — | — | — | — | — |
| 2.50 | yes | ags250 | not verified | — | 0 | — | — | HANDOFF.md |
| 2.51 | yes | — | — | — | — | — | — | — |
| 2.52 | yes | — | — | — | — | — | — | — |
| 2.54 | yes | — | — | — | — | — | — | — |
| 2.55 | yes | — | — | — | — | — | — | — |
| 2.56 | yes | — | — | — | — | — | — | — |
| 2.61 | yes | — | — | — | — | — | — | — |
| 2.62 | yes | — | — | — | — | — | — | — |
| 2.70 | yes | — | — | — | — | — | — | — |
| 2.71 | yes | — | — | — | — | — | — | — |
| 2.72 | yes | — | — | — | — | — | — | — |

## What is measured and where
- `work/sweep_baseline.json` + `work/sweep_baseline.tsv` (2.06, 2026-12-19 12:09:15): total 614 symbols, 281 match, 16 mismatch, 317 not_in_objects, engine_functions 297, insn_matched 21,649 / 26,332.
- `work/sweep_207.json` + `.tsv` (2.07, 2026-12-19 12:28:07): total 293 names, 230 match, 24 mismatch, 39 not_in_objects, engine_functions 254, insn_matched 13,176 / 15,451. Marked in-flight by HANDOFF.md: not certified.
- `research/targets_206.json`: the 16 mismatching 2.06 functions (engine_functions 297, matched 281, mismatched 16).
- `research/version_inventory.md`: 30 version dirs / 45 executables in `bin`, 25 DOS builds unpacked to COFF, 11 UPX-unpacked Windows builds, 8 archives in `dl/`.
- `research/export_chain.md` + `export_chain.json`: registration chain 2.05→2.06→2.07→2.20→2.50, 669 exports, byte-validated names.
- `work/SWEEP_2.06.md`: narrative of the 2.06 sweep (297 found, 281 matched, 16 listed with first diff).
- `work/BUILD_NOTES.md`: measured build environment for 2.05/2.06 (DJGPP 2.8.1, Allegro 3.1, DOSBox).
- `research/version_deltas.md`, `research/re_knowledge_pack.md`, `research/toolchain_report.md`.

## Explicitly NOT measured
- No per-function sweep exists for 2.20 or 2.50 (trees only, 0 matched).
- No source tree and no numbers for the 20 versions listed with `—`.
- 2.00–2.05 are quoted from the upstream repo STATUS table; they were not re-run here.
- 2.07 and 2.50 build status was not verified this session.

## Reproduce
`python3 tools/sweep206.py` (2.06) and `python3 tools/sweep207.py` (2.07) write the JSON/TSV above. `tools/judge.py` is the normalization/extraction engine both use.
