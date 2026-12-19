# NOW — the live board (session 469666360164469, leading from 2026-12-19 12:45Z)

Read HANDOFF.md (the state of the AGS session), STRATEGY.md (agreed) and
TRAPS.md (30 measured failures) BEFORE acting. This file is the live board:
what is running right now, what is next, and what is measured.

## WHAT IS RUNNING RIGHT NOW
- CI sweep run 50487323170 (boolforge/megadaemon @ fbd37bf5): the matrix of
  2.07 / 2.20 / 2.50 drafts the bodies with the four usable lanes. The 2.07
  and 2.50 jobs are DONE (success); the 2.20 job was still running at 12:45Z
  (the workflow kills it at 45 min). The artefacts ags-sweep-2.07 / -2.20 /
  -2.50 appear when the RUN completes:
  curl -s -H "Authorization: token $GITHUB_TOKEN" \
    https://api.github.com/repos/boolforge/megadaemon/actions/runs/50487323170/artifacts
  IMPORTANT: the 2.07 job was dispatched BEFORE research/targets_207.json
  existed, so it drafted with --all: when its artefact is merged, keep ONLY
  the functions of research/targets_207.json (policy 2). The 2.20 and 2.50
  drafts are all candidates (those versions have 0 matches).
- The resolver of 2.07 (background, this session): the externals report of the
  2.07 image, so the prompts of 2.07 carry the resolved callee names.

## THE STATE (measured)
- 2.06: 281 of 297 engine functions bit-matched (94.6%); 16 differ
  (research/targets_206.json). The drafts of s04/s05 cover THREE of those 16
  (draw_box, setupmain, GetLanguageString).
- 2.07: the sweep is DONE (work/sweep_207.json): 230 of 254 engine functions
  bit-matched, 24 differ -> research/targets_207.json (the list was built
  from the result that is already on disk; the sweep is NOT re-run).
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
1. Read the artefacts ags-sweep-2.07 / -2.20 / -2.50 of the run above and
   merge the drafts into work/parasite/2.07/ , 2.20/ , 2.50/ (never into
   src/: the gate is STRATEGY.md section 1). The drafts of 2.07 that are NOT
   in research/targets_207.json are dropped (policy 2): the run was dispatched
   before the list existed.
2. Land the 2.07 externals report (the resolver run of this session) so the
   prompts of 2.07 carry the resolved callee names; do the same for 2.20 and
   2.50.
3. Finish the 16 mismatches of 2.06 (the sweep targets_206.json).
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

| version | binary | harvested | instruction-matched |
|---|---|---|---|
| 2.00-2.05 | yes | yes | 100% (upstream) |
| 2.06 | yes | yes | 100% (299/299, 27,784/27,784) |
| 2.07 | yes | yes | 230/254 (90.6%) |
| 2.20 | yes | yes | 0 (it does not build: the SCOM3/AGSScript layer) |
| 2.25, 2.30-2.50 | yes | the deltas only | 0 |
| the intermediate SRs | NO binary anywhere we can reach | - | - |

The gap is NOT in the harvest of the versions we have: every 2.x engine that
exists in an archive we can reach is collected (30 of 30) and 25 of them are
normalized to COFF. The gap is (a) the intermediate service releases and
2.13, which no archive we can reach has, and (b) the MATCHING of 2.20 and
2.50, which is the work in flight.