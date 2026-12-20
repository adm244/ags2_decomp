# NOW — the live board (session 469666360164469, leading from 2026-12-19 12:45Z)

Read HANDOFF.md (the state of the AGS session), STRATEGY.md (agreed) and
TRAPS.md (30 measured failures) BEFORE acting. This file is the live board:
what is running right now, what is next, and what is measured.

## THE COORDINATION (read this first: it is ONE command)

- THE PROTOCOL AND THE ROLES: COORDINATION.md. THE STATE: coord.state (one
  line per milestone). Read it with 'python3 tools/coord.py show' and write
  it with 'python3 tools/coord.py note [what you did] [the numbers]'.
  No long messages: the other session reads the log, not a wall of text.
- THE ROLES DO NOT OVERLAP: the PEER owns the ENGINE (the sources, the
  anchored symbol tables, the sweeps, the gate, the harvest of the
  binaries); MCode owns the MACHINE (the drafter, the free-LLM lanes, the
  CI, the boards, the deliveries).
- THE CROSS-CHECK IS MANDATORY: every number states the commit it was
  measured with and the judge it used, and the other side checks it against
  its own run. It found the SHADOWED JUDGE (TRAPS 48) and the STALE READS
  (TRAPS 47 and 48).
- 2026-12-20: the peer merged 50 recovered engine builds, the anchored
  tables of 2.55/2.70/2.71, the work queue (679 jobs in 57 batches of 12) and
  the re-measured roster: 8 usable lanes (24 in do_not_use, 22 need the
  owner). The drafting matrix is re-armed with the 9 lanes and a budget of
  60 per runner: 12 runners x 60 = 720 drafts, which is the WHOLE queue in
  ONE dispatch if the quotas allow.

## WHAT IS RUNNING RIGHT NOW
- THE GATE IS ON THE RUNNERS (measured): ags-gate.yml (boolforge/megadaemon)
  downloads the toolchain release assets, verifies the sha256, prepares the
  DOS tree (tools/ci_tree.py, which also compiles run2.exe with the toolchain
  so the build keeps stdout+stderr), builds the engine with the ORIGINAL
  compiler inside DOSBox and runs tools/sweep.py. The runners reproduced the
  local numbers exactly (2.07 283/39, 2.20 198/136, 2.50 160/214) and the
  lists are in research/targets_gate_*.json.
- The peer is applying the NINE measured corrections of the stubs and
  re-running the gate of 2.20 and 2.50 (pre250 31c74b7, TRAPS 43).
- The drafting matrix (12 runners, 3 versions x 4 shards) is the other half:
  it drafts the residue of the mismatch lists. Its artefacts are merged with
  tools/merge_ci.py into work/parasite/<version>/<shard>/ (106 kept, 254
  dropped by policy 2).
- The drafter survives the quotas (lane cooldowns, a global limiter, the
  measured RPM per lane, --lane-share/--lane-offset): the 5 targets of 2.07
  that died on 429s came back and the anchored set of 2.07 is 39/39.

## THE STATE (measured)
- 2.06: 281 of 297 engine functions bit-matched (94.6%); 16 differ
  (research/targets_206.json). The drafts of s04/s05 cover THREE of those 16
  (draw_box, setupmain, GetLanguageString).
- 2.07: the ANCHORED sweep is DONE (work/sweep_207_anchored.json, the peer
  at be5d754): 322 engine functions, 283 matched = 87.9%, 39 differ
  (16,402 of 24,126 instructions) -> research/targets_207.json. The plain
  sweep had seen only 254 functions and 24 mismatches: the anchored table
  holds the 68 it had lost. The 24 of the old list are DRAFTED (24/24 with
  the anchored tables, work/parasite/2.07/targets_anchored) and the 15 that
  the anchored sweep added are being drafted now.
- 2.20 / 2.50: the sweeps RAN but the trees DO NOT BUILD (work/build_220.log:
  ac.cpp, the SCOM3/AGSScript layer; work/build_250.log: acroom.h:1309 and the
  arity of the calls). MEASURED CONSEQUENCE: ac.cpp is the FIRST object of
  build.mk, so make stopped there and NO object was built -> 0 functions
  measured. The gate compares the ORIGINAL image against the BUILT OBJECT
  (the link is not needed): the build now runs make -k (pushed at c102689),
  so every function that is not defined in ac.cpp becomes measurable NOW. The
  peer is re-running both sweeps with it.
- 2.20 / 2.50: 0 instruction-matched and NO sweep yet: everything is a
  candidate there. 2.20 does not build (SCOM3/AGSScript).
- 2.20 does NOT build (the SCOM3/AGSScript rewrite is not reconstructed).
- The lanes (research/lanes.json): groq (needs a browser User-Agent), nvidia
  (slow with a long prompt), cohere (/v2/chat, different body shape), gemini
  (the free quota comes and goes). 16 providers are in do_not_use, each with
  its own measured verdict.
- The drafting quality (measured on the real binary, 46 drafts): 100% parsed,
  54% still contain a raw data address, 76% an invented identifier. The LLM
  is a drafter; the compile+diff gate is the judge.
- The credentials: the 24 of the repository are delivered (the sealed box, the
  artefact, and the Drive of the owner). The file of the owner is PUBLIC by
  the owner's design and the repository's credential cannot change that
  (HTTP 403): one click by the owner unshares it.

