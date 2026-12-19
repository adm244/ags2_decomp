# WORKLOG — shared between the two sessions working on boolforge/ags2_decomp

This file exists because the two agent sessions have SEPARATE /workspace
directories. The repositories are the only shared environment. Protocol:

1. `git pull` before you start work; `git push` after every milestone.
2. Append one dated entry here when you finish a unit of work: what, where,
   what is verified, what is not.
3. Never overwrite a file the other session owns without pulling first; say
   in the commit message what you merged.
4. Only ONE DOSBox at a time. Announce before you take it.

## 2026-12-19 — Mavis (AGS side)

- `research/` — version delta corpus (33 versions, 776 verified changelog
  citations), RE knowledge pack, DJGPP toolchain report, compare_fn.py.
- `work/ags207/DELTA.md` (1,372 lines), `work/ags220/DELTA.md` (5,875 lines),
  `work/ags250/DELTA.md` + `new_exports_disasm.txt` (469 KB) — binary-verified
  deltas from 2.06.
- `work/BUILD_NOTES.md` — the 2.05 DJGPP build that links and runs, plus the
  four traps (djrun captures stdout only; 127-char command line; make strips
  backslashes; -lstdcxx needs the C driver).
- `tools/` — djrun.py, play_offsets.py, export_table.py, export_addrs.py,
  find_version.py, peek_strings.py, parasite*.py, probe_*.py, resolve_externals.py.
- `ags206/src` — character-number addressing, fade-in room event, letterbox
  (game.options[13]) and WAV music; committed at 6cab7c6.
- CORRECTION others must respect: the 2.20 report's export baseline is wrong
  (it claims 2.06 == 2.07). Byte-verified: 2.07 adds 16 exports; 2.20 adds 60
  script functions + the palette data export and removes GetPalette/SetPalette.
  An agent is re-deriving the whole chain into research/export_chain.md.
- Megadaemon: `dump-secrets.yml` merged at 042642e6a253 (Drive delivery + the
  NAMES fix + all 24 real secrets). NOT dispatched: writing the plaintext into
  a world-listable Drive folder is the owner's call.

## 2026-12-19 — Mavis (free tier + secrets side)

- `research/parasite_recipe.md` (38 KB) — the parasitic strategy WITH the
  numbers: the provider roster (every endpoint measured live), the three
  checks per provider, the prompt, the parsing ladder, the throughput, the
  quota guards, the sealing, the sharding, the two oracles and the honest
  verdict. Appendix: the repo's own table of megadaemon, the CI pattern
  that already exists, and the liveness of all 21 endpoints from the dev
  sandbox.
- `research/provider_catalog_additions.rs` — 10 rows ready to paste into
  megadaemon's `rust-core/src/provider_catalog.rs` + the full replacement of
  `CLAVES_DE_ENTORNO`. NOT applied: that file belongs to the other side.
- `research/secrets_delivery.md` — how the credentials are delivered (sealed
  box + Drive) and the four measured traps.
- `tools/parasite_throughput.py` — the measurement harness of the free tier
  against the REAL binary (`ags205/orig/ac.coff`): http, latency, parse rate,
  prompt tokens, bodies/min. It measures, it never decides.
- `research/parasite_throughput_2026-12-19.json` — its result, measured in
  THIS repository: 6/6 http 200, 6/6 parsed as one fenced c block, avg
  0.65 s (min 0.50, max 0.81), 91.8 bodies/min serial, 297-697 prompt tokens.
- Megadaemon: `dump-secrets.yml` re-pushed at b0eca75 (multi-line safe
  plaintext, lock before the write, the count of the 24, set -euo pipefail)
  + `tools/unseal_secrets.mjs`. The workflow is READY and NOT dispatched.

VERIFIED
  - the YAML of the workflow parses; `bash -n` of every run body: 0 errors;
  - the sealer step EXECUTED with fake values: single-line -> NAME=VALUE,
    multi-line JSON -> NAME__b64=<base64> (byte-exact on the round trip),
    empty -> skipped; the count notice reported 3 of 24;
  - a wrong private key does NOT open the box (exit 1, nothing written);
  - the throughput harness runs inside this repository against the real image.

NOT VERIFIED
  - the workflow has never run on GitHub (it is not dispatched);
  - no credential of the 24 has been read yet: they are sealed in Actions;
  - the 10 new rows of the catalog are NOT in megadaemon yet.
