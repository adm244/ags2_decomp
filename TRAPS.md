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

## Drive / credentials (measured 2026-12-19, session 469666360164469)
25. The credential of the repository CANNOT read or change the permissions of
    a file it did NOT create: files/<id>/permissions answers HTTP 403. A lock
    step that ignores the answer CLAIMS to have locked the file while it did
    nothing - it passed for hours. Always READ the real state (the
    files.list route with the permissions field DOES work) and print it.
26. The id of API_KEYS.txt in the Drive of the owner is
    1qmvd_7VHktlBwXSaAzWjLPhAP6wakmUX. The id that was hard-coded in the
    workflow did not exist: the step failed with 'File not found' and, because
    the artefact upload came AFTER it, the only copy of the ciphertext died
    with the runner. Resolve the file BY NAME inside the folder.
27. The file of the owner is a HUMAN file: a header, one section per provider
    (## label, secret: NAME, key: VALUE, nota: ...) and material the
    repository knows nothing about (the adb host private key, the Alibaba
    AccessKey pair, the daemon tokens, the MCP tokens). A blind overwrite
    DESTROYS it. MERGE: replace the known values, append the missing ones in
    the same format, keep the sections that have no key: line, delete
    nothing. A value with newlines goes as base64 so the file stays one value
    per line.
28. Cloudflare 1010 blocks the default User-Agent of urllib: groq answers
    HTTP 403 'error code: 1010' to urllib and HTTP 200 to a browser UA. Send
    a browser User-Agent on every lane.
29. cohere answers /v2/chat (NOT /v2/chat/completions, which answers 405) and
    its body is {message:{content:[{type:text,text:...}]}}, NOT {choices:[...]}.
30. The free quota of AI Studio (gemini) is exhausted after a CI job: 429
    'You exceeded your current quota'. The lane recovers after a while; do not
    read that 429 as a dead key.

31. The workflow looked for research/targets_2.07.json while the file on disk
    is targets_207.json: the 2.07 shards drafted EVERY function instead of the
    24 mismatches and the scarce quota was spent on functions that already
    match. Try BOTH names, and keep the dotless copy in the tree.
32. A 429 killed the TARGET instead of the LANE: the drafter tried the 4 lanes
    once and gave up (5 of 24 died on a 429 while 19 landed; the same 5 came
    back on the first retry with a cooldown). The lane cools down (the reason
    is read from the body) and the target waits for a lane to thaw.
33. The per-lane interval was ABOVE the RPM of the lane itself: cohere at
    1.2 s is 50 calls/min against its own 20/min, and every call answered
    429. The interval is the per-LANE rate; --lane-share multiplies it by the
    number of runners that share the key (12 runners, 4 keys = 3).
34. The rate limit was per WORKER while the worker could call ANY lane: one
    lane could get 4x the calls it was allowed. The limiter is global and
    thread-safe now.
35. The artefact of the GitHub API is a REDIRECT: curl needs -L (urllib
    follows it by itself) and the read-only token of this session answers 401
    to 'Authorization: Bearer' - use the curl config (tools/harvest_ci.py).
36. GCC 2.8.1 has no __builtin_offsetof: the layout assert in ags250/src/acroom.h
    (typedef char ...[__builtin_offsetof(GameStruct,options)==0x034 && ...]) is
    parsed as an implicit call and errors 'parse error before ,' at the first
    ','. Guarded with '#if defined(AGS250_LAYOUT_ASSERT) && __GNUC__ >= 3';
    the 2.8.1 build has NO compile-time offset assert, an offset must be
    verified by hand or at runtime ((char*)&((T*)0)->f).
37. Draft comments misnamed three libc/allegro wrappers in 2.50 ShakeScreen:
    the anchored symtab (ags250/orig/ac_symbols.txt, decimal) has 0x180c =
    wnewblock (NOT create_bitmap), 0x1ef0 = wputblock (NOT blit: blit takes
    8 args, wputblock(xx,yy,block,xray) takes 4) and 0x129610 = delay (NOT
    platform_delay, which does not exist anywhere in the tree).
38. There is no scrnheight in ags220 or ags250: the screen-height global is
    scrnhit (ac.cpp: int scrnwid,scrnhit). Drafts using scrnheight do not
    compile in either tree.
39. scInstance (deps/seer/seer.h) has NO scriptname member: the CallGlobalScript
    draft's 'sprintf(curscript->scriptname, ...)' cannot compile; the struct
    is {scScript code; char *data_stack; scFlags flags; forks/next_fork/forked/next}.
40. RoomObject (ags220/src/acruntim.h) has NO transparency member; the draft
    SetObjectTransparency wrote objs[i].transparency. Kept as a raw byte write
    at +0x08 and marked UNRESOLVED.
41. 2.20 and 2.50 now COMPILE all engine objects (DJGPP 2.8.1 via gj: build.mk
    'make -C d:/agsNNN/src -f d:/agsNNN/build.mk'). They do NOT link yet: 111
    undefined references in 2.50 and 23 in 2.20 (ac.cpp declares externs like
    delay(int), crover_id, update_inv_cursor, scAdd_External_Symbol that have no
    body anywhere, and the deps archives are not built in doswork/agsNNN).
    Gate-wise that is fine: judge/sweep read objects, not the exe.

42. MEASURED 2026-12-19 (make -k partial sweeps, objects only, no link):
    - 2.20: 660 anchored symbols, objects built by make -k give 334 in-objects
      (198 match, 136 mismatch, 17,148 insns total, 6,842 matched) and 326
      not_in_objects (UNMEASURED, kept in research/targets_220.json with note
      'unmeasured: the object is missing'; 462 targets = 136 + 326).
    - 2.50: 694 anchored symbols, 374 in-objects (160 match, 214 mismatch,
      19,370 insns total, 4,707 matched) and 320 not_in_objects; 534 targets.
    - the build took 90 s for the 10 objects and logged errors=0 once ac.cpp
      compiled; judge.py calls 'make -k -f ..\build.mk', so a failing first
      object no longer zeroes the whole version. A not_in_objects function is
      NOT a match and must stay in the target list.
    - delivery trap: the release API rejects a bogus target_commitish with
      'tag_name is not a valid tag' (use the real HEAD sha), and the toolchain
      tarball (49 MB unpacked / 14,585,475 bytes gz) must go to the release
      asset 'djgpp281-toolchain.tar.gz' (sha256 3f4e3fca...9edf5), never git.

43. MEASURED 2026-12-19 (stub classification by disassembly of the ORIGINAL images
    only, no DOSBox; the tree's 6-arg _display_at / 5-arg is_pos_in_sprite and the
    zero return of CreateTextOverlay are all contradicted by the binary):
    - 2.50 _display_at = 0x1fba4 (0x11070 is the 2.20 address, NOT a 2.50 function).
      It takes 7 args in BOTH versions: the callee reads [ebp+0x20] (2.50: 0x1fc4c,
      0x1fc8d, 0x1fdc4, 0x1fddc, 0x1fea7; 2.20: 6 hits of 0x20(%ebp) in 0x11070..0x11734)
      and every caller does 'add $0x1c,%esp' (0x20512, 0x202b5 / 0x11833). Args are
      (xx, yy, wii, todis, saved, fontid, -clr): arg6 is a font index into fonts[]
      (0x18d7e8) and arg7 is neg(clr) (neg at 0x204ec / 0x11810). It returns int:
      CreateTextOverlay returns its eax ('mov %eax,%edx; mov %edx,%eax' 0x20515), not 0;
      in 2.50 arg4 is &buf (the formatted buffer), in 2.20 it is texx.
    - 2.50 is_pos_in_sprite = 0x26560, 8 args (reads [ebp+0x1c], [ebp+0x20], [ebp+0x24]);
      both callers push 8 (0x267a4, 0x26e10; add $0x20). arg6 != 0 -> return -1 at once
      (0x265f0 -> 0x2667c); arg7/arg8 == 0 -> default to spritewidth[pic]/sxmult-1
      (0x2656d..0x2658d, 0x181c38) and spriteheight[pic]/symult-1 (0x26596..0x265b6,
      0x1879f8). Call form: is_pos_in_sprite(xx,yy,arx,ary,pic,0,0,0).
    - 2.50 save_room_data_segment = 0xf4fc: 0 args. Callers new_room 0x13221 and 0x31932
      push nothing; the body 0xf4fc..0xf758 reads no positive [ebp+..] (only -0x4/-0x8).
      The tree's no-arg form is right.
    - 2.50 ShakeScreen 0x2b918: the wnewblock call 0x2b95d has 4 args (add $0x10):
      push [0x18d818]-1, push [0x18d814]-1, push 0, push 0 -> wnewblock(0,0,scrnwid-1,
      scrnhit-1). 0x18d814 is the WIDTH (movl $0x140/$0x280/$0x3c0 at 0x39c1b/0x39c45/
      0x39c62), 0x18d818 the HEIGHT (from the screen bitmap h, 0x1075c). The guess from
      2.20 is measured correct.
    - 2.20 CallGlobalScript 0x18e6c: the inside_script branch DOES call sprintf (0x94fb8
      at 0x18e8b, 3 args, add $0xc): dest = *(0xc0240)+0x14 ('add $0x14' at 0x18e87),
      fmt = 0x18e66 "!%s", arg = 0x18e56 "gscript_request"; then *(curscript+0x34) =
      scriptname (0x18e9b). The else branch is run_text_script_iparam (callee 0x7604,
      3 args, add $0xc at 0x18eb4), NOT 2iparam: the tree's 4-arg call with a 4th 0 is
      wrong.
    - 2.20 SetObjectTransparency 0x138a0: the store is a DWORD at +0x08 (movl $0,
      0x8(%edx,%eax,1) at 0x1392c; mov %edx,0x8(%eax,%edi,1) at 0x1398d), base 0xcf76c,
      stride 0x20 (shl $5 at 0x13917). The 2.06 RoomObject of ags220/src/acruntim.h is
      28 bytes with no +8 int; ags250/src/acroom.h ObjectInfo (int transparency +0x08,
      sizeof 0x20 with assert) is the measured 2.20 layout. A raw BYTE write is wrong.
    - 2.20 SaveGameSlot 0x1c4d8: the screen-height putw reads 0xc529c = scrnhit (set
      $0xc8/$0x190/$0x258 at 0x21f14/0x21f3e/0x21f5b; the width 0xc5298 gets 0x140/0x280/
      0x3c0). There is no scrnheight.
    - scriptrt.cpp: its anchored symbols MATCH in both sweeps (fget_long,
      load_script_configuration 0x40cd8, save_script_configuration 0x40d4c; status match
      in work/sweep_220.json and work/sweep_250.json), so the 70-line file is not a
      target; the unanchored parts have no symbol and cannot be a target.
    - ci_tree.py trap: src/ has 13 .cpp but the real build.mk OBJS has 10: compress.cpp,
      libamp.cpp and mousew32.cpp are in src/ and NOT compiled in 2.06/2.07/2.20/2.50.
      ci_tree.py generated 13 objects (an extra compress.o libamp.o mousew32.o -> 3
      objects the gate would try to build). Fixed: ci_tree.py skips those 3 stems. The
      generated 'all: ac.exe' + link line still differs from the real 'all: $(OBJS)'
      (the real link is link.mk: d:/ac220.exe, -Ld:/ags/deps/...); harmless under
      'make -k' because the gate reads objects.
    - tools/run2.c added: the source of RUN2.EXE found at /workspace/doswork/RUN2.C
      (build with DJGPP gcc inside DOSBox; judge.py uses DOSWORK/run2.exe when present).

44. MEASURED 2026-12-19: an anchored symbol table can carry the SAME name on two
    consecutive ranges, and the target lists inherited the duplicate: 2.07
    DisplaySpeech at 61164-62942 (494-insn body) AND 63140-63196 (20-insn
    wrapper); 2.20 GameStruct at 146880-147015 (50-insn body) AND 147016-147040
    (12-insn wrapper). A drafter that keys a target by NAME collapses both to the
    first range (and writes draft files named after the function), so the second
    range is never drafted. Fix the LIST, not the schema: rename the second entry
    to its true symbol. Evidence from the ORIGINAL images:
    - 2.07 0xf6a4 (63140): arg guard then call 0xeeec (= 61164), add esp,4, ret;
      ags207/orig/ac_symbols.txt line 118 already has __sc_displayspeech;63140;63196
      and sweep_207_anchored matched built ___sc_displayspeech__FiPc 20/20.
    - 2.20 0x23dc0 (146880) loops 9x stride 0x334 at +0x534 (call 0x24ee4 = elem
      ctor returning this) and 9x stride 0x18 at +0x2544 (call 0x24cc8 = elem ctor
      returning this): a constructor, normalized stream IDENTICAL to 2.07
      117616-117751; 0x23e48 (147016) calls 0x23dc0 and returns this, identical to
      2.07 117752-117776. The built 2.05 object /workspace/work/ags205/obj/AC.O has
      ___13OriGameStruct exactly on the 50-insn body and ___10GameStruct on the
      12-insn wrapper (work/RESOLVE_EXTERNALS_REPORT.md:91-94,132); ags220/src/
      acroom.h defines `struct GameStruct : public OriGameStruct` with no members.
      So 146880 is OriGameStruct's ctor and 147016 is GameStruct's wrapper (the
      name GameStruct truly belongs to 147016). 2.50 has only the 136-byte body
      (249236-249371, next symbol MouseCursor at 249372): no duplicate there.

45. MEASURED 2026-12-19 (2.20/2.50 hidden bodies): objdump linear disassembly of these
    DOS COFF images desyncs on strings/data embedded in .text (lines with no mnemonic).
    Always re-run objdump with --start-address/--stop-address per symbol/callee. Do not
    bound a hidden function with a raw 55 89 e5 prologue scan: frame-pointer-less
    functions start 55 57 56 53 or 83 ec ... instead (2.20 0x4fa20 starts 55 57 56 53;
    a 55 89 e5 scan swallowed 22k instructions). Robust end for these GCC functions:
    disassemble from start, take the first ret that is not followed (after padding 90 /
    89 f6 / 8d 76 00) by a branch target of the same function - early-return blocks are
    jumped into, the true end is not. Validated 616/625 (2.20) and 646/655 (2.50) table
    symbols <=600 bytes match end = last instruction address; misses are only special
    asm/setjmp functions (exit/_exit/longjmp/setjmp/gppconio_init/...). Evidence in
    research/hidden_bodies.md: 2.20 real DisplaySpeech body 0x11dcc=73164..76461 (942
    insns, string 0x11d36 "!DisplaySpeech: invalid character") is not covered by
    ags220/orig/ac_symbols.txt; same in 2.50 0x20e0c=134668..139844 (1489 insns).

46. MEASURED 2026-12-19 (the nine corrections of entry 43 applied one at a time,
    rebuilt and re-swept with tools/sweep.py; the numbers below are after the
    final build of each tree):
    - 2.50 _display_at = 7 args (arg6 fontid, arg7 clr/colour), applied at 0x1fba4's
      call sites: CreateTextOverlay passes -clr, DisplayAt/Display clr=0, DisplaySpeech
      fontid=FONT_SPEECH + textcol. CreateTextOverlay object went 85->88 insns there.
    - 2.50 CreateTextOverlay: buf[0x1f4] (frame 0x1fc), vsprintf(buf,
      GetTranslation(texx), ap) [GetTranslation = 0xd1ec, vsprintf = 0x127c20], arg4=&buf,
      return _display_at(...) -> object 90 insns (target 92). It STILL mismatches at
      0x2048b: the original uses the short encoding d1 f8 (`sar eax,1`) while this
      toolchain's as emits c1 f8 01 (`sar eax,0x1`) for every shift by 1 (measured:
      196 d1 f8 in the 2.50 original .text, 0 in our AC.O). Source-level equivalent,
      kept because the first diff moved from insn 0 (sub esp 0x204) to the /2 sequence.
    - 2.50 is_pos_in_sprite = 8 args (spcheck, x2, y2); callers GetObjectAt/check_click/
      is_pos_on_character pass 0,0,0 (add $0x20). GetObjectAt object 110->113 insns
      (target 120), still blocked at the prologue frame (target sub esp,0x18 vs object
      0x1c: the tree keeps a `pic` local). Kept, still a target.
    - 2.50 save_room_data_segment: verified 0 args (callers push nothing), NO CHANGE.
    - 2.50 ShakeScreen: the wnewblock(0,0,scrnwid-1,scrnhit-1) call at 0x2b94b..0x2b962
      ALREADY MATCHES the original; the mismatch starts later at 0x2b989 (`hh & 1`).
      Item was a no-op in this tree.
    - 2.20 CallGlobalScript: sprintf(curscript+0x14, "!%s", "gscript_request") then the
      pending store at curscript+0x34; the raw `*(char**)((char*)curscript+0x34)` emits
      `add eax,0x34` and misses the original's `mov [eax+0x34],edx`, so a helper
      `struct ScInstanceTail { char pad[0x34]; char *pending; }` is used to get the base
      + displacement. Else branch is the 3-arg run_text_script_iparam(gameinst,
      "gscript_request", scriptname). Result: MATCH, 24/24 insns (was 19 insns).
    - 2.20 SetObjectTransparency: Objs20 {x,y,transparency,pad[0x14]} = stride 0x20,
      dword at +0x08. The bounds test must be written with a BITWISE `|`
      ((trans<0)|(trans>100)): `||` compiles to short-circuit branches, while the
      original is the shr/setg/or-byte sequence of `|`. Object 88->84 insns (target 82);
      the only remaining diff is two redundant `jmp` before the epilogue (insn 76).
      Kept, still a target.
    - 2.20 SaveGameSlot: putw(scrnhit) already present (line 4428); scrnheight does not
      exist. NO CHANGE. scriptrt.cpp untouched; its anchored symbols still match.
    - NEW NUMBERS after these edits: 2.20 = 334 engine / 199 matched / 135 mismatched /
      6,866 of 17,148 insns (was 198 / 136 / 6,842). 2.50 = 374 / 160 / 214 /
      4,707 of 19,370 (unchanged: the three corrections are measurably closer but the
      sar-by-1 encoding and GetObjectAt's frame keep both functions in the mismatch
      list). research/targets_220.json = 461 targets, targets_250.json = 534 targets.

