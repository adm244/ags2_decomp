# 2.06 FULL-TREE MATCH SWEEP (baseline, 2026-12-19)

Method: `tools/sweep206.py` (uses the normalization/extraction of `tools/judge.py`).
Both sides are disassembled from the function start; object-side addresses are
classified by COFF relocation section, original-side by address; padding
(nop / `lea r,[r+0x0]` / `mov r,r`) is stripped and reported separately.

## Numbers

| metric | value |
|---|---|
| symbols in `orig/ac_symbols_resolved.txt` | 614 |
| engine functions found in the built objects | 297 |
| functions instruction-matched | **281 / 297 = 94.61%** |
| instructions inside matched functions | 21649 / 26332 = 82.22% |
| matched functions that differ only in padding encoding | 91 (`mov esi,esi` vs `lea esi,[esi]`) |
| ... of those, padding also placed in a different gap | INIreaditem, DisplayMessage |
| engine functions that MISMATCH | 16 |
| symbols with no compiled counterpart | 317 (of which 18 are type/struct symbols, rest are statically linked libc/djgpp/conio runtime) |

All-symbol denominator: 281/614 = 45.77% of the 614 names; the other 317 are not engine source (djgpp runtime / allegro / libc statically linked in the original).

Build: `make -f ..\build.mk ac.o` under DOSBox (DJGPP gcc 2.8.1) = **~35-45 s per ac.cpp compile** (measured 45.0 s / 34.2 s); full engine link adds ~8 s.

## The 16 mismatching engine functions (first differing instruction)

| # | function | object | orig insns | built insns | first diff @ | original | built |
|---|---|---|---|---|---|---|---|
| 1 | `printchar` | AC.O | 6 | 134 | 2 | `mov    eax,DWORD PTR [ebp+0x8] *(addr 0x1f83)*` | `sub    esp,0x14 *(addr 0x9f3)*` |
| 2 | `wgettextwidth` | AC.O | 41 | 40 | 36 | `imul   edx,DWORD PTR ds:0xb2eac *(addr 0x222b)*` | `mov    eax,edx *(addr 0xbf7)*` |
| 3 | `wgettextheight` | AC.O | 47 | 46 | 42 | `imul   edx,DWORD PTR ds:0xb2eac *(addr 0x22c3)*` | `mov    eax,edx *(addr 0xc87)*` |
| 4 | `wremap` | AC.O | 117 | 117 | 4 | `mov    DWORD PTR [ebp-0x4],0x0 *(addr 0x23e6)*` | `mov    DWORD PTR [ebp-0x4],0x1 *(addr 0xda2)*` |
| 5 | `load_new_room` | AC.O | 85 | 1272 | 2 | `sub    esp,0x4 *(addr 0x7823)*` | `sub    esp,0x34 *(addr 0x638b)*` |
| 6 | `fix_player_sprite` | AC.O | 97 | 97 | 5 | `mov    DWORD PTR [ebp-0x8],0x0 *(addr 0xa35a)*` | `mov    DWORD PTR [ebp-0x8],0xffffffff *(addr 0x8c66)*` |
| 7 | `draw_screen_background` | AC.O | 1021 | 1015 | 9 | `mov    DWORD PTR ds:0xc2394,0x1e *(addr 0xbf24)*` | `cmp    WORD PTR ds:0x1dc98,0x140 *(addr 0xa830)*` |
| 8 | `DisplaySpeech` | AC.O | 476 | 427 | 6 | `mov    eax,DWORD PTR [ebp+0x10] *(addr 0xecc9)*` | `cmp    DWORD PTR [ebp+0xc],0x0 *(addr 0xd52d)*` |
| 9 | `RunDialog` | AC.O | 24 | 25 | 2 | `cmp    DWORD PTR [ebp+0x8],0xffffffff *(addr 0x13e77)*` | `mov    eax,DWORD PTR [ebp+0x8] *(addr 0xf4d7)*` |
| 10 | `mainloop` | AC.O | 156 | 155 | 114 | `je     0x18944 *(addr 0x1893f)*` | `jne    16d2c <_mainloop__Fv+0x1f8> *(addr 0x16d03)*` |
| 11 | `main` | AC.O | 1833 | 1824 | 328 | `cmp    DWORD PTR [ebp-0x10],0xfffffffc *(addr 0x19b48)*` | `push   0x1721c *(addr 0x17ebc)*` |
| 12 | `draw_box` | ACSETUP.O | 200 | 200 | 56 | `push   0x1f650 *(addr 0x1f723)*` | `push   0x15ac *(addr 0xbb)*` |
| 13 | `setupmain` | ACSETUP.O | 466 | 466 | 278 | `push   0x9 *(addr 0x2099c)*` | `push   0x8 *(addr 0x131c)*` |
| 14 | `GetLanguageString` | AC.O | 28 | 28 | 9 | `je     0x21468 *(addr 0x21453)*` | `jne    1245c <_GetLanguageString__FiPc+0x30> *(addr 0x12447)*` |
| 15 | `clibfilesize` | CLIB32.O | 41 | 41 | 30 | `mov    ecx,DWORD PTR [eax+edx*1+0x328] *(addr 0x22889)*` | `mov    ecx,DWORD PTR [eax+edx*1+0x148] *(addr 0x381)*` |
| 16 | `cliboffset` | CLIB32.O | 45 | 45 | 32 | `mov    eax,DWORD PTR [eax+edx*1+0x328] *(addr 0x22931)*` | `mov    eax,DWORD PTR [eax+edx*1+0x148] *(addr 0x429)*` |