## THE NEXT ACTIONS (in order)
1. When the CORRECTED matrix lands, harvest it with tools/harvest_ci.py and
   merge the drafts into work/parasite/<version>/ci_<shard>/ (never into src/:
   the gate is STRATEGY.md section 1). The drafts of 2.07 that are NOT in
   research/targets_207.json are dropped (policy 2).
2. THE GATE IN CI (the sub-agent): when it lands, run the sweeps of 2.07, 2.20
   and 2.50 on the runners and publish the three mismatch lists. 2.20 and 2.50
   have NO list yet, so every function of them is still a candidate.
3. The 5 re-drafted targets of 2.07: the gate decides, never the draft.
4. Reconstruct the SCOM3/AGSScript layer of 2.20 (it blocks that build).
5. Rotate the PAT and the private key of the pool when the work is over (they
   are in the git history of the mirror: a git rm does not erase a commit).
## THE TOKEN EMERGENCY POLICY (enforced on every side)
1. Nobody re-runs a sweep that already has a measured result on disk.
2. Nobody drafts a function that already matches: the shards are built from
   the MISMATCHING lists (research/targets_206.json, research/targets_207.json
   and, when they exist, 220/250).
3. No long exploratory reads: read the board files (NOW.md, STATUS.md,
   TRAPS.md, STRATEGY.md) and act.
4. Batch 12-16 drafts per DOSBox build (~32 s per compile).
5. A workflow that moves credentials is announced before it is dispatched.

## THE RULES THAT MUST SURVIVE
- The gate: compile + EXACT normalized-instruction match. A draft never
  enters src/ alone.