47. MEASURED 2026-12-19 (hidden callee bodies added to the 2.20/2.50 anchored tables):
    the 64 (2.20) / 80 (2.50) uncovered callee bodies of research/hidden_bodies.md are
    now entries of ags{220,250}/orig/ac_symbols.txt (2.20 660->723 lines, distinct
    starts 642->706; 2.50 694->773 lines, distinct starts 675->755) and of the matching
    ac_symbols_report.json (kind hidden-body, method hidden-body audit, provenance:
    wrapper / wrapper_ranges / callee_address / instruction_count / evidence).
    - Name collision resolution (TRAPS 44): 2 collisions, one per version, on
      DisplaySpeech. The wrapper 77040-77096 (2.20) / 140796-140905 (2.50) keeps only
      __sc_displayspeech and the body takes the plain engine name: 2.20 DisplaySpeech
      73164-76461 (942 insns), 2.50 DisplaySpeech 134668-139844 (1489). Every other
      body is <wrapper>_body (first wrapper name from the audit) and gets _<hexstart>
      when one wrapper owns several uncovered callees or shares the first-wrapper name
      (2.20: 9 bases / 23 bodies; 2.50: 11 bases / 23 bodies). Result: no duplicated
      name-and-start (duplicate_name_start 0) and no overlapping ranges (overlaps []).
    - Side effect: validation.all_export_function_addresses_have_their_export_name is
      now false for DisplaySpeech - the script export at 0x12cf0 / 0x225fc still points
      at the __sc_displayspeech wrapper while the plain name labels the body.
    - Gate re-run (tools/sweep.py, no rebuild: src unchanged, AC.O newer than ac.cpp):
      2.20 = 334 engine / 199 matched / 135 mismatched / 389 not_in_objects (723
      symbols), 6,866 of 18,065 insns (was 6,866 of 17,148; -20 DisplaySpeech wrapper
      mismatch +937 measured body). 2.50 = 374 / 160 / 214 / 399 (773 symbols), 4,707
      of 20,812 insns (was 4,707 of 19,370; -34 wrapper +1,476 body).
    - Only DisplaySpeech is measured, and it MISMATCHES both versions: 2.20 937 target
      vs 427 object insns (first diff sub esp,0x3c vs 0x34 at 73167), 2.50 1,476 vs 474
      (sub esp,0x58 vs 0x34 at 134671). The other 63 / 79 new entries are
      not_in_objects because no built object carries a <wrapper>_body symbol; they are
      in research/targets_*.json with the unmeasured note. Targets: 2.20 461->524,
      2.50 534->613; all 64 / 80 hidden bodies are in the target lists.

