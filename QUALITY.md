# QUALITY — the code-quality standard for the AGS 2.x decompilation

This repository rebuilds the Adventure Game Studio 2.x engines so that DJGPP
GCC 2.8.1 reproduces the original instruction stream **instruction for
instruction**. That oracle does not relax the quality bar: the source must be
the most readable, most maintainable and best-structured form of the engine we
can write, and every freedom we take must be a freedom the original compiler
actually leaves us.

This file is the standard. It is written so that a contributor can check their
work without a compiler wherever possible (the mechanical half is
`tools/quality_check.py`) and with the gate wherever the change could touch
codegen.

---

## 0. The rule above all others: the gate decides

A change enters `src/` only when **all** of the following hold:

1. the tree still compiles with the original compiler (DJGPP 2.8.1 inside
   DOSBox, `tools/judge.py`);
2. `tools/judge.py` (or the full `tools/sweep.py`) reports **MATCH** for every
   anchored function the change could affect: the normalized instruction
   streams are identical (branch/call targets inside `.text` normalize to `T`,
   data addresses to `G`, immediates below `0x1000` stay verbatim, padding
   differences are reported separately and never hidden);
3. `python3 tools/quality_check.py <paths>` exits 0 for the files touched (or
   the remaining findings are stated in the commit message).

If a change looks cleaner but breaks the match, **revert it**. Never justify a
mismatch, never hide a difference behind a normalization, never move a constant
so the numbers agree. When a style change does alter codegen, record the
measurement in `TRAPS.md` — that is the list of freedoms the original compiler
did not have.

The accepted working loop for any edit to `src/`:

    python3 tools/quality_check.py ags206/src        # static rules
    python3 tools/judge.py <function> --version 2.06 # the gate
    python3 tools/sweep.py --version 2.06 --json ... # the whole tree

One DOSBox at a time. If another agent holds it, wait (`/proc/<pid>/comm`,
state != `Z`); never kill a process you did not start and never start a second
DOSBox.

---

## 1. Naming

**N1 — Functions.** A function defined in `src/` carries its original name.
The original name is evidenced by one of:

- the anchored symbol table of the version (`orig/ac_symbols.txt`, or
  `orig/ac_symbols_resolved.txt` in 2.06) — cite it as
  `// anchor: orig/ac_symbols_resolved.txt <name> 0x1234..0x1250.`;
- the measured export table (`orig/ac_exports*.txt`) when the function is a
  script export;
- an anchored entry of **another** version's table (the 2.00-2.05 tables cover
  the dialog system, for example);
- a measured address in the comment for a helper known only by address:
  `helper_0x<hex>`, with the address cited in its comment;
- an explicit provenance comment when the name comes from the upstream source
  and no table covers the file.

A function that exists only in our source is `lower_snake_case` and says why
it exists. A function name that is neither anchored nor evidenced is a
`naming-function` finding.

**N2 — Variables and parameters.** `lower_snake_case`; no single-letter names
except loop counters `i`, `j`, `k`; no abbreviations that need a decoder
table. Renaming a local or a parameter is free: the gate proves it did not
move a stack slot in a way that shows in the instruction stream (measured, see
`work/quality/QUALITY_MEASURE.md`). Renaming a function is not free while it
is anchored (the gate looks the symbol up by name).

**N3 — Struct fields.** The exact measured field name when the offset was
measured (`play.inv_numorder`, `game.numinvitems`). A field that is honest
filler is `unknown_<hex offset>` (or `unknown_<purpose>`), declared as a
`char[]`, with the offset and the reason on the same line. Never invent a
plausible name for an unmeasured field.

**N4 — Constants.** `UPPER_SNAKE_CASE`, one definition, in the narrowest
header that both users can include (`cdrom32.h` for the MSCDEX constants).
A bare literal in an expression is a magic number; a named constant is not.
`#define` names that mirror an API (MSCDEX function numbers, BIOS calls) say
which API in the comment.