## Notes on individual mismatches

- `printchar`: the symbol table entry (8064 = 0x1f80) points at a 6-instruction setter (`mov ds:0xb2eb4,eax`); the real 2.06 `printchar` starts at 0x1f90 (8080) and the code ends at 0x21b2 (187 instructions incl. padding, 180 after pad-strip). Evaluated at 0x1f90 it still mismatches at insn 2: `sub esp,0x18` (original) vs `sub esp,0x14` (built); 180 strict orig vs 134 built. The address in `ac_symbols_resolved.txt` is off by 16 bytes.
- `draw_box` (ACSETUP.O): the only difference is a relocation classification: the original pushes `0x1f650` (inside .text) for `border_top_left`, the built object pushes its `char[]` from `.data` -> normalized `push T` vs `push G`. Same for the other border_* arrays; the instruction bytes are otherwise identical (200 insns).
- `setupmain` (ACSETUP.O): same instruction count (466), only `push 0x9` (original) vs `push 0x8` (built) at the dotextmenu call - a source constant difference.
- `clibfilesize` / `cliboffset` (CLIB32.O): struct field displacement differs (`+0x328` vs `+0x148` in both, i.e. the clib entry layout differs between 2.06 and the 2.05 source).
- `wgettextwidth` / `wgettextheight`: original has `imul edx,DWORD PTR ds:0xb2eac` (font scale), built has `mov eax,edx` - 2.06 added scaling.
- `wremap` / `fix_player_sprite`: local initial constant differs (0 vs 1; 0 vs 0xffffffff).
- `mainloop`, `GetLanguageString`: `je` vs `jne` - inverted branch.
- `load_new_room`: original function at the transferred range is 85 insns; built is 1272 - 2.06 source differs structurally.
- `DisplaySpeech`, `main`, `wgettextwidth`, `wgettextheight`, `RunDialog`: body changes (2.06 code differs from the 2.05-derived source).

## Where the source lives (for the accept loop)

Drafts target functions defined in `wgt2allg.h` (most w*), `acroom.h`/`compress.cpp` (room/file helpers) and `ac.cpp` (INI*, main, ...), all compiled into AC.O (ac.cpp includes the headers; the other .cpp files define WGT2ALLEGRO_NOFUNCTIONS).


## ACCEPT LOOP — 36 CI drafts (`work/parasite/ci37/*.c`)

Tool: `tools/accept_loop.py` (private DOSBox build tree `d:\acc206`, ac.cpp compiled per attempt).
Drafts applied per function: 12 per compile, compile errors isolated by mapping compiler
error lines back to the substituted blocks (bisection for the remainder).

| outcome | count |
|---|---|
| compile error | 32 |
| compiled but MISMATCH (rejected) | 4 |
| exact match (LANDED) | 0 |

Of the 36 draft targets, 32 functions were already instruction-matched and 4 were
mismatching (printchar, wgettextwidth, wgettextheight, wremap). All 4 drafts for the
mismatching functions failed to compile, so the accept loop landed nothing and the
match percentage is unchanged: **281/297 = 94.61 %** before and after.

The 4 drafts that compiled (all for already-matching functions) all regress the match:

| draft | first diff @ | original | built from draft |
|---|---|---|---|
| INIeof | 4 | `jge 0x67c4` | `jle ...` |
| add_to_eventblock | 6 | `mov edx,[ebp+0x8]` | `sub eax,0xffffff80` |
| encrypt_text | 2 | `sub esp,0xc` | `sub esp,0x8` |
| freemessage | 3 | `push ebx` | `mov DWORD PTR [ebp-4],0x0` |

Measured build time: `make -f ..\build.mk ac.o` = **33-46 s** per ac.cpp compile
(avg 31.9 s over 6 builds); the 4-candidate verification took 37.9 s. All candidate
functions compile into AC.O (ac.cpp includes wgt2allg.h / acroom.h / compress.cpp),
while `src/*.cpp` other than ac.cpp define WGT2ALLEGRO_NOFUNCTIONS.

### Traps found while building this loop
- `make` has NO header dependency tracking: functions live in `wgt2allg.h` and
  `acroom.h`, so rebuilding after a header edit silently said "`ac.o` is up to date"
  in 0.6 s. The loop deletes AC.O before every compile to force a real build.
- `judge.py` caches the object symbol table per path (`_obj_sym_cache`); after a rebuild
  the offsets shift, so the cache MUST be cleared or the wrong address is compared.
- Another agent runs `judge.py ... --rebuild` on the shared `/workspace/doswork/ags206`
  tree; the accept loop uses a private copy `/workspace/doswork/acc206` to avoid races
  (the shared tree is currently in sync with the repo again).