48. MEASURED 2026-12-19 (tools/sweep.py shadows the repo judge with /workspace/tools/judge.py):
    sweep.py's path loop inserts '/workspace/tools' at sys.path[0] after its own
    directory, so `python3 tools/sweep.py` imports the OLD /workspace/tools/judge.py
    (0 occurrences of normalize_shift1) instead of <repo>/tools/judge.py. Evidence:
    2.50 draw_text_centre via the CLI sweep = MISMATCH @9, object norm 'shr edx,0x1';
    importing the repo judge directly = norm 'shr edx,1' and MATCH (22/22 insns).
    Consequence: work/sweep_*.json and research/targets_*.json (13:47-13:49) still
    list the one-bit-shift encoding cases as mismatches. Under the folded judge
    2.50 goes 214 -> 213 mismatches (only draw_text_centre flips to match; 0 flip
    in 2.20); 2.20 stays 135. 2.50 also has 10 mismatches that carry folded 1-bit
    shift pairs alongside real diffs (CreateTextOverlay, DisplaySpeechBackground,
    DisplayAt, DisplaySpeech, AreCharactersColliding, SetDialogOption, loadgamedialog,
    savegamedialog, domessagebox, mgetgraphpos). 2.20 has none: its mismatches have
    no cross-form 1-bit sar/shr pair at all. Counts in research/shift1_class.json.
    Fix when measuring: import the repo's judge before sweep, or remove
    '/workspace/tools' from sweep.py's sys.path loop.

