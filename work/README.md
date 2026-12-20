# work/ — per-version measurements and run reports

Measured outputs of the gate and of the symbol-transfer pipeline. Raw
disassembly dumps, build trees, caches and logs stay out of the repository.

## Reports (read these first)

| File | What it measures |
|---|---|
| `SWEEP_2.06.md` | full-tree 2.06 match sweep, method and numbers |
| `SWEEP_2.07.md` | full-tree 2.07 match sweep |
| `ACCEPT_LOOP_2.06.md` | the accept loop that turns a sweep into accepted bodies |
| `JUDGE_REPORT.md` | how the judge normalises and compares |
| `RESOLVE_EXTERNALS_REPORT.md` | external-name resolution against the 2.05 ground truth |
| `CLOUD_SWEEP_REPORT.md` | running the sweep on GitHub Actions (toolchain pinning, sha256) |
| `BUILD_NOTES.md` | how the per-version build trees are assembled |
| `ags207/DELTA.md`, `ags220/DELTA.md`, `ags250/DELTA.md` | engine deltas vs the previous version |
| `ags220/part*.md`, `ags250/parts/*.md` | long-form bodies behind the deltas |
| `symtransfer_ext/SUMMARY.md` | verified symbol transfer 2.07 / 2.20 / 2.50: method and checks |

## Sweep verdicts

`sweep_baseline.{json,tsv}`, `sweep_207*.{json,tsv}`, `sweep_220.{json,tsv}`,
`sweep_250.{json,tsv}`, `sweep_final*.{json,tsv}` — one row per target symbol
with the judge verdict. `*.tsv` is the compact form.

## Harness and helpers

* `symtransfer_ext/` — `build_stream.py` (resynchronised disassembly), `xfer.py`
  (transfer + provenance), `finalize.py`, `verify_final.py`, `make_summary.py`.
* `sim/` — the CI workflow replication harness (setup, full-tree run, verify).
* `nolib/` — sweep variant proving the dependency archives are not needed.
* `parasite/` — parasite (LLM drafting) shards, drafts and `results.json`.
* `ags-sweep.template.yml` + `gen_workflow.py` — CI workflow template and its
  composer.
* `validate_externals.py`, `boundary207.py`, `align.py` and the `strrefs*.py`,
  `diag207.py`, `identify.py`, `findmatch.py`, `proto*.py` probes were the
  measurement scripts behind the reports above.

## Not committed on purpose

Logs (`*.log`), object files, per-run `accept_run*.log`, `val/` report
dumps, `resolve_cache/`, `scitech_extract/`, `sym/` and the per-version
build trees are regenerable scratch.
