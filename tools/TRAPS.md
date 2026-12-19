# TRAPS — every measured failure, so no agent repeats one

Read this BEFORE acting. Every entry cost a real run. Append new ones with
evidence; never delete one.

## Shell / CI
1. `VAR='a' 'b' 'c'` is NOT an assignment: bash runs the command `b` with VAR=a
   in its environment, VAR stays unset, and `set -u` kills the step with
   'unbound variable' (exit 127). `bash -n` does NOT catch it. Use ONE string.
2. The `secrets` context is not available in a step's `if:` — the workflow stops
   parsing and the run ends with ZERO jobs. Keys travel in `env:` only.
3. `secrets.X` for a secret that does not exist resolves to the empty string;
   it is silently skipped. Always count what was really present.
4. Never interpolate `${{ inputs.x }}` into a `run:` body — put it in a step env.

## Network / sandbox
5. archive.org answers HTTP 429 to this sandbox. Use the `ca.archive.org` mirror
   (from the item's `alternate_locations`) or the translate proxy.
6. Raw TCP probes are meaningless here: the sandbox accepts and drops every
   outbound connection. Verify with HTTP status codes only.
7. Grounded Gemini search returned 429 RESOURCE_EXHAUSTED on this sandbox key.
8. OpenRouter's free models answer 429 'free-models-per-day' unless the account
   has 10 credits — that is why a drafting job got 0 from it.
9. Artifacts of a PUBLIC repository can be downloaded by anyone with read access.
   Seal before uploading; the box is the only protection.

## DOSBox / DJGPP
10. No `call` in the DOSBox shell (a .bat never returns; end it with `exit`).
11. Only ONE `>` redirect is honoured; a second leaks its `2` as an argument.
12. Filenames created under DOS are UPPERCASED — read them case-insensitively.
13. `djgpp.env` needs a directory literally named DJGPP: mount the PARENT.
14. `djrun.py`'s `> out.txt` captures STDOUT ONLY — GCC diagnostics are lost, so a
    'clean' compile proves nothing. Use `run2 <log> <prog> [args]` (RUN2.EXE).
15. The DOS 127-character command line silently drops long commands (empty
    output, no error). Keep the tree at a short path such as d:\ags.
16. GNU make 3.76.1 strips backslashes: `-I..\deps` arrives as `-I..deps`.
17. `-lstdcxx` cannot resolve under 8.3 names: copy libstdcxx.a to d:\libstdcx.a
    and link with the C driver (gcc), which does not add it.
18. binutils 2.8.1 emits correct 2-byte NOP padding but keeps 8,627 local
    L*/LCFI* labels that break `objdump --disassemble=<symbol>`; bnu27b is the
    harness-compatible default.

## This project
19. Unpacked filenames differ by era: 2.00-2.12 are `ac.coff`, 2.14+ are
    `acdos.coff` (e.g. ags-22, ags-25). Check before assuming.
20. `tools/export_table.py` gives a polluted order for 2.07 (name strings live in
    .text) and `ags207/orig/ac_symbols.txt` is misaligned. Neither is trustworthy.
21. The 2.20 and 2.50 DELTA reports used a WRONG 2.06 baseline. The authoritative
    table is `research/export_chain.md`: 2.06->2.07 +16; 2.07->2.20 +61 / -2;
    2.20->2.50 +96 / -6.
22. libsodium: `crypto_box_seal(plaintext, publicKey)` takes TWO arguments;
    `crypto_box_seal_open(ciphertext, publicKey, privateKey)` takes THREE.
23. Two sessions push to the same branch: fetch and MERGE before pushing. A
    rebase with a dirty tree fails; never force-push over the other session.
24. LLM drafts are advisory: measured 8 of 36 with raw data addresses, 7 with
    untyped var_XX locals. Nothing enters src/ without the compile+diff gate.