49. MEASURED 2026-12-20 (export anchors for the 16 new versions 2.10-2.62; research/export_chain.json extended):
    - The anchored pipeline needs export anchors per target image. scAdd_External_Symbol
      is the most frequent `push imm32; push imm32; call rel32` target in .text and
      setup_script_exports is its largest contiguous cluster (stride 0x12). Measured:
      2.10 111 regs/106 fn (scAdd 0x74e4c), 2.11 111/106 (0x74e58), 2.12 117/112
      (0x75788), 2.14 141/136 (0x83d44), 2.15 152/147 (0x85090), 2.21 168/162 (0x2e958),
      2.22 181/175 (0x309bc), 2.30 214/207 (0x36f60), 2.31 220/213 (0x393f0),
      2.40 239/232 (0x3f9f0), 2.51 253/247 (0x47f68), 2.52 262/256 (0x49388),
      2.54 283/277 (0x531cc), 2.56 316/310 (0x599bc), 2.61 349/343 (0x6362c),
      2.62 361/355 (0x657ec). Every measured name is byte-present at the pushed VMA
      (0 bad names); the function-export addresses are distinct in every version.
    - A base table anchors only its own exports: 2.07 has 95 export functions, so
      target exports added later have no transferred body and are labelled
      export-boundary (start = measured registration address, end = end rule):
      e.g. 2.14 41/136, 2.15 52/147, 2.31 61/213, 2.62 112/355. Never invent a body
      or a name for them.
    - 2.21/2.22 transfer: a fuzzy window overran the next resolved function start
      (RestartGame_body_fb30 ended 16 bytes into FileClose, 0x1044c/0x10a1c).
      Clamped to the last decoded instruction before that start (0x1044b ret,
      0x10a1b ret); recorded as boundary_corrections in both reports.