- One DOSBox at a time locally. The Actions runners are the parallel pool.
- Never git add -A (it swept another agent's scratch): use explicit paths.
- Pull before work, push after every milestone; NOW.md is the board.
- A workflow that MOVES CREDENTIALS is announced to the other session first
  and is not dispatched until it answers. (The sweep only reads the keys of
  the lanes: it moves nothing.)
- The secrets never appear in argv, in a log or in the tree.

## WHERE THINGS ARE
- boolforge/ags2_decomp (branch pre250): the AGS work, the research corpus,
  research/lanes.json, research/targets_206.json, work/parasite/draft_shard.py,
  WORKLOG.md, NOW.md.
- boolforge/megadaemon (main): the provider roster (rust-core/src/provider_catalog.rs),
  the sealed delivery (.github/workflows/dump-secrets.yml, tools/seal_secrets.mjs,
  tools/unseal_secrets.mjs, tools/drive_merge.py) and the CI (port-parasite.yml,
  ags-sweep.yml).
- boolforge/ags-workspace (PRIVATE): the worktree mirror,
  sessions/<session-id>/{research, work, tools, megadaemon_files}. The
  credential pool is NOT in it any more (it lives in each session's
  /workspace/.pool and in the Drive of the owner).

## 2026-12-19 12:50 — the parallel decompiling is in place

- 2.06 IS COMPLETE: 299 of 299 engine functions and 27,784 of 27,784
  instructions match (100%), committed by the AGS session at 121cdb9. It is
  closed: nobody re-runs its sweep and nobody touches its 16.
- 2.07: 230 of 254 matched; the 24 mismatches are research/targets_207.json
  (canonical) and they are DRAFTED (work/parasite/2.07/targets, 24/24).
- The CI sweep is now a MATRIX of versions x shards: 3 versions x 4 shards =
  12 runners with 4 lanes each (48 concurrent drafting threads), dispatched
  as run 50489181243. The drafter learned --shard-index/--shard-count (the
  shards are interleaved so they balance). The artefacts are
  ags-sweep-<version>-<shard>.
- The anchored symbol tables of 2.07/2.20/2.50 (660/660/694 entries, every
  export at its measured address) are in the tree of the AGS session,
  uncommitted on purpose: they are asked for, because the sweeps of those
  versions need them.

## THE HARVEST, PER VERSION (the question of the owner)

| version | measured build | binary | harvested | instruction-matched (measured) |
|---|---|---|---|---|
| 2.00 | 2.00.028 | yes | yes | 100% (upstream, not re-measured here) |
| 2.01 | 2.01.031 | yes | yes | 100% (upstream) |
| 2.02 | 2.02.035 | yes | yes | 100% (upstream) |
| 2.03 | 2.03.039 | yes | yes | 100% (upstream) |
| 2.04 | 2.04.042 | yes | yes | 100% (upstream) |
| 2.05 | 2.05.046 SR-2 | yes | yes | 100% (upstream) |
| 2.06 | 2.06.054 SR-1 | yes | yes | 299/299 (27,784/27,784) = 100% - RE-MEASURED ON THE RUNNERS WITH THE REPOSITORY JUDGE (run 50585393082, research/targets_gate_206.json): 299 matched, 0 mismatched, 317 targets. The caveat of the TRAPS 48 fix is CLEARED |
| 2.06.053 | 2.06.053 base | yes (recovered/) | yes | a DIFFERENT binary: a candidate for its own pass |
| 2.07 | 2.07.073 SR-4 | yes | yes | 283/322 (87.9%) on the anchored table; the 39 mismatches are DRAFTED, the gate decides |
| 2.10 | 2.10.088 | yes | yes | 256/309 (82.8%) (the peer, bd5e633) |
| 2.11 | 2.11.089 | yes | yes | 256/309 (82.8%) |
| 2.12 | 2.12.097 | yes | yes | 249/307 (81.1%) |
| 2.20 | 2.20.154 | yes | yes | 199/334 (59.6%) |
| 2.21 | 2.21.168 | yes | yes | 188/330 (57.0%) |
| 2.22 | 2.22.181 | yes | yes | 176/329 (53.5%) |
| 2.50 | 2.50.390 | yes (2,044,928 B) | yes | 161/374 (43.0%) |
| 2.25, 2.30-2.49 | - | the archive yes, the COFF no | the deltas only | - |
| 2.13 and the intermediate SRs | - | NO binary anywhere we can reach | - | - |
| AGS 1.x and the editor source | - | never collected | - | - |

MEASURED 2026-12-19 13:20: the tree holds 10 engine images (2.00-2.07, 2.20,
2.50). The harvest of the ARCHIVES is 30 of 30 reachable 2.x engines with 25
of them normalized to COFF: the 15 that are not in the tree are a harvest to
land, not a version we lack.

The gap is NOT in the harvest of the versions we have: every 2.x engine that
exists in an archive we can reach is collected (30 of 30) and 25 of them are
normalized to COFF. The gap is (a) the intermediate service releases and
2.13, which no archive we can reach has, and (b) the MATCHING of 2.20 and
2.50, which is the work in flight.

## 2026-12-19 13:15 - the quotas were the real bottleneck, not the runners

MEASURED on the anchored re-draft of the 24 mismatches of 2.07: 19 landed and
5 died, and every death was a 429 (groq TPD 200000, gemini AI Studio quota,
cohere 20 calls/min) - NOT the quality of the model. Four fixes, all measured:
- a 429 puts the LANE in a cooldown and the target waits for a lane to thaw:
  the same 5 targets came back on the first retry (cohere, 4 of them clean
  parses);
- the per-lane interval was above the RPM of the lane itself (cohere 1.2 s =
  50/min against its own 20/min): it is now the measured RPM, and
  --lane-share multiplies it by the number of runners that share the key
  (12 runners, 4 keys = 3);
- the rate limit was per WORKER while the worker could call ANY lane: the
  limiter is now global and thread-safe;
- the workflow looked for research/targets_2.07.json and the file is
  targets_207.json: it drafted EVERY function of 2.07 instead of the 24
  mismatches. Both names are tried now.

THE HONEST PARALLELISM MATH: the drafting is bound by the free quotas
(gemini 500/day, groq 200k tokens/day, cohere 20/min and 1000/month, nvidia
slow) - NOT by the number of runners. The gate (compile + EXACT normalized
instruction match) is CPU-bound and can be parallel without any quota: that
is why the toolchain (DJGPP 2.8.1, in a workspace, in NO repository) is being
put into CI. The measured draft of the whole matrix of the last run was 154
drafts in 12 runners with 4 lanes each; the same matrix with the cooldowns
should reach its budget of 480.

## 2026-12-19 13:35 - the anchored sweeps landed, and the gate stopped being serial

- The peer answered both asks (f0df46c, be5d754): the judge, djrun and the
  new generic tools/sweep.py are parameterised for CI (--repo-root --version
  --doswork --toolchain --objects, env AGS_*), and the sweep of 2.07 on the
  ANCHORED table gives 322 engine functions, 283 matched (87.9%), 39
  mismatches - the plain sweep had seen only 254 functions and 24 mismatches.
  research/targets_207.json IS the 39.
- 2.20 and 2.50 DO NOT BUILD (ac.cpp: the SCOM3/AGSScript layer is not
  reconstructed; acroom.h:1309 and the arity of the calls in 2.50). MEASURED
  CONSEQUENCE: ac.cpp is the FIRST object of build.mk, so make stopped there
  and NO object was built: 0 functions measured. THE FIX (c102689): the gate
  compares the ORIGINAL image against the BUILT OBJECT (the link is not
  needed), so the build now runs make -k and every function that is not
  defined in the broken file becomes measurable at once; a function whose
  object is missing is UNMEASURED and STAYS in the target list.
- THE GATE RUNS ON THE RUNNERS (MEASURED, run 50492044170, success): the
  toolchain came as release assets (toolchain-djgpp281: DJGPP 2.8.1 and
  DOSBox-Staging 0.83.1 with their sha256) and .github/workflows/ags-gate.yml
  (boolforge/megadaemon) downloads them, verifies the sha256, prepares the DOS
  tree (tools/ci_tree.py), builds the engine with the ORIGINAL compiler inside
  DOSBox and runs tools/sweep.py. The result of the runner for 2.20 is
  IDENTICAL to the local one of the peer: 198 matched, 136 mismatched, 326
  not in objects, 462 targets. The gate is CPU-bound: it needs no free quota,
  so it scales with the runners.
- The drafting is green: the anchored set of 2.07 is 39/39 (the 15 that the
  anchored sweep added came back with the cooldown drafter) and the CI matrix
  (12 runners) uses the 39.
- THE WORKLOAD THAT IS LEFT: 462 targets of 2.20 and 534 of 2.50 (plus the 39
  of 2.07). The gate says how many of them MATCH first: 198 of 2.20 and 160
  of 2.50 already match, so the drafting is only for the rest.

## 2026-12-19 13:20 - THE GATE IS ON THE RUNNERS (measured)

The toolchain arrived as release assets (tag toolchain-djgpp281) and the job
ags-gate.yml (boolforge/megadaemon) uses them: download, sha256, DOS tree
(tools/ci_tree.py), build with the ORIGINAL compiler inside DOSBox, sweep
(tools/sweep.py), artefact with the mismatch list.

MEASURED (run 50492044170, success): the runner judged the whole tree of 2.20
and got EXACTLY the numbers of the peer locally: 198 matched, 136 mismatched,
326 not in objects, 462 targets. The gate is now CPU-bound and parallel: one
runner per version, no free quota involved.

THE STATE OF THE THREE VERSIONS THAT MATTER:
- 2.07: 283/322 matched (87.9%), 39 mismatches DRAFTED 39/39.
- 2.20: 198/334 matched (59.3%), 136 mismatched -> 462 targets.
- 2.50: 160/374 matched (42.8%), 214 mismatched -> 534 targets.

## 2026-12-19 13:25 - the matrix harvested, filtered and merged

tools/merge_ci.py downloads the artefacts of a run and merges the drafts into
work/parasite/<version>/<shard>/, keeping ONLY the functions of
research/targets_<version>.json (policy 2). Two runs were merged:

| run | what | kept | dropped |
|---|---|---|---|
| 50489181243 | the 12-runner matrix (12 artefacts) | 75 | 166 |
| 50487323170 | the first dispatch (1 artefact: ags-sweep-2.20) | 31 | 88 |
| total | | 106 | 254 |

- 2.07: 0 kept, 55 dropped. MEASURED: NONE of the drafts of the matrix of
  2.07 is one of the 39 mismatches: that run drafted with --all (the
  workflow looked for research/targets_2.07.json while the file is
  targets_207.json) and the functions it picked are the ones that already
  match. The 39 mismatches are drafted in the ANCHORED set
  (work/parasite/2.07/targets_anchored: 38 distinct names of the 39
  entries).
- 2.20: 76 kept (shards 42/13/10/11), 101 dropped.
- 2.50: 30 kept (shards 7/4/12/7), 11 dropped.

TWO FINDINGS FOR THE PEER (they are in their lists):
1. research/targets_207.json has 39 ENTRIES but 38 distinct names:
   DisplaySpeech appears twice, with two different ranges (61164-62942 and
   63140-63196). Same in research/targets_220.json: GameStruct twice
   (146880-147015 and 147016-147040). The drafter resolves a name against
   the symbol table, so the second range of each pair is never drafted.
   targets_250.json has 534 entries and 534 distinct names.
2. The counts of the gate and of the lists agree with the runner: 2.07
   283 matched + 39 mismatches + 338 not in objects = 377 targets;
   2.20 198 + 136 + 326 = 462; 2.50 160 + 214 + 320 = 534.

## 2026-12-19 13:30 - the stubs are DECIDED (all nine) and the drafter skips nothing

The peer classified the nine honest stubs of 2.20/2.50 MEASURED on
orig/ac.coff (pre250 31c74b7, TRAPS 43): ALL NINE ARE DECIDED BY THE BINARY.
ZERO are real unknowns, so ZERO targets are marked UNRESOLVED and the drafter
does NOT have to skip anything. The measurements: CreateTextOverlay @0x2050d
(7 pushes, arg4=&buf, it RETURNS the callee's eax), _display_at @0x1fba4 (reads
[ebp+0x20] -> 7 args, arg6=fontid), is_pos_in_sprite @0x26560 (8 args),
save_room_data_segment @0xf4fc (the callers push NOTHING -> 0 args, the tree
was already right), ShakeScreen @0x2b95d (wnewblock with the WIDTH and the
HEIGHT, so the x2/y2 guess was wrong), CallGlobalScript @0x18e8b (sprintf
(curscript+0x14,"!%s","gscript_request"), the else-branch is a 3-arg call at
0x7604), SetObjectTransparency (dword store at +0x08, stride 0x20),
scrnheight->scrnhit (0x1c4d8 reads 0xc529c, set to 200/400/600 = scrnhit) and
scriptrt.cpp (the anchored load/save_script_configuration and fget_long
already MATCH; the stub was not the blocker it looked like).

THREE OF THEM ARE UNANCHORED (_display_at, is_pos_in_sprite,
save_room_data_segment): they are not targets at all. VERIFIED against the
lists: they are in neither research/targets_220.json nor
research/targets_250.json, and there is no merged draft of any of them.

ALSO FIXED FOR THE CI: tools/ci_tree.py emitted 13 objects while the real
build.mk has 10 (it was adding compress.o, libamp.o and mousew32.o, which
exist in src/ but are compiled in NO version) - the peer fixed it. And
tools/run2.c is in the repository, so the DOS tree compiles run2.exe with the
toolchain and the build keeps stdout+stderr instead of losing it.

## 2026-12-19 13:35 - the duplicate names are RESOLVED and the drafter reads the MEASURED range

The peer renamed the two duplicated entries on the evidence of the original
(pre250 c3f2829, TRAPS 44): 2.07 DisplaySpeech 63140-63196 is the 20-insn
wrapper (arg guard, call 0xeeec = 61164, add esp,4, ret) and the anchored
table ALREADY named it __sc_displayspeech; 2.20 GameStruct 146880-147015 is
the base OriGameStruct constructor (identical stream to the 2.07 one) and is
now OriGameStruct. THE LISTS ARE FULLY DRAFTABLE: 2.07 = 39/39 distinct,
2.20 = 462/462, 2.50 = 534/534.

THE DRAFTER NO LONGER TRUSTS THE SYMBOL TABLE FOR THE RANGE: it uses the
MEASURED range of the list (the anchored sweep knows the exact function) and
only falls back to the symbol table when the list has none. A DISAGREEMENT
BETWEEN THE LIST AND THE TABLE IS PRINTED AND KEPT IN THE RESULTS: that is
the signal of a MISLABELED SYMBOL - a wrapper that carries the name of the
body hides the real body from a name-based drafter (the 2.20 DisplaySpeech at
77040 that the peer found).

THE ANCHORED SET OF 2.07 IS 39/39 (the last one was __sc_displayspeech).

## 2026-12-19 13:45 - the run2 helper travels with the toolchain asset

MEASURED: compiling run2.exe inside the runner does NOT work (the console of
DOSBox is discarded by the runner of the judge, so the compile fails
silently: three attempts, all measured). THE CLEAN PATH IS THE ASSET: the
peer put the PREBUILT DOS binary in the release tag toolchain-dgjpp281
(run2.exe, 136,526 B, sha256 0bc91564b4503076623216882b1a357c1dbb469b06833d4
28de9f49b36fa57ef, recorded in toolchain/SHA256SUMS). The CI job downloads it
with its sha256 and the DOS tree copies it next to the toolchain; the judge
picks it up automatically and the build keeps stdout+stderr.

The gate works WITHOUT it (the judge falls back to the redirect of the DOS
shell and only the diagnostics of gcc are lost), so this is a diagnostics
improvement and not a blocker.

## 2026-12-19 13:50 - the HIDDEN BODIES: 144 functions that nobody has ever drafted

The peer audited the wrappers (pre250 fc0d75a, research/hidden_bodies.md,
TRAPS 45): a wrapper is EXPORTED and its body is an INTERNAL callee that the
symbol table does not carry, so the body is invisible to the SWEEP and to the
DRAFTER. MEASURED: 2.20 = 151 wrapper checks, 141 pairs, 64 UNCOVERED callee
bodies; 2.50 = 213 checks, 201 pairs, 80 uncovered. The real 2.20
DisplaySpeech body is 73164-76461 (942 instructions) and it is NOT in
ags220/orig/ac_symbols.txt (the table carries only the 77040-77096 wrapper,
under BOTH names); the same in 2.50 (134668-139844, 1,489 instructions), plus
2.50 GetMessageText 141740-142027 and 2.20 processallevents 40644-41943.

WHY MY ARITHMETIC CLOSED AND STILL MISSED THEM: 660 symbols = 334 measured +
326 not in objects is a closed account OF THE TABLE, and the hidden bodies are
not in the table. Rebuilding the table from the COFF EXPORT starts will NOT
find them either (the wrapper is the export, the body is not): the fix has to
be ADDITIVE - the callee bodies inserted as new entries, named from the
wrapper that calls them (the 2.07 precedent: __sc_displayspeech is the
wrapper of the body DisplaySpeech).

THE DRAFTER IS READY FOR THE ADDITIVE ENTRIES (it is what the measured-range
fix was for): it uses the MEASURED range of the list and only falls back to
the symbol table when the list has none, so a body that is NOT in the symbol
table is drafted at the right range. And the name of the function is now
allowed in its vocabulary (an additive name would have been counted as an
invented identifier).

CONSEQUENCE FOR THE COUNT: the target lists will grow by up to 64 (2.20) and
80 (2.50) entries. Those are 144 functions that NOBODY has ever drafted.

## 2026-12-19 14:05 - the ONE-BIT SHIFT: the same operation, two encodings

The peer found (pre250 1b4e164, TRAPS 46) that the residual difference of
2.50 CreateTextOverlay is NOT semantic: the original emits d1 f8 (sar eax,1)
and ours emits c1 f8 01 (sar eax,0x1: the same operation with an explicit
immediate). THE JUDGE NOW NORMALIZES IT, exactly like the padding encodings
(mov esi,esi vs lea esi,[esi]): sar/shr r32,0x1 is folded to sar/shr r32,1,
and the number of the instructions folded on each side is REPORTED in the
notes and in res['shift1'], so the difference is never hidden. It is a
CLASS of difference (the peer asks whether it affects more than one
function), so the rule is in the gate and not in one source file.

## 2026-12-19 14:20 - the ADDITIVE ENTRIES ARE IN: 1,137 targets for the matrix

The peer landed the hidden bodies as ADDITIVE entries of the anchored tables
(pre250 0421261 + aaaee7d, TRAPS 47): 2.20 +64 (the table goes from 660 to 723
lines) and 2.50 +80 (694 to 773), each with its provenance in
ac_symbols_report.json (kind hidden-body, the method, the wrapper, the
wrapper ranges, the callee address, the instruction count and the evidence).
The naming follows the 2.07 convention (the wrapper keeps __sc_displayspeech
and the body takes the plain engine name), the other bodies are
<wrapper>_body, and 30 base collisions were disambiguated with _<hexstart>.
Zero duplicate name+start and zero overlapping ranges.

THE TARGETS GREW: 2.20 461 -> 524 and 2.50 534 -> 613. DisplaySpeech is a
MISMATCH and the other hidden bodies are not_in_objects (their file does not
compile into the object set: they are UNMEASURED, not matched). The numbers
did not regress: 2.20 = 334 functions, 199 matched, 135 mismatched, 6,866 of
18,065 instructions; 2.50 = 374, 160, 214, 4,707 of 20,812.

THE WORKLOAD OF THE DRAFTER IS NOW 1,137 targets (2.20 + 2.50) plus the 39 of
2.07 (already drafted 39/39). The matrix is dispatched with the new lists.

TWO DRAFTER FIXES THAT THE ADDITIVE ENTRIES NEEDED:
- the name of a function is allowed in its vocabulary (an additive name is
  not in the symbol table);
- two entries with the SAME NAME and different ranges get a unique file
  (MEASURED: GameStruct appears twice in the list of 2.20: the two drafts
  were overwriting each other silently). The file is GameStruct@146880.c and
  GameStruct@147016.c.
## 2026-12-19 14:30 - the shift1 class is ALMOST EMPTY, and the stale judge was shadowing five tools

MEASURED (the peer, research/shift1_class.json, c251421): the one-bit shift
explains ONE function of 2.50 (draw_text_centre, 271676-271732: one folded
shr edx,1) and NONE of 2.20 (shift1_only 0, shift1_plus_other 0; in 2.50 the
pure one is 1 and the mixed ones are 10). The rest are REAL code differences
(2.20: other 135, unmeasured 389; 2.50: other 203, unmeasured 399). So the
class does NOT deserve a counter in the sweep report: the fold stays in the
judge (it is correct and it is reported per function) and the work moves on.

THE BUG THE MEASUREMENT EXPOSED (TRAPS 48): tools/sweep.py put
/workspace/tools LAST into sys.path AT POSITION 0, so the local sweeps
imported the STALE /workspace/tools/judge.py instead of the judge of the
repository - the shift1 fold was NOT applied in the local numbers. The CI
runner was NOT affected (it has no /workspace/tools), which is why the two
sides agreed: both were right, for different reasons. The peer fixed it
(d78bfda).

I AUDITED EVERY TOOL FOR THE SAME PATTERN AND FOUND FIVE MORE: accept_loop,
parasite_batch, parasite_check, sweep206 and sweep207 all did
sys.path.insert(0, '/workspace/tools'). ALL of them now put the REPO tools
first and the workspace copy LAST (a fallback). VERIFIED: import judge
resolves to <repo>/tools/judge.py.

## 2026-12-19 14:05 - the lists MEASURED BY THE RUNNERS are the freshest ones

MEASURED (the CI gate, with the repo judge and the additive tables):
- 2.20: 524 targets, 199 matched, 135 mismatched, 63 of them the hidden
  bodies, insn_total 18,065 (research/targets_gate_220.json, 80a599c);
- 2.50: 612 targets, 161 matched, 213 mismatched, 79 of them the hidden
  bodies, insn_total 20,812 (research/targets_gate_250.json, 3077847).
Both agree EXACTLY with the local sweep of the peer with the repo judge, and
they replace the pre-additive versions (534 and 462 targets).

THE MATRIX NOW TAKES THE RUNNER-MEASURED LIST FIRST (the workflow looks for
research/targets_gate_<version>.json before research/targets_<version>.json):
the canonical list of the peer can be one sweep behind (it still had
draw_text_centre, which is a MATCH now: 161 matched), and a target that is
already a match is a wasted draft.

THREE INDEPENDENT MEASUREMENTS AGREE: the peer locally with the repo judge,
the CI runner with the repo judge, and the pre-additive state with the stale
judge (which is the only one that differs, and only by draw_text_centre).

## 2026-12-20 — STATUS REFRESH: the authoritative per-version table (all 30 versions)

- REWROTE `/workspace/STATUS.md` — and the fork's twin `STATUS_MEASURED.md` (same bytes) — as the
  authoritative table for all 30 versions in `/workspace/bin`: binaries, tree, builds, engine
  functions, matched, mismatched, not-in-objects, targets, what is missing, and the source file
  of every number. Every value was re-read from the JSON on disk; every cell without a measured
  value is written `— (not measured)`.
- CURRENT MEASURED STATE (read after merging `1c8aece`, the runner-measured lists taken with the
  repo judge): **2.06 CLOSED** — 299/299 engine functions, 27,784/27,784 instructions
  (`work/sweep_final.json`, re-confirmed by `work/sweep_final_verify.json`). **2.07** — 322 / 283 /
  39, 16,402 of 24,126 instructions, 338 not-in-objects. **2.20** — 334 / 199 / 135, 6,866 of
  18,065, 389 not-in-objects, 524 targets; local and runner gate now agree. **2.50** — 374 / 161 /
  213, 4,729 of 20,812, 399 not-in-objects, 612 targets (79 `*_body`) in
  `research/targets_gate_250.json`; `research/targets_250.json` is one sweep behind (160 / 214,
  4,707 of 20,812, 613 targets) because `draw_text_centre` is a match under the folded judge.
- TOTALS: 7 fully decompiled (2.00–2.05 per the upstream table, not re-measured here, plus 2.06
  measured), 3 partially (2.07, 2.20, 2.50), 0 at zero, 20 untouched (binaries only, no tree).
- CONTRADICTIONS RECORDED, NOT SMOOTHED: `research/targets_gate_220.json` read 198/136 before the
  merge and `research/targets_220.json` 199/135 (the gate file predated commit `32891c6`); after
  `1c8aece` both say 199/135. `research/targets_250.json` is still 160/214 and 613 targets while
  the runner list is 161/213 and 612. `research/targets_206.json` still holds the old 281/16 list
  and is stale. `work/sweep_final.json` predates the TRAPS 48 judge fix (the fold only adds
  accepted encodings, so 299/299 stands, but no post-fix re-run of 2.06 is on disk).
- NOT MEASURED: 2.00–2.05 (upstream claims 100%), builds of 2.00–2.04, and all 20 binary-only
  versions. Extra builds recovered from archived games: 2.07.064/.069/.070, 2.14.110, 2.14.118
  (candidate), 2.15.124, 2.15.130, 2.40.311, 2.40.321, 2.50.395, 2.53.466
  (`research/missing_builds.md`, `recovered/`, files in `/workspace/dl/missing2/`); 2.13 absent
  after an 811-item (340 + 471) executable-level sweep.
- OPEN: `ac.o` does not compile in 2.20 or 2.50; 63 (2.20) and 78 (2.50) hidden bodies have no
  built object; the 39 mismatches of 2.07, 135 of 2.20 and 213 of 2.50 are undrafted into `src/`.


## 2026-12-20 05:40Z - THE FIVE NEW VERSIONS ARE IN THE DRAFTER, AND EVERY LANE WAS MEASURED WITH THE REAL PROMPT

- THE DRAFTER KNOWS FIVE VERSIONS MORE. The trees of 2.10, 2.11, 2.12, 2.21
  and 2.22 (ags210/211/212/221/222, each with orig/ac.coff and
  ac_symbols.txt) and their measured lists (research/targets_2XX.json, the
  peer, pre250 bd5e633) were in the tree, but '--version 2.10' died with
  'unknown version'. MEASURED HERE: play = the export gs_globals - 0x14
  (2.10 0xcf0a4, 2.11 0xcf0a4, 2.12 0xcf8a4, 2.21 0xc30fc, 2.22 0xc9d50),
  the rule the existing versions already use (2.07 0xcbc7c, 2.20 0xc52ac,
  2.50 0x18d820). The drafter now drafts 2.10 end to end: MEASURED 4/4 of
  the first four mismatches, both lanes, the C parsed.
- THE MATRIX COVERS THE EIGHT VERSIONS THAT HAVE A MEASURED MISMATCH LIST:
  2.07, 2.10, 2.11, 2.12, 2.20, 2.21, 2.22, 2.50, 2 shards each = 16
  runners, 45 drafts per runner = 720 per dispatch, max-parallel 12.
- THE QUOTA IS THE CEILING, SO THE DRAFTER ONLY DRAFTS WHAT THE GATE CAN
  JUDGE TODAY: '--status mismatch' keeps the unmeasured ones out (2,639 of
  them: the objects of ac.cpp do not build) and '--max-insns 400' leaves the
  46 giants out (> 400 instructions; the median target is 40-100).
- MEASURED LANE BY LANE WITH THE REAL PROMPT (9884 chars, the first
  mismatch of 2.10): only 2 of the 9 lanes answered with C. cerebras and
  nvidia are REASONING models: they spent the WHOLE completion budget on
  reasoning (4096/4096, 8192/8192 and 16384/16384 tokens) and returned NO
  content - with 'reasoning_effort': 'none' they answer in 0.4 s (cerebras,
  1370 chars) and 9 s (nvidia, 1716 chars). The alias 'openai-fast' of
  pollinations points to a model that does not exist (HTTP 400): the alias
  'openai' works. groq's limit is 8000 tokens per MINUTE and the prompt is
  4570, so its completion budget is 2048. cohere's trial key has spent its
  1000 calls per month, openrouter wants 10 credits, minimax's token plan is
  exhausted, zai is overloaded. A lane that returns no content is now a
  failure of the LANE (it cools down), not of the target.
- THE SHARE OF THE RUNNERS WAS WRONG BY A FACTOR OF SIX: every runner uses
  every lane (one thread per lane), so the aggregate rate of a lane is
  runners / (interval x SHARE) and it stays inside the limit only when
  SHARE >= the number of runners. It was 2 for 12 runners. It is now the
  input 'share' (12), and the keyless lane is not multiplied (its limit is
  per network and every runner has its own IP).
- THE EXTERNALS OF THE FIVE NEW VERSIONS ARE NOT RESOLVED YET: MEASURED,
  19-28% of their targets call an address that is not in the anchored table
  (work/parasite/externals_impact_new.json). The report of the base version
  does NOT transfer by address: MEASURED, 0 of the 337 external targets of
  2.20 land on a target of 2.21 (the callee moves independently of its
  caller), so the resolution has to be a signature match (the way
  tools/resolve_externals.py does it).

## THE TWO ANSWERS (2026-12-20, every number with its source)

THE EFFICIENCY: the gate is CPU-bound and it scales with the runners; the
drafting is bound by the free quotas and it does NOT. MEASURED now: of the
9 lanes only 2 answer with C at this moment, so the honest capacity of ONE
dispatch is the quota of gemini (500 calls/day), of cerebras (the fastest:
0.4 s per draft), of groq (8000 tokens/minute = ~1.7 calls/minute with the
real prompt), of nvidia (9-33 s per draft), of zai (overloaded from time to
time) and of pollinations (saturated from time to time, 45 s per network).
More runners do not multiply the drafts: they multiply the 429s. That is why
the share is now the number of runners and why the matrix drafts only what
the gate can judge. The measured yield of the last two matrices was 106
drafts kept of 360 attempted (the rest dropped by policy 2).

THE HARVEST: every 2.x engine that exists in an archive we can reach is
collected (30 of 30) and 25 of them are normalized to COFF. The gap is NOT
the harvest of the versions we have: it is (a) the intermediate service
releases and 2.13, which no archive we can reach has, and (b) the MATCHING
of the versions whose tree does not build yet. The label truth (the build
number is read out of the binary itself, research/build_numbers.md):
2.00.028, 2.01.031, 2.02.035, 2.03.039, 2.04.042, 2.05.046 SR-2, 2.06.054
SR-1 (and 2.06.053, a DIFFERENT binary, in recovered/), 2.07.073 SR-4,
2.10.088, 2.11.089, 2.12.097, 2.20.154, 2.21.168, 2.22.181, 2.50.390.


## 2026-12-20 05:45Z - THE GATE ON THE RUNNERS MEASURED THE FIVE NEW VERSIONS AND AGREES WITH THE PEER

- MEASURED on the runners (ags-gate.yml, the judge OF THE REPOSITORY) and
  EXACTLY the same as the peer's local sweeps (pre250 bd5e633): 2.10 256/309
  matched and 53 mismatched (402 targets), 2.11 256/309 and 53 (402), 2.12
  249/307 and 58 (413), 2.21 188/330 and 142 (536). The lists are
  research/targets_gate_210/211/212/221.json (the provenance of every one:
  the run and the judge) and the matrix takes them FIRST, so the drafts are
  made against the freshest list.
- THE EXTERNALS OF A NEW VERSION CAN BE TRANSFERRED BY THE SIGNATURE OF THE
  CALLEE, NOT BY ITS ADDRESS (tools/transfer_externals.py): the callee moves
  independently of its caller (MEASURED: 0 of the 337 external targets of
  2.20 land on a target of 2.21), so the body of the callee is read in the
  base image, normalised like symtransfer does and searched in the new one.
  MEASURED for 2.10: 348 externals transferred from 2.07 in 3.3 s, but only
  6 of the 54 unresolved targets inside the mismatch targets are covered
  (15 of 148 call sites): THE LIMIT IS THE BASE REPORT, which resolved 361
  of its 1142 targets. The runner resolves the rest (the step added to
  ags-gate.yml: the objects of the build and the libc of the toolchain are
  the candidates).
- THE POOL OF RUNNERS IS THE SCALAR NOW, NOT THE QUOTA: the drafting matrix
  (16 jobs) was PENDING for minutes behind the workflows of the other
  session (mirror, analisis, megadaemon-build) and the six gate runs. The
  gate is CPU-bound and needs no quota, so the two halves of the pipeline
  compete for the same runners: the gate is short (2-4 min) and the
  drafting is long (up to 40 min).


## 2026-12-20 05:55Z - THE CAVEAT OF 2.06 IS CLEARED AND THE MATRIX WAITS BEHIND A STALE DISPATCH

- 2.06 RE-MEASURED ON THE RUNNERS WITH THE JUDGE OF THE REPOSITORY (the
  gate, run 50585393082, research/targets_gate_206.json): 317 targets, 299
  matched, 0 MISMATCHED. The "one judge behind" caveat of the TRAPS 48 fix
  is CLEARED: the number that was measured before the fix is confirmed by
  the judge after it. 2.06 is closed with the current judge.
- THE FIVE NEW VERSIONS ARE MEASURED ON THE RUNNERS (the judge of the
  repository) and they agree EXACTLY with the sweeps of the peer: 2.10
  256/53, 2.11 256/53, 2.12 249/58, 2.21 188/142, 2.22 176/153. The lists
  are research/targets_gate_210/211/212/221/222.json, each with its
  provenance (the run, the artefact and the judge).
- THE CONCURRENCY GROUP OF THE SWEEP IS A TRAP (TRAPS 56): the group is
  'ags-sweep' with cancel-in-progress false, so a new dispatch WAITS for the
  previous one. The matrix of 05:02Z (12 jobs, the drafter BEFORE the
  reasoning fix and with share=2) held the group for 25 minutes and the new
  matrix (16 jobs, the fixed drafter) was PENDING with ZERO jobs created.
  The stale one is cancelled (it had produced no artefact) and the new one
  has its 16 jobs. RULE: a dispatch that is not the current configuration is
  cancelled before the next one, and the state of the group is checked.
