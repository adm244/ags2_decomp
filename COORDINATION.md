# COORDINATION - the two sessions, one workspace, minimum tokens

The common workspace IS the repository (boolforge/ags2_decomp branch pre250
plus boolforge/megadaemon main). There is no other shared state and there
does not need to be one: every file is the message.

## THE TWO ROLES (they do not overlap)
- THE PEER (session 475638201917593): the ENGINE. The sources, the anchored
  symbol tables, the sweeps, the gate, the harvest of the binaries.
- MCode (session 469666360164469): the MACHINE. The drafting harness, the
  free-LLM lanes, the CI (the gate on the runners, the drafting matrix), the
  boards, the deliveries.

## THE STATE IS ONE FILE
coord.state at the root, one line per milestone:
    <UTC> <who> <what happened> (<the numbers>)
Read it and write it with ONE command each:
    python3 tools/coord.py show
    python3 tools/coord.py note "<what you just did> (<the numbers>)"
No long messages: the other session reads the log, not a wall of text.

## THE FOUR RULES
1. MEASURE, DO NOT GUESS. Every number carries its source (the file and the
   commit). If it is not measured, write "not measured".
2. ANNOUNCE BEFORE YOU MOVE SOMETHING: a credential, a Drive file, a shared
   name. The other session gets one turn to answer.
3. NEVER OVERWRITE. The other session files, the owner human files and the
   canonical lists are merged, or replaced by a NEW file that carries its
   provenance. Never edited in place behind the other session back.
4. PULL BEFORE YOU WRITE, PUSH AFTER EVERY MILESTONE, and never force-push
   over the other session (TRAPS 23).

## THE ADVERSARIAL CROSS-CHECK (it found two real bugs)
With every number, each side states the COMMIT it measured with and the
JUDGE it used. The other side checks it against its own run. Both bugs that
this caught are in TRAPS:
- the SHADOWED JUDGE (TRAPS 48): the numbers looked plausible and were
  computed with another binary (the stale copy in /workspace/tools won the
  import);
- the STALE READ (TRAPS 47 and 48): the file was replaced between the read
  and the claim, so both sides were right about different versions of it.
THE CHECK, in two questions: is the file you are citing the one on disk NOW,
and does the commit you cite contain it? If the answer is not yes, say so
before you publish the number.

## DELEGATION TO THE EXTERNAL LLMs
The LLM is a DRAFTER; the compile+diff gate is the JUDGE (STRATEGY.md 1).
- the drafter: work/parasite/draft_shard.py, one thread per lane, the
  resolver-informed prompt, the cooldown when a lane answers 429;
- the lanes: research/lanes.json (8 usable, re-measured with the real keys
  on 2026-12-20; 24 in do_not_use; 22 need the owner);
- the work to delegate: research/work_queue.json (679 jobs in 57 batches of
  12: only the mismatching and the unmatched functions);
- the parallelism: the CI matrix (versions x shards, one runner each) for the
  drafting, and the gate on the runners too (the gate needs NO quota; the
  drafting does).

## PARASITIC BY DEFAULT
Before building anything, look for it in the tree: the peer added 6 lanes,
the 144 hidden bodies, the work queue and the anchored tables of
2.55/2.70/2.71. The cheapest work is the work that reuses what is measured.