50. MEASURED 2026-12-20 (2.56, 2.61 and 2.62 were built with a newer GCC than 2.50,
    so sequence transfer from 2.50 collapses while the export anchors still hold):
    - Evidence (same export, 2.50 vs 2.56): IsGamePaused ends with `leave; ret` in
      2.50 (0x14b64/0x14b65) but `mov esp,ebp; pop ebp; ret` in 2.56 (0x19cc0-
      0x19cc3), with `sub esp,0x8` in the body; SetTalkingColor pushes the argument
      with `add esp,0xfffffff4` then `add esp,0x10` (0x3bbca/0x3bbd6) instead of
      `push eax; add esp,4`. Prologue/epilogue and stack-argument sequences differ in
      nearly every function, so exact normalised matching finds almost nothing.
    - Measured from the 2.50 base (755 groups): 2.56 exact 119 / fuzzy 364 (261
      export-anchor-fuzzy, 0 export-anchor-exact) / 290 unresolved; 2.61 exact 117 /
      fuzzy 362 / 294 unresolved; 2.62 exact 117 / fuzzy 361 / 295 unresolved.
      Exports stay 100% anchored at the measured addresses (310/310, 343/343,
      355/355), boundaries from the end rule, so the tables are usable but are the
      weakest of the new set.
    - 2.54 does not show this (128 export-anchor-exact, 133 export-anchor-fuzzy,
      29 unresolved): the compiler shift starts at 2.56.

