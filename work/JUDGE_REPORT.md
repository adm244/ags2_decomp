# AGS 2.06 acceptance oracle — build status, feature verdicts, judge behaviour

Date: 2026-12-19.  Repo /workspace/ags2_decomp (branch pre250, head 1479b4b, feature commit 6cab7c6).
Toolchain: DJGPP GCC 2.8.1 + binutils 2.7a, DOSBox-Staging 0.83.1, build tree /workspace/doswork/ags206.
(source changes made in the repo for this task: **none**; `git status --porcelain -- ags206/src` is empty.)

## 1. Build status: OK

```
cd d:\ags206\src
run2 d:\m_eng.log make -f ..\build.mk        # via /workspace/work/run_dos.py /workspace/work/b206.txt
```

* 10 objects built in d:\ags206\src (AC.O 318,408 B, ACDIALOG.O, ACLANG.O, ACSETUP.O, CDROM32.O,
  CLIB32.O, LZW.O, MOUSE32.O, ROUTEFND.O, SCRIPTRT.O).
* Link: `gcc -o d:/ac.exe ... -lamp -lalleg -ljgmod -lseer d:/libstdcx.a -lm` -> `d:\AC.EXE` 2,348,949 bytes.
* Compiler diagnostics in M_ENG.LOG: **none**.  Full rebuild (10 objects + link) ~95 s, single ac.cpp ~35–45 s.
* Dependencies: **identical to 2.05** (allegro 3.1, libamp, jgmod, seer — no new libraries, no Makefile change).
  The three features compile without any source fix.

## 2. Match status of the three features (judge verdicts)

| feature | function(s) matched | verdict | evidence |
|---|---|---|---|
| WAV background music (new `wavptr` global, newmusic/stopmusic/update_music_volume) | `newmusic` 156/156 insns, `stopmusic` 36/36, `update_music_volume` 49/49 | **MATCH** (all three) | `_wavptr` present in AC.O (.bss 0x29af0). Padding differs only in encoding (`mov esi,esi` vs `lea esi,[esi]`), reported separately. |
| letterbox (`game.options[13]`) in `main` | letterbox block target insns 983..1070 (0x1a870..0x1aa33) | **MATCH** (block) | Built block at 0x18bc0: `cmp BYTE PTR ds:0x1de3b,0x0` (options[13]), 200->240 (`0xc8`->`0xf0`) and 400->480 (`0x190`->`0x1e0`), fallback set_gfx_mode + create_sub_bitmap. `main` as a whole reports only 5 differing regions, all before target insn 683; target 683..1833 / built 674..1824 are a 1151-insn identical suffix that contains the letterbox block. |
| mainloop `setevent(EV_RUNEVBLOCK,EVB_ROOM,0,7)` (ac.cpp:3923) | instruction present | **present**; `mainloop` overall **MISMATCH** | Built mainloop at 0x16ca5: `push 0x7; push 0x0; push 0x2; push 0x2; call _setevent__Fiiii` — the feature is there. The single mismatch is at normalized insn #114: original `cmp ds:play.bg_frame_locked,0; je T; jmp T` (3 insns) vs built `cmp ds:…,0; jne T` (2 insns); 156 vs 155 insns. This is the pre-existing `else if (play.bg_frame_locked==0)` shape at ac.cpp:3930–3935, **not** the setevent edit (the 2.05 source has no bg_frame_locked at all). |
| run_animation_stage character addressing (objects 100+n) | — | **MISMATCH** | target 0x8cde..0x90c4 = 308 insns (999 B) vs built 313 insns (1013 B). Single region: target insns 14..20 vs built 14..25. |

### The one real feature-level mismatch: run_animation_stage

```
 13  0x8d02  cmp DWORD PTR [eax+0xc],0x62      | 0x76ca  cmp DWORD PTR [eax+0xc],0x62
>>14 0x8d06  jle 0x8d1c                       | 0x76ce  setg dl
 15  0x8d08  mov eax,[ebp+0x8]                | 0x76d1  movzx eax,dl
 ...
 (orig continues) cmp [eax+0xc],edx; jge T    | (built) setl cl; movzx edx,cl; and al,dl; test al,al; je T
```

The built code comes from the expression written in the feature commit:
`(stage->object>=MANOBJNUM) & (stage->object<game.numcharacters+100)` — bitwise `&`
makes GCC 2.8.1 emit `setcc`/`and`/`test` (313 insns). The original is the branch form
(`&&` or nested ifs): `cmp … jle` then `cmp … jge` (308 insns). Changing `&` to `&&` in
ac.cpp (run_animation_stage) is the expected fix; the other 307 instructions of the function
(including the `chin` logic) already match. This expression **was introduced by 6cab7c6**
(it replaced `if (stage->object==MANOBJNUM) ;`), so it is the only feature-attributable diff.

### Other mismatches in `main` (not from the three features)

`main` target 0x194fc..0x1ba42 (1833 insns) vs built `_main` 1824 insns; 5 differing regions,
all outside the letterbox block:

1. target insns 328..334 (0x19b48..0x19b5b) absent in built: `load_game_file` error handling —
   original calls `DisplayAlert` three-way on `ee` == -1 / -4 / other; shipped source has
   `printf` two-way (-1 / else) plus an "Error ST02" path.
