# research/ — measured reference material

Everything here is derived by running the committed tools against the shipped
engine images. No guesswork: each claim points at a script that regenerates it.

## Start here

| If you need... | Read |
|---|---|
| per-version status (what matches, what is blocked) | `../STATUS_MEASURED.md`, `version_inventory.md` |
| known failures and their measured proof | `../TRAPS.md` |
| script-export names and addresses across versions | `export_chain.md` (`export_chain.json`, `gen_export_chain.py`) |
| what changed engine-side between versions | `version_deltas.md` (`build_version_deltas.py`) |
| hidden callee bodies recovered from the audit | `hidden_bodies.md` (`audit_hidden.py`, `resolve_hidden.py`, `build_final.py`, `gen_md.py`) |
| engine builds still missing from the archive | `missing_builds.md` |
| the toolchain that reproduces the originals | `toolchain_report.md` |
| a concentrated digest of the re-notes | `re_knowledge_pack.md` |
| the parasite (LLM drafting) recipe | `parasite_recipe.md`, `parasite_throughput_2026-12-19.json` |
| resolved 2.06 room-event question | `resolved_room_event.md` |
| shift-1 mismatch classes for 2.20 / 2.50 | `shift1_class.json` |
| claim/lane coordination files | `claims/`, `shards.json`, `lanes.json`, `work_queue.json` |

## Per-version target lists

`targets_206.json`, `targets_207.json`, `targets_220.json`, `targets_250.json`
and `targets_gate_*.json` hold the symbol targets per version. The gate itself
is `../tools/judge.py` (with `../tools/sweep.py` / `sweep206.py` / `sweep207.py`
driving full-tree runs).

## Generators

`_gen/` holds the fragment/struct inventory generators; `spec/` the spec
generators; `diff_outputs/` saved instruction-diff samples; `tmp/` is scratch
and is not committed.

## Method note

Every table was produced against the COFF images under `<version>/orig/`. The
image is extracted and normalised with `../tools/djp_unpack.py`,
`extract_coff.py` and `fix_coff.py`; identity is recovered with
`symtransfer.py` / `resolve_externals.py` and verified function-by-function by
`judge.py`.