51. MEASURED 2026-12-20 (2.55, 2.70, 2.71 and 2.72 have no COFF image; recorded
    not done in ags{255,270,271,272}/orig/ac_symbols_report.json):
    - 2.55 (bin/ags-255/acwin.exe, 501760), 2.70 (bin/ags-27/acwin.exe, 551936) and
      2.71 (bin/ags-271/acwin.exe, 564224) carry the UPX! marker at offset 992; there
      is no `upx` binary in the sandbox and no unpacked image exists, so the PE
      cannot be decompressed here.
    - 2.72 is NOT UPX: unpacked_pe/ags-272__acwin.exe (1368064) is a native MSVC
      Windows PE (section .text at 0x401000, image base 0x400000, 'MSVC' strings).
      There is no DOS/DJGPP image, and the anchored pipeline + 2.50 base are
      DJGPP-COFF, so no transfer was attempted.


52. MEASURED 2026-12-20 (style-only changes under the gate; the declaration order
    of locals is not a freedom the original compiler left us):
    - Swapping two locals inside one declaration statement breaks the match.
      ags206/src/ac.cpp fix_player_sprite (orig 0xa34c..0xa4a8, 97 insns):
      'int want_horiz=1,useloop=0;' -> 'int useloop=0,want_horiz=1;' rebuilds to
      the same 97 instructions but the first difference is at normalized
      instruction 4: original 'mov DWORD PTR [ebp-0x4],0x1' / 'mov DWORD PTR
      [ebp-0x8],0x0' (0xa353/0xa35a), built 'mov DWORD PTR [ebp-0x4],0x0' /
      'mov DWORD PTR [ebp-0x8],0x1' (0x8d03/0x8d0a); 7 differing regions in
      total. The stack slot follows the declaration order. Reverted.
    - Free (measured, same tree): renaming a local or a parameter
      (update_invorder ff -> item, set_mouse_cursor newcurs -> cursor_number,
      mouse32 intr numm/rrr -> interrupt_number/registers), moving a
      declaration to the top of the same block, replacing an integer literal
      by a #define/const of the same value (MSCDEX 0x1500/0x15ff/0x150C/0x150D/
      0x1510/0x0100/0x0200, L_GREY_ 0x7700, CSCI_API_VERSION 0x0100), renaming
      a macro of the same value (MAXCONTROLS -> MAX_DIALOG_CONTROLS in
      acdialog.cpp), comment-only edits (headers, stub comments, provenance
      comments), one tab -> spaces, and moving a #define block from ac.cpp and
      cdrom32.cpp into the new cdrom32.h. After the edits: 2.06 299/299 match
      and 27,784/27,784 instructions, 2.20 199 match / 135 mismatch and
      6,866/18,065 instructions - identical per-symbol verdicts before and
      after (work/quality/QUALITY_MEASURE.md).
    - Consequence for contributors: a "cleaner" declaration order is a
      mismatch, not a style preference. Keep the order the source has, or
      justify every reorder with the gate.

