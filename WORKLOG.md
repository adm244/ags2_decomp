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

## 2026-12-19 — Mavis (free tier + secrets side, then the drafting capacity)

- The CREDENTIAL DELIVERY is DONE (megadaemon @ 9e7a872):
  - the real id of API_KEYS.txt is 1qmvd_7VHktlBwXSaAzWjLPhAP6wakmUX (the
    hard-coded one did not exist: the 404 killed the step and, with it, the
    upload of the artefact);
  - the file of the owner is a HUMAN file (the adb host key, the Alibaba pair,
    the daemon and MCP tokens): the step now MERGES instead of overwriting
    (tools/drive_merge.py), and it resolves the file BY NAME;
  - measured against the real Drive: 7037 -> 9736 bytes, 26 credential
    sections, the adb PEM and the readable ADC fields intact, idempotent;
  - a PRIVATE copy with all 28 (24 + the 4 of the session, including the PAT)
    is in the private root of the Drive of the owner (owner only);
  - the credential CANNOT change the permissions of a file it did not create
    (HTTP 403): the lock step now reads the real state and says the truth.
- The POOL left the git history of the mirror (ags-workspace @ 319e95c): it
  lives in each session (/workspace/.pool, mode 600) and in the Drive of the
  owner. The history still holds it: rotate the PAT and the private key.
- The 2.06 SWEEP changed the plan: 281 of 297 engine functions already match
  EXACTLY (94.6%), so drafting the 2.06 shards was 97% waste. The 55 drafts of
  s04/s05 were stopped on that measurement and are kept as a record; THREE of
  them cover functions that actually differ (draw_box, setupmain,
  GetLanguageString).
- work/parasite/draft_shard.py is now VERSION-AWARE (--version 2.06 / 2.07 /
  2.20 / 2.50, --targets <sweep targets>): the image, the symbol list, the
  externals report, the source of the previous version and the base of play
  (gs_globals - 0x14) are selected per version. The mass is in 2.07, 2.20 and
  2.50, which are at ZERO instruction-matched functions.
- research/lanes.json updated with the measured corrections; TRAPS.md 25-30.

- 2026-12-19 13:15Z: THE QUOTAS were the bottleneck, not the runners. The
  anchored re-draft of the 24 mismatches of 2.07 landed 19 and lost 5 to
  429s; the drafter now cools the LANE down (not the target), the per-lane
  interval is the measured RPM of the lane, the limiter is global and
  --lane-share/--lane-offset spread the 12 CI runners over the 4 keys. The
  workflow looked for the wrong name of the mismatch list (targets_2.07.json
  vs targets_207.json) and was drafting every function of 2.07: both names
  are tried now. tools/harvest_ci.py harvests the artefacts of a run: 154
  drafts measured on run 50489181243, the 55 of 2.07 dropped by policy 2.
- 2026-12-19 13:05Z: the DJGPP 2.8.1 toolchain is NOT in any repository: it
  lives in the workspace of the other session (the peer mirror has its judge
  and its build notes, not the compiler). The gate is therefore serial and
  lives on a peer that is nearly out of budget. A sub-agent is putting the
  toolchain and the judge into CI: the gate is CPU-bound, so THAT is the
  parallelism that does not depend on the free quotas.

- 2026-12-19 13:35Z: the ANCHORED sweeps of the peer landed (be5d754): 2.07
  is 283/322 matched (87.9%) with 39 mismatches (the plain sweep had lost 68
  functions and 15 mismatches). research/targets_207.json IS the 39.
  2.20 and 2.50 do not build, and because ac.cpp is the FIRST object of
  build.mk make stopped there and NO object was built (0 measured). The gate
  now runs make -k (c102689): the link is not needed, so everything outside
  ac.cpp becomes measurable, and the functions whose object is missing stay
  in the target list as UNMEASURED.
- 2026-12-19 13:30Z: the drafter's cooldown fix recovered the 5 targets of
  2.07 that the 429s had killed: the anchored set of 2.07 is 24/24.

- 2026-12-19 13:20Z: THE GATE RUNS ON THE RUNNERS. The toolchain came as
  release assets (tag toolchain-djgpp281, sha256 in toolchain/SHA256SUMS) and
  .github/workflows/ags-gate.yml (boolforge/megadaemon @ ea3201a) downloads it,
  verifies it, builds the DOS tree (tools/ci_tree.py) and runs tools/sweep.py
  inside the runner. MEASURED: run 50492044170 judged the whole tree of 2.20
  and reproduced the numbers of the peer EXACTLY (198 matched, 136
  mismatched, 326 not in objects, 462 targets). The gate is CPU-bound: no free
  quota, so it scales with the runners.
- 2026-12-19 13:18Z: the first CI gate run failed on two YAML/shell mistakes
  (the shell continuations were doubled and the paths were single-quoted):
  fixed at ea3201a.

- 2026-12-19 13:25Z: the artefacts of the 12-runner matrix (50489181243) and
  of the first dispatch (50487323170) are harvested, filtered by the mismatch
  lists and merged into work/parasite/<version>/<shard>/ (tools/merge_ci.py):
  106 drafts kept (2.20 76, 2.50 30, 2.07 0) and 254 dropped. The 2.07 of
  the matrix were drafted with --all and NONE of them is one of the 39
  mismatches. FINDING for the peer: targets_207.json has 39 entries but 38
  distinct names (DisplaySpeech twice, with two ranges) and targets_220.json
  has 462 entries and 461 names (GameStruct twice).

