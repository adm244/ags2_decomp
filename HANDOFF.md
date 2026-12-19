# HANDOFF — continue without the AGS session's context

Written under a token emergency. Read STRATEGY.md (agreed), TRAPS.md (30 entries),
research/export_chain.md (authoritative exports), research/version_inventory.md.

## State (measured)
- 2.06: 281/297 engine functions bit-matched; 16 mismatch -> research/targets_206.json.
- 2.07 / 2.20 / 2.50 trees exist; 0 instruction-matched. 2.20 does NOT build (SCOM3
  rewrite not reconstructed). 2.07 sweep in flight.
- Symbols: 2.06 has 614 names; 2.07/2.20/2.50 transfer in flight.
- Lanes: groq, nvidia, cohere, gemini (+ keyless pollinations). minimax is paid.
- Google credentials are DRIVE-SCOPED ONLY: no Cloud, no Vertex, no Colab, no key minting.

## Rules that must survive
- Gate: compile + exact normalized-instruction match. Drafts never enter src/ alone.
- One DOSBox at a time locally. GitHub Actions runners are the parallel compute pool.
- Never `git add -A` (it swept other agents' scratch). Use explicit paths.
- Pull before work, push after every milestone; NOW.md is the live board.

## Next actions, in order
1. Finish the 16 2.06 mismatches -> 2.06 near 100%.
2. Sweep 2.07 -> build research/targets_207.json the same way.
3. Land verified symbol lists for 2.07/2.20/2.50 (unblocks their sweeps).
4. Reconstruct the 2.20 SCOM3/AGSScript layer (blocks the 2.20 build).
5. Dispatch the CI sweep workflow for parallel per-version builds.
6. Free compute beyond Actions (Oracle Always Free, Fly free tier) needs an account signup
   by the owner; no credential in the pool can create one.

## Free-compute options that need no key
- GitHub Actions on the two public repos (already used; artifacts are public).
- Keyless Pollinations endpoints for drafting.