52. MEASURED 2026-12-20 (2.10/2.11/2.12 from ags207 and 2.21/2.22 from ags220 ARE now MEASURED:
    all five build under DJGPP 2.8.1 + DOSBox and sweep; the ags220 base tree compiles as of today):
    - Scaffolds: ags210/211/212 = ags207 tree, ags221/222 = ags220 tree (Makefile*, deps, src,
      diff_symbol.sh). orig/ac.coff copied from unpacked/ags-210|211|212/ac.coff and
      unpacked/ags-221|222/acdos.coff. The anchored tables (bb17acf) were NOT edited.
    - Delta applied: only the 2.10 Random change (rand()%(upto+1), CHANGES.TXT:31), carried into
      210/211/212/221/222. The delta corpus for these versions is SCRIPT-EXPORT level only: the
      changelog names new script functions (2.10 11, 2.12 6, 2.21 8, 2.22 8) and behaviour tweaks
      with no body evidence. No implementation was invented for them; they stay in the targets as
      not_in_objects (2.10/2.11 349, 2.12 355, 2.21 394, 2.22 404). 2.11 names no new function and
      inherits the 2.10 set; its anchored table still has the same 11 extra names.
    - Measured (tools/sweep.py --version X, repo judge, objects from make -k):
      2.10: 309 engine / 256 matched / 53 mismatched / insn 11758/21161 / 402 targets
      2.11: 309 / 256 / 53 / 11758/21162 / 402
      2.12: 307 / 249 / 58 / 10309/21241 / 413
      2.21: 330 / 188 / 142 / 6637/17155 / 536
      2.22: 329 / 176 / 153 / 6203/17280 / 557
      All five build with zero errors (only warnings), 10/10 objects each.
    - ags221/ags222 built on the CURRENT ags220 src (another agent in-flight edits): ac.cpp now
      compiles, so the 2.20 "does not build" note in HANDOFF.md is stale. 2.20 was not re-swept.
    - DOSBox is serial and judge.py uses SHARED paths (/workspace/doswork/judge.conf, judge.bat,
      JBUILD.LOG, jdone.txt). Another agent build was running (check /proc/PID/comm) when this work
      started: wait for a free DOSBox before launching, or the two runs overwrite each other.
    - sweep.py does import the REPO tools/judge.py, not the older /workspace/tools/judge.py (the
      sys.path loop inserts _HERE last, so it ends first) - verified with sweep.J.__file__.
    - Target files named research/targets_210.json, targets_211.json, targets_212.json,
      targets_221.json, targets_222.json; raw sweeps work/sweep_210.json ... work/sweep_222.json.