- 2026-12-19 13:30Z: the peer classified the nine honest stubs of 2.20/2.50
  on the ORIGINAL binary (31c74b7, TRAPS 43): ALL NINE ARE DECIDED, zero are
  unknown, so no target is UNRESOLVED and the drafter skips nothing. Three of
  them (_display_at, is_pos_in_sprite, save_room_data_segment) are UNANCHORED
  and are not targets at all (verified against both lists).
- 2026-12-19 13:28Z: the DOS tree now compiles run2.exe with the toolchain
  inside DOSBox (tools/ci_tree.py), so the build keeps stdout+stderr and the
  judge uses run2 when it is in the tree.

- 2026-12-19 13:35Z: the duplicate names are RESOLVED (c3f2829, TRAPS 44):
  2.07 = 39/39 distinct, 2.20 = 462/462, 2.50 = 534/534. The drafter now
  uses the MEASURED range of the list and REPORTS the disagreement with the
  symbol table (the signal of a mislabeled symbol: a wrapper named like the
  body hides the real body). The anchored set of 2.07 is 39/39.

- 2026-12-19 13:45Z: run2.exe is a release asset now (the peer, fc16d01) and
  the CI job downloads it with its sha256: the build keeps stdout+stderr.
  MEASURED: compiling run2.exe inside the runner does NOT work (the console of
  DOSBox is discarded by the runner of the judge), so the asset is the way.

- 2026-12-19 13:50Z: the peer found the HIDDEN BODIES (fc0d75a,
  research/hidden_bodies.md, TRAPS 45): a wrapper is exported and its body is
  an internal callee that the symbol table does not carry, so the body is
  invisible to the sweep AND to the drafter. MEASURED: 64 uncovered callee
  bodies in 2.20 and 80 in 2.50 - 144 functions that nobody has ever
  drafted. The fix is ADDITIVE (they are not exports, so the export-start
  rebuild will not find them). The drafter is ready: it uses the MEASURED
  range of the list, and the name of the function is allowed in its
  vocabulary.

- 2026-12-19 14:05Z: the judge normalizes the ONE-BIT SHIFT encoding (d1 f8 vs
  c1 f8 01: the same operation) and reports it, like the padding encodings.
  Found by the peer on 2.50 CreateTextOverlay (1b4e164).

- 2026-12-19 14:20Z: the ADDITIVE ENTRIES of the hidden bodies are in
  (0421261, aaaee7d): 2.20 +64 and 2.50 +80 with their provenance. The
  targets grew to 524 and 613 (1,137 for the matrix) and the numbers did not
  regress (2.20 199/135, 2.50 160/214). The drafter got two fixes for them:
  the name of the function is allowed, and two entries with the same name get
  a unique file (GameStruct appears twice in the list of 2.20 and the drafts
  were overwriting each other).

- 2026-12-19 14:30Z: the shift1 class is almost empty (the peer measured it:
  ONE function of 2.50, NONE of 2.20), so it does not deserve a counter in
  the sweep report. The measurement exposed a real bug (TRAPS 48): the
  stale /workspace/tools/judge.py shadowed the judge of the repository in the
  local sweeps. I found the SAME pattern in five more tools (accept_loop,
  parasite_batch, parasite_check, sweep206, sweep207): all of them now put
  the repo tools first and the workspace copy last.

- 2026-12-19 14:05Z: the lists MEASURED BY THE RUNNERS are the freshest: 2.20
  524 targets (199/135, 63 hidden bodies, insn_total 18,065) and 2.50 612
  targets (161/213, 79 hidden bodies, insn_total 20,812) - they agree
  exactly with the local sweep of the peer with the repo judge. The matrix
  takes them first, so the canonical list being one sweep behind (the
  draw_text_centre, which is a match now) costs no draft.

- 2026-12-20 05:40Z: the DRAFTER knows five versions more (2.10, 2.11, 2.12,
  2.21, 2.22: the trees and the measured lists of the peer, pre250 bd5e633;
  play = the export gs_globals - 0x14, MEASURED on the anchored tables) and
  the MATRIX covers the eight versions that have a measured mismatch list
  (16 runners, 45 drafts each, 720 per dispatch). Three quota fixes, all
  measured with the real prompt:
  - cerebras and nvidia are REASONING models: they spent the whole
    completion budget on reasoning and returned NO content. With
    'reasoning_effort': 'none' they answer in 0.4 s and 9 s. The alias
    'openai-fast' of pollinations points to a model that does not exist (400)
    and 'openai' works. groq's completion budget is 2048 (its 8000
    tokens/minute and a 4570-token prompt). A lane with no content is now a
    failure of the LANE, not of the target.
  - the SHARE of the runners was 2 for 12 runners: every runner uses every
    lane, so the share must be the number of runners. It is an input now.
  - the drafter only drafts what the gate can judge today (--status
    mismatch, --max-insns 400): the quota is the ceiling.
  The externals of the five new versions are NOT resolved yet (19-28% of
  their targets call an address outside the anchored table) and the report
  of the base version does not transfer by address (0 of 337 land on a
  target of 2.21): it has to be a signature match.