2. regions at target insns 655..658, 666..670, 675 and 678..682: `usetup.screenres`-driven scrnwid/scrnhit, `sxmult`/`symult` and a
   `something++` store to 0xb2eac — different temp-slot ordering / missing increment in the
   2.05-derived reconstruction of ac.cpp:4188–4202.

Both are pre-existing reconstruction differences, independent of the letterbox/music edits.

## 3. The judge: /workspace/tools/judge.py

```
python3 /workspace/tools/judge.py <name> [--range 0xSTART-0xEND] [--json] [--quiet]
                                  [--context N] [--rebuild] [--no-build]
```

* `<name>`: internal name from orig/ac_symbols.txt, a script export name, or a mangled name.
* Rebuilds through DOSBox only when an object is missing or older than its source
  (`--rebuild` forces, `--no-build` skips); logs to /workspace/doswork/JBUILD.LOG.
  Prints a NOTE to stderr if `ags206/src` has uncommitted changes at build time.
* Target range resolved from `--range`, then /workspace/tools/judge_symbols_206.json
  (run_animation_stage, newmusic — missing from ac_symbols.txt), then ac_symbols.txt,
  then research/export_chain.json. Because several ac_symbols.txt ends are stale
  (e.g. mainloop 0x189c2 vs real 0x189e8), the end is measured by a reachability walk on
  the original .text and the correction is printed in `notes`.
* Object side: symbol lookup by internal name or via the `aliases` map in
  judge_symbols_206.json (PlayMusic->newmusic, CDAudio->cd_player_control, …);
  code end found by reachability (DJGPP keeps string data in .text, trimmed off and noted).
* Normalization: branch/call target or address inside .text -> `T`; address into
  .data/.bss/.rdata -> `G`; other immediates (below 0x1000 or outside the image) kept
  verbatim. On the object side the T/G decision is driven by the COFF relocation symbol's
  section (own object, other engine objects, archives cached in
  /workspace/doswork/judge_archive_syms.json), not by the raw number, because a relocatable
  object's offsets collide with small constants. Bracket contents and negative
  displacements are excluded from the value rule.
* Padding: `nop`, `lea r,[r+0x0]`, `mov r,r` are removed before comparison and reported
  separately — encoding histogram, in-function/outside split, per-gap byte differences and
  whether the gap layout is the same. Padding never causes MISMATCH.
* Output: MATCH/MISMATCH header, ranges and instruction counts, first difference with a
  context table, differing regions, padding report, notes, unified normalized diff.
  Exit code 0 = match, 1 = mismatch, 2 = error (unknown symbol / bad range / build failure).

### Known good (MATCH): newmusic

```
$ python3 /workspace/tools/judge.py newmusic --no-build --quiet
MATCH newmusic (156 insns)
```
target 0x12898..0x12af6, 156 insns / 607 bytes; AC.O `_newmusic__Fi` 156 insns / 607 bytes;
padding encodings differ (`mov esi,esi` x2 vs `lea esi,[esi]` x2) but the gap layout is the same.
Also MATCH: is_valid_object (20), stopmusic (36), update_music_volume (49), atexit_handler (15),
process_event (123), update_stuff (691), SetGlobalInt, Display, vga256, wsetmode, INIreadint, …

### Known bad (MISMATCH): run_animation_stage

```
$ python3 /workspace/tools/judge.py run_animation_stage --no-build
MISMATCH  run_animation_stage
  target : judge_symbols_206.json  0x8cde..0x90c4  308 insns  (999 bytes)
  object : AC.O  _run_animation_stage__FP15AnimationStruct  313 insns  (1013 bytes)
  first difference at normalized instruction #14
   12   0x8cff     mov    eax,DWORD PTR [ebp+0x8]     | 0x76c7     mov    eax,DWORD PTR [ebp+0x8]
   13   0x8d02     cmp    DWORD PTR [eax+0xc],0x62    | 0x76ca     cmp    DWORD PTR [eax+0xc],0x62
>> 14   0x8d06     jle    0x8d1c                      | 0x76ce     setg   dl
   15   0x8d08     mov    eax,DWORD PTR [ebp+0x8]     | 0x76d1     movzx  eax,dl
   16   0x8d0b     mov    edx,DWORD PTR ds:0xb8e08    | 0x76d4     mov    edx,DWORD PTR [ebp+0x8]
  length differs: target 308 insns, object 313 insns
  differing regions: 1
    replace  target insns 14..20 (0x8d06..0x8d17)  built insns 14..25
  padding: differs (reported separately, not counted as a code mismatch)
  notes  : 1 trailing non-code instructions (data after the function) ignored
```
plus the normalized diff (`-jle T … +setg dl …`) and the padding gap report.

### Error paths

* unknown name -> `ERROR …` + exit 2; bad `--range` -> `ERROR …` + exit 2.
* `--rebuild` forces a clean compile of all 10 objects + link (~95 s), log /workspace/doswork/JBUILD.LOG.

## 4. Sanity check of the method

The same judge run on the 2.05 tree object (d:\ags\src\AC.O, built from ags205 sources) vs the
2.05 original: `mainloop` matched 142/142 instructions — the normalization/padding handling
reproduces a known-good function, and the 2-byte pad 89 f6 vs 8d 36 is the only encoding
difference, as the previous 2.05 report said.
