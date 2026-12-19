# AGS 2.05 under DJGPP 2.8.1 / DOSBox — measured build notes (2026-12-19)

## Environment facts (measured)
- `djrun.py` already mounts `e: = /workspace`. Long paths are NOT visible: DOSBox has no LFN,
  so `e:\\ags2_decomp\\ags205` shows up as `AGS2_D~1\\AGS205` and `dir` on the long name fails.
- A host symlink `/workspace/ags -> /workspace/ags2_decomp/ags205` IS followed by DOSBox (`e:\\ags` works).
- DOS command lines are capped at 127 chars: a 235-char `g++` line silently produced an EMPTY `out.txt`.
- `djrun.py`'s `> out.txt` captures STDOUT ONLY. GCC diagnostics go to stderr and are LOST.
  Verified: `gcc -c bad.c` (#error) through djrun -> `OUT.TXT` is 0 bytes.
- DOSBox shell has no `call`; a .bat invoked from the wrapper's run.bat replaces it (output redirect lost).
- GNU make 3.76.1 (DJGPP) STRIPS BACKSLASHES from recipe lines:
  `-I..\\deps\\allegro` reached cpp as `-I..depsallegro`. Use FORWARD SLASHES in makefiles.
- `g++.exe` from gcc 2.8.1 hardcodes `-lstdcxx`, but the shipped archive is `libstdcxx.a`
  (9-char base name -> only `LIBSTD~1.A` in 8.3) -> `ld.exe: cannot open -lstdcxx`.
  Workaround: link with `gcc` (the C driver) and pass an 8.3 copy of the archive (`d:/libstdcx.a`).

## Helper: d:\\RUN2.EXE (source d:\\RUN2.C)
`run2 <logfile> <prog> [args]` -> spawnvp(P_WAIT) with stdout+stderr dup2'ed to <logfile>.
Bypasses both the missing stderr capture and the 127-char DOS line limit (DJGPP passes args
through its transfer buffer). Its OWN command line is still 127-char limited.

Build it:
    gcc -o run2.exe run2.c

## Tree preparation
    cp -r /workspace/ags2_decomp/ags205 /workspace/doswork/ags     # d:\\ags, relative paths keep lines <127 chars

## Libraries (all in d:\\ags\\deps\\<lib>\\LIB\\)
    cd d:\\ags\\deps\\allegro
    mkdir obj
    mkdir lib
    run2 d:\\m_alleg.log make -f Makefile.dj CC=gcc                   # -> LIBALLEG.A 3,408,636 B (510 s)

    cd d:\\ags\\deps\\libamp
    mkdir obj
    mkdir lib
    run2 d:\\m_amp.log make -f Makefile.dj CC=gcc                     # -> LIBAMP.A   107,836 B

    cd d:\\ags\\deps\\jgmod
    mkdir obj
    mkdir lib
    run2 d:\\m_jgm.log make -f Makefile.dj CC=gcc OBJ_DIR=obj LIB_DIR=lib SRC_DIR=src   # -> LIBJGMOD.A 456,596 B

    cd d:\\ags\\deps\\seer
    mkdir obj
    mkdir lib
    run2 d:\\m_seer.log make -f Makefile.dj CC=gcc OBJ_DIR=obj LIB_DIR=lib SRC_DIR=src  # -> LIBSEER.A  614,466 B
    (libamp+jgmod+seer together: 184 s)

## Engine objects + link
d:\\ags\\build.mk (forward slashes!):
    CXX = g++
    CC = gcc
    INC = -I. -I../deps/allegro -I../deps/libamp/src -I../deps/jgmod/src -I../deps/seer
    LIBS = -L../deps/allegro/lib -L../deps/libamp/lib -L../deps/jgmod/lib -L../deps/seer/lib -lamp -lalleg -ljgmod -lseer
    OBJS = ac.o acdialog.o aclang.o acsetup.o cdrom32.o clib32.o lzw.o mouse32.o routefnd.o scriptrt.o
    all: ac.exe
    ac.exe: $(OBJS)
    \t$(CC) -o d:/ac.exe $(OBJS) $(LIBS) d:/libstdcx.a -lm
    %.o: %.cpp
    \t$(CXX) -c $(INC) -o $@ $<

    cp /workspace/toolchain/djgpp/lib/libstdcxx.a /workspace/doswork/libstdcx.a

    cd d:\\ags\\src
    run2 d:\\m_eng.log make -f ..\\build.mk                            # -> d:\\AC.EXE 2,344,649 B (79 s incl. link; relink 8 s)

## Which Allegro?
- `deps/allegro`  = Allegro 3.1   (flattened src/, has Makefile.dj) -> this is what the top Makefile builds.
- `deps/all3927`  = Allegro 3.9.27 (Allegro's own tree, Makefile.vc/MSVC only).
ac.cpp compiles cleanly against BOTH headers (313,671 B with 3.9.27, 312,981 B with 3.1).
The full build above uses 3.1 consistently (engine header = the header the linked liballeg was built from).

## Sanity
    run2 d:\\runac.log ac.exe
    Adventure Creator v2.05 Interpreter
    Copyright (c) 1999 Chris Jones
    ACI version 2.05.046
    INI_Lib (E154): Parse Error       (no acsetup.cfg present — expected)
    nm ac.exe -> 2,536 symbols, 1,763 ' T '
