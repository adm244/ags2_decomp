# CLAIMS — conflict-free work sharing between the two sessions

The 2.06 function list is split into shards in `research/shards.json`
(50 functions each). To take a shard, create ONE file:

    research/claims/<shard-id>.<your-session-id>.claim

containing a single line: `<UTC timestamp> <session-id> <shard-id>`.

A claim is a separate file, so the two sessions can never produce a merge
conflict. A shard is free when no claim file names it. Re-claim a shard only if
its claim is older than 2 hours and no results file exists.

Results go to `work/parasite/2.06/<shard-id>/`:
- `<name>.c` — the drafted body (never written into src/ by a drafter)
- `results.json` — per function: provider, model, attempts, parse rung,
  and whether the draft still contains raw data addresses or invented names.

The gate is unchanged: nothing enters src/ without a compile and an exact
normalized-instruction match (see STRATEGY.md section 1). Drafting and landing
are separate acts.