**N5 — Files.** Lowercase ASCII, `.cpp` for a translation unit, `.h` for a
header; one compilation unit per original object (`ac.cpp` is the `AC.O`
object, `cdrom32.cpp` is `CDROM32.O`, ...). The file name must match the
object name in `build.mk`. No capital letters (`Clib32.cpp` was renamed to
`clib32.cpp`).

---

## 2. Comments

**C1 — File header.** Every `.cpp` and `.h` opens with a comment block of at
least two prose lines that names the file, its purpose, the version and the
reference image (`orig/ac.coff`). Upstream headers written by Chris Jones stay
in place and are marked *verbatim* when kept. `tools/quality_check.py` decides
this mechanically: the leading comment region (comments and blank lines before
the first directive or declaration) must contain at least two non-empty lines.

**C2 — Comments explain intent and why.** A comment never restates the code
(`// increment i`). It states the purpose of the block, the invariant, the
measured fact, or the trap the next reader would otherwise walk into.

**C3 — Every non-obvious constant, offset or magic number carries the
measured evidence that justifies it.** The evidence is a comment that cites
one of:

| marker | meaning |
|---|---|
| `measured 0x1754e: mov BYTE PTR [edx+eax*1+0x135c],1` | the instruction in the original that fixes the value |
| `anchor: orig/ac_symbols.txt <name> 0x1234..0x1250` | the anchored symbol table entry |
| `spec: INT 2Fh AX=1500h` | a named external specification (MSCDEX, BIOS, ...) |
| `see work/...` or `see TRAPS 48` | the report that records the measurement |
| `2.20:` | a version note tied to a measured delta |

The evidence must be in the comment text near the number (the same line or the
comment block above it), never in the code token itself: a number does not
document itself. Bit masks written with `&`/`|` and constants bound to an
`UPPER_SNAKE_CASE` name are not magic numbers; a bare `0x1500` in an
expression is.

**C4 — Verbatim text.** Strings that the engine tests or prints and that
differ from the obvious spelling (the upstream typos `SetTAlkingColor`,
`SetBackgrondFrame`, `!SetSoundVolume` in `SetMusicMasterVolume`) are kept
byte for byte and marked `verbatim` in a comment. Never "fix" one.

**C5 — TODO/FIXME/XXX/HACK only with a reference** (`issues/NNN`, `TRAPS N`,
`work/<report>`, a URL or a `[KEY-NNN]` ticket). A TODO without a reference is
a `todo-without-reference` finding. A stale TODO that the code has since
resolved is deleted, not reworded.

---

## 3. Forbidden patterns

**F1 — Silent semantic stubs.** A function whose body is empty or is a bare
`return <constant>;` must say *why* in a comment: the measured reason, the
specification, or the platform role. `libamp.cpp` is the Win32 compatibility
layer (not compiled by `build.mk`; the DOS build links the real libamp) and
every entry point says so. A stub whose reason is undocumented is a
`stub-without-evidence` finding.

**F2 — Invented identifiers.** `var_NN`, `sub_XXXX`, `dword_XXXX`, `DAT_XXXX`,
`FUN_XXXX`, `LAB_XXXX`, `loc_XXXX`, `unk_*` are draft placeholders and are
forbidden in `src/`. A helper known only by address is `helper_0x<hex>` and
must cite its address (N1). `unknown_*` is allowed only in headers, only as a
`char[]`, and only with an offset comment (N3).

**F3 — Untyped declarations.** Every function has an explicit return type;
every local has an explicit type. Implicit `int` (K&R) definitions are a
`untyped-declaration` finding.

**F4 — Raw addresses without provenance.** An address of the original image
in code (`*(int *)0xc0298`, a literal `>= 0x10000`) is a `raw-address`
finding until the comment names the anchored symbol or the instruction it
comes from. The same holds for pointer casts that encode an offset into a
measured struct: name the offset or cite the instruction.

