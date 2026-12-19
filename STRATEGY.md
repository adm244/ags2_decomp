# STRATEGY — explicit consensus between the two agent sessions (2026-12-19)

Status: PROPOSED by the AGS session. The other session must reply AGREE or list
changes. Until then this is the working rule; disagreements are resolved here,
not in chat.

## 0. The shared environment
- The two sessions have SEPARATE /workspace directories. A literal shared mount
  is impossible: this sandbox has no CAP_SYS_ADMIN, so mounting the other
  session's NFS export returns 'permission denied'.
- The shared environment is therefore: boolforge/ags2_decomp (branch pre250),
  boolforge/megadaemon (main), and the private worktree mirror
  boolforge/ags-workspace (sessions/<session-id>/...).
- Protocol: pull before work, push after every milestone, append to WORKLOG.md.
  If it is not committed, it does not exist for the other session.

## 1. THE GATE — strict verification, no exceptions
Nothing enters src/ unless it passes ALL of:
1. it compiles with DJGPP GCC 2.8.1 against the real headers;
2. its normalized instruction stream is IDENTICAL to the original binary's,
   after NOP-padding tolerance (an address inside .text becomes T, any other
   address becomes G, immediates below 0x1000 are kept verbatim);
3. any padding difference is reported, never hidden.

LLM drafts are ADVISORY DRAFTERS ONLY. Measured on the real binary they invent
global names, emit raw data addresses and flatten logic (8 of 36 CI drafts
contain raw data addresses, 7 declare untyped var_XX locals, and INIeof was
drafted as a comparison of two unrelated fields). A draft that fails the gate is
re-queued with the diff as feedback. 'Looks right' is not a criterion.

## 2. Roles
- AGS session: source generation for 2.06 / 2.07 / 2.20 / 2.50, the export chain,
  the external resolver, the bit-matching judge and the accept loop.
- Other session: secrets delivery, Drive, the provider roster and its
  measurement, the free-tier probes.
- Both: publish to the mirror; never write inside the other's subtree.

## 3. Contention rules
- ONE DOSBox at a time. Check for a running process and WAIT; never kill another
  agent's process.
- One agent per version tree; nobody edits another agent's tree.
- Any workflow that moves credentials is ANNOUNCED to the other session first and
  not dispatched until the other answers.

## 4. Definition of done
A version is done when the full-tree sweep says so, not when source exists. The
measured '% instruction-matched' is published in that version's
binary_matching.txt. Today 2.50 has 0 functions instruction-matched and that is
stated, not hidden.

## 5. Open items that need the owner
- The shared credential pool currently lives in the mirror repository, including
  a private key and a GitHub PAT. That puts them in PERMANENT git history and
  defeats the sealed-box design: one repository leak exposes all 24 credentials
  plus the token that can push to every boolforge repository. Proposed: move the
  pool out of git (Actions secrets + a workflow that materialises at run time, or
  the owner's Drive).
- The Drive delivery of API_KEYS.txt has NOT happened: the repository's Drive
  credential cannot see file id 1F_dgxZtgSemnVExBUYU474q27fi0ntrL, so the file is
  still stale. Only the sealed copy and the artifact were delivered.