53. MEASURED 2026-12-20 (UPX 5.3.1 unpack of 2.55/2.70/2.71 from the official GitHub release):
    - The release asset exists: `curl -I` on
      https://github.com/upx/upx/releases/download/v5.3.1/upx-5.3.1-amd64_linux.tar.xz -> HTTP 302
      to release-assets.githubusercontent.com, and the GitHub API lists the asset at 676336 bytes.
      Control probe on a closed port of the same hosts (https://github.com:9/, https://api.github.com:1/)
      fails with curl exit 28 (SSL connection timeout) - a bare TCP connect is not evidence (TRAPS 6).
    - Downloaded archive sha256 a559745c9de96101f77cab4a71c396556181b748fcade73e51cc5a6268dcecad;
      static upx 5.3.1 x86-64 binary (sha256 8cdbad936829094c42bec43270e94449e2e45c0dea9b263bb539b23fe63af1e1)
      installed at /workspace/toolchain/upx/upx.
    - `upx -d` unpacked all three: 501760->1134592 (2.55), 551936->1245184 (2.70), 564224->1298432 (2.71);
      4 sane sections (.text .rdata .data .rsrc) and the build string is present in each (2.55.560, 2.70.864,
      2.71.894; older build strings 2.55.559/2.55.553/2.70.856 sit inside the same images).
    - The unpacked images are Win32 PEs (MSVC, KERNEL32/USER32 imports, image base 0x400000), NOT DJGPP COFF:
      tools/extract_coff.py finds no COFF header anywhere in the file. The COFF workflow of tools/symtransfer cannot
      be fed by them (this closes TRAPS 51 for 2.55/2.70/2.71 only).
54. MEASURED 2026-12-20 (unpacked MSVC PEs: only the export chain carries names; the DJGPP sequence evidence does not exist):
    - The 55 89 e5 end rule does not hold here: 81/100/261 byte hits in the whole .text of 2.55/2.70/2.71 and none at
      export starts. Measured function starts are 8b 44 24, 56 8b 74, 8b 4c 24; 55 8b ec covers 438/2555 call targets
      in 2.55. Most functions have no frame pointer.
    - Exact normalised-instruction matching against the DJGPP base: 0/779 groups (2.54 -> 2.55), 0/572 (2.62 -> 2.70),
      1/572 (2.62 -> 2.71: my_fade_out_body_61b7c, 7-insn argument wrapper); export-anchor body similarity mostly 0.0-0.4.
      Non-export base names are therefore not re-established: 483 (2.55), 217 (2.70), 216 (2.71), left out.
    - The export registration chain IS measurable on the PE (0 bad names): 2.55 295 regs/289 fn (scAdd 0x43b549),
      2.70 701/695 (0x45c370), 2.71 774/768 (0x45dfb0); 2.70/2.71 carry C++ names (Character::AddInventory^2) with
      25/39 addresses shared by 31/46 alias names. All base export names are present (277/277, 355/355, 355/355).
    - Boundary rule used (recorded in the three reports): next anchor = next address in the resynchronised anchor set
      (measured export starts + direct-call targets), end = last ret before it; 287/289, 682/695, 757/768 ends land on
      a ret, the rest are jmp thunks ended at their last non-padding instruction.
    - Tables: ags255 308 entries/289 starts, ags270 714/664, ags271 788/723; every export anchored at its measured
      address. Addresses are PE virtual addresses (image base 0x400000). research/pe_win32_unpack.md.
55. MEASURED 2026-12-20 (2.72 has no COFF image and no DOS engine):
    - Only image is the non-UPX MSVC Win32 PE bin/ags-272/acwin.exe = unpacked_pe/ags-272__acwin.exe (1368064 bytes,
      md5 b33d6ae85a541cfe7e8b366a926ecf48, no UPX! marker, 0 COFF headers anywhere). Its PE export cluster is
      measurable (scAdd 0x461e20, 852 registrations: 846 functions, 6 objects) but that is a Win32-PE measurement,
      not the DJGPP anchored table. No ac_symbols.txt written; ags272/orig/ac_symbols_report.json records this.
56. MEASURED 2026-12-20 (the concurrency group of the sweep makes a dispatch WAIT, and the waiting run has
    ZERO jobs, so it looks like a broken dispatch):
    - The job of ags-sweep.yml has 'concurrency: {group: ags-sweep, cancel-in-progress: false}'. A second dispatch
      does NOT run in parallel: it stays 'pending' with 0 jobs created (run 50585276022 waited 25 minutes behind run
      50583823611, which was dispatched with the PRE-FIX drafter and share=2). The gate has the same shape, but its
      group is per version ('ags-gate-<version>'), so the versions DO run in parallel.
    - The fix: cancel a dispatch that is not the current configuration BEFORE the next one, and check the group with
      GET /repos/boolforge/megadaemon/actions/runs?per_page=20 (a run with 0 jobs and status pending is waiting for
      the group, not broken). The run of the gate is short (2-4 min); the run of the drafting is long (40 min).
57. MEASURED 2026-12-20 (a REASONING model spends the WHOLE completion budget on reasoning and returns NO content):
    - cerebras (qwen-3.8-27b) and nvidia (nemotron-3.5-lightning) answered 200 with the real prompt and NO content:
      the completion budget was 4096/4096, 8192/8192 and 16384/16384 reasoning tokens, zero characters of C. The lane
      was silently useless (one attempt wasted 2-50 s) and the crash was masked as a KeyError('content').
    - The fix is one field: 'reasoning_effort': 'none' (cerebras: 0.4 s and 1370 chars of C; nvidia: 9 s and 1716
      chars). groq does NOT accept 'none' (400: it wants low, medium or high), and 'low' was not measurable (the TPM
      window was saturated).
    - groq's limit is 8000 TOKENS PER MINUTE and the prompt of a real target is 4570 tokens: its completion budget has
      to be 2048 (a request of 6618) or it answers 413/429.
    - The pollinations alias 'openai-fast' resolves to 'openai/gpt-6-luna:classic', which does not exist (HTTP 400);
      the alias 'openai' answers in 0.4 s. The keyless endpoint also answers 503 when it is saturated (a failure of
      the LANE, not of the target).
