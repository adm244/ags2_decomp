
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