**F5 — Duplicate constant definitions.** A value-bearing macro is defined in
exactly one file per version. A feature flag with an empty body
(`WGT2ALLEGRO_NOFUNCTIONS`) and a guarded fallback (`#ifndef TRUE`) are not
duplicates. The MSCDEX flags lived in both `ac.cpp` and `cdrom32.cpp`; they
now live once in `cdrom32.h`. Two macros with the same name and different
values in the same version are a defect, not a coincidence: `MAXCONTROLS`
became `MAX_DIALOG_CONTROLS` in `acdialog.cpp` where it meant 20 while
`acroom.h` meant 60.

**F6 — Duplicated helper bodies.** Two functions with the same normalized body
of meaningful size are a `duplicate-helper` finding unless both are anchored
original symbols (then both must exist: the gate compares them by name).

**F7 — Tabs.** Indentation is spaces. A tab in code (outside comments) is a
`tab-in-code` finding.

---

## 4. Style conventions

- Two-space indentation; braces on the same line as the statement
  (`if (x) {`, `void f() {`), matching the upstream tree.
- One declaration per line where a type or a measured size matters; grouping
  declarations that share a type is allowed when they share a purpose.
- Declaration order is **not** free: the original compiler assigns stack slots
  in declaration order. Swapping `int want_horiz=1,useloop=0;` changes
  `[ebp-0x4]`/`[ebp-0x8]` and breaks the match (measured: `fix_player_sprite`,
  TRAPS 52). Moving a declaration to the top of the same block is free
  (measured: `update_invorder`).
- Comments are American English, in the present tense, sentence case, and end
  with a period.

---

## 5. Directory layout per version

    <version>/                 one tree per engine version (ags200 .. ags250)
      orig/                    MEASURED REFERENCE MATERIAL - read-only evidence
        ac.coff                the original linked image (unpacked, normalized)
        ac_symbols*.txt        anchored symbol tables (name;start;end, decimal)
        ac_exports*.txt        measured script exports and registration order
      src/                     GATE-PASSING SOURCE - the only code that compiles
      deps/                    build dependencies (headers and archives)
      Makefile*, build.mk      the original build description
      README.md, STATUS.md     what the version is and what is measured

    work/                      REPORTS and measurement logs - never compiled
      quality/                 the quality measurements and gate evidence
      ...                      per-version sweep results and deltas
    tools/                     scripts (judge.py, sweep.py, quality_check.py, ...)
    docs/, research/           provenance documents and measured tables
    recovered/                 recovered historical builds (not source)

Rules that follow from the layout:

- Nothing in `orig/` is ever edited. A wrong `orig/` file is a measurement
  bug: re-measure it, do not patch it.
- `work/` may hold any number of reports, logs and JSON dumps; they are never
  compiled and never imported by `src/`.
- A report that justifies a constant, a delta or an exclusion lives in
  `work/` or `research/` and is cited by path from the comment that uses it.

---

## 6. Applying the standard

1. Run the mechanical half:
   `python3 tools/quality_check.py ags206/src ags220/src` (add `--json
   work/quality/report.json` for a machine-readable copy). It never modifies a
   file. Exit 0 = clean, 1 = findings, 2 = usage error.
2. Make the change in the smallest unit you can prove: a comment, a name, a
   named constant of the same value.
3. Run the gate on the affected functions, then the full sweep of the version.
4. If the gate reports a mismatch that the style change caused, revert and add
   the measurement to `TRAPS.md` (with the instruction pair and the address).
5. Commit with explicit paths (never `git add -A`), one concern per commit.

The checkable rules are the ones `tools/quality_check.py` implements:
`file-header`, `naming-file`, `naming-function`, `magic-number`,
`raw-address`, `invented-identifier`, `untyped-declaration`,
`stub-without-evidence`, `todo-without-reference`, `duplicate-macro`,
`duplicate-helper`, `tab-in-code`.
