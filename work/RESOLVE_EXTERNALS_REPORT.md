# resolve_externals.py - external / call-target resolution for stripped DJGPP COFF images

Tool: `/workspace/tools/resolve_externals.py`
Validation harness: `/workspace/work/validate_externals.py`
Artifacts: `/workspace/work/val/` (reports, added symbol lists, validation log, merged lists)

## Usage

```
resolve_externals.py --image <engine.coff> --symbols <known_symbols.txt>
    --candidate <object.o|archive.a> [--candidate ...]
    [--type-archive <archive.a>]... [--report report.json]
    [--out-symbols added_symbols.txt] [--min-score 0.55] [--quiet]
```

Example (2.06 with the recompiled 2.05 ac.cpp object and the DJGPP libc):

```
python3 /workspace/tools/resolve_externals.py \
  --image /workspace/ags2_decomp/ags206/orig/ac.coff \
  --symbols /workspace/ags2_decomp/ags206/orig/ac_symbols.txt \
  --candidate /workspace/work/ags205/obj/AC.O \
  --candidate /workspace/toolchain/djgpp/lib/libc.a \
  --report /workspace/work/val/report_206_with_libc.json \
  --out-symbols /workspace/work/val/added_206_with_libc.txt
```

## Method

1. Engine `.text` is disassembled once with
   `objdump -d --no-show-raw-insn --disassembler-options=intel`; every direct
   `call <numeric>` is collected. Sites whose target is inside a known symbol's
   `[start,end]` are skipped. Known symbol starts that the linear sweep
   mis-decodes (79 of 348 in 2.05) are additionally disassembled per range.
2. Engine instructions are normalised with `symtransfer.normalise()` imported
   from `/workspace/tools/symtransfer.py` (text address -> `T`, other address ->
   `G`, immediates < 0x1000 kept verbatim). NOP-equivalent padding spellings
   (`nop`, `mov esi,esi`, `lea esi,[esi]`, `lea esi,[esi+0x0]`, `xchg`) are
   canonicalised and removed.
3. Candidate objects (and members of `.a` archives) are COFF-parsed directly;
   every `.text` relocation is patched to a sentinel: code relocations ->
   an address inside the image's `.text` range (`T` after normalise), data
   relocations -> an address outside it (`G`). Undefined symbols are typed as
   code/data using the type database built from the candidate objects plus
   the DJGPP archives (libc/libm/libgpp/libstdcxx). The patched copy is
   disassembled and each candidate function body (symbol start .. next symbol,
   truncated at its last `ret`) is normalised with the SAME normalise call and
   the SAME text_vma/text_size as the engine side. Functions emitted as COFF
   C_LABEL (scl 6) with underscore names (GCC deferred inlines and global
   constructors such as `___10GameStruct`) are included; inner labels (L49,
   LC0) are excluded.
4. Matching: exact full-body equality against the engine window prefix
   (early-exit at the last `ret`), else a 3-gram vote + length/multiset
   prefilter + difflib sequence similarity (minimum 0.80) with residual
   differences. Ties between distinct candidate names reduce the score.
   Score = quality * min(1, n_insns/4) / n_distinct_names_tied; accepted when
   score >= 0.55 and (exact or quality >= 0.80).

Report: JSON with `targets` (one per unresolved target: resolved name, raw
mangled symbol, candidate source, confidence, evidence with matched
instruction count + residual diffs + alternates) and `call_sites` (every
call-site address in the image whose target was not covered by the known
symbol list, with the resolution or `unresolved`).

## Validation on 2.05 ground truth (hidden subset)

Protocol: the 348 known 2.05 symbols are the ground truth. A random subset of
80 is hidden (seeds 205/206/207), and the resolver runs against the recompiled
2.05 object `/workspace/work/ags205/obj/AC.O` (252 candidate functions after
adding the C_LABEL functions). Hidden symbols whose function exists in AC.O
are the "in-candidate" set; the rest belong to translation units not yet
compiled (acdialog, acsetup, cdrom32, Clib32, lzw, mouse32, routefnd,
scriptrt).

Measured (see `/workspace/work/val/validation_log.txt`):

| run | hidden targets | in-candidate | recovered (correct name) | recovery in-candidate | recovery overall | accepted resolutions | verifiably wrong | FPR |
|---|---|---|---|---|---|---|---|---|
| n80 seed 205 | 58 | 36 | 35 | 35/36 = 97.2% | 35/58 = 60.3% | 59 | 2 | 2/37 = 5.41% |
| n80 seed 206 | 55 | 36 | 36 | 36/36 = 100.0% | 36/55 = 65.5% | 58 | 1 | 1/37 = 2.70% |
| n80 seed 207 | 54 | 35 | 35 | 35/35 = 100.0% | 35/54 = 64.8% | 58 | 2 | 2/37 = 5.41% |
| all 348 hidden | 254 | 166 | 163 | 163/166 = 98.2% | 163/254 = 64.2% | 187 | 2 | 2/165 = 1.21% |

The 2 "verifiably wrong" resolutions in the all-hidden run are both explainable
and are NOT wrong function matches:
* `getlong` (0x31ed0, scriptrt.cpp) -> `fget_long` (ac.cpp): the two functions
  are instruction-identical (16/16). scriptrt.o is not built yet, so the tie
  cannot be seen. When another identical-code candidate is present the tool
  ties them and drops the score below threshold (demonstrated by
  `wtexttransparent` vs `wtextbackground`, and with libc.a by `run_setup`).
* `GameStruct` (0x1a964) -> `OriGameStruct`: the symbol list's `GameStruct`
  label is on the 47-instruction constructor that is exactly
  `___13OriGameStruct` in the recompiled object; the derived 12-instruction
  wrapper (0x1a9ec, not in the symbol list) resolves to `___10GameStruct`.

In-candidate misses in the all-hidden run: 2 (0.5 confidence ties:
`wtexttransparent`/`wtextbackground` and `GetCursorMode`/twin), plus the
GameStruct label case above. The other 88 hidden targets are in translation
units without a built candidate object (unresolved by design).

Cross-version check: hiding 80 of the 263 2.06 symbols and matching against
the 2.05 AC.O object recovered 38/38 in-candidate (overall 38/57 = 66.7%);
its 3 "verifiably wrong" entries are name collisions with the 2.06 known list
(`run_setup`, `GameStruct`, `fget_long`; see below).

## 2.06 result

Command: see Usage. Against the 263-symbol 2.06 list
(`/workspace/ags2_decomp/ags206/orig/ac_symbols.txt`):

* candidate AC.O only: 10908 call sites, 802 already known, 12 out-of-text,
  1108 unresolved targets; **61 resolved** (53 exact + 8 modified/fuzzy);
  1 below threshold; 1046 unresolved.
  Wrote 53 exact symbols -> `/workspace/work/val/added_206_symbols.txt`.
* candidates AC.O + libc.a: **365 resolved** (351 exact + 14 fuzzy);
  45 below threshold; 698 unresolved.
  Wrote 351 exact symbols -> `/workspace/work/val/added_206_with_libc.txt`.
  Independent spot check: the INIerror call site at 0x9ff20 resolves to
  `printf` and 0x9ff48 to `exit` (ac.cpp INIerror calls printf then exit(10));
  the wsetmode call at 0x9f020 resolves to `int86` (1.0, exact).

Merged lists:
* `/workspace/work/val/ags-206_symbols_resolved.txt` (263 known + 53 exact = 316)
* `/workspace/work/val/ags-206_symbols_resolved_with_libc.txt` (263 + 351 = 614)

Known-list discrepancies discovered by the collision detector in the 2.06 list:
* `RunDialog;81524` (0x13e74) is not RunDialog; the real 2.06 RunDialog is
  0x10d88 (matches AC.O `_RunDialog__Fi` 25/25 and 2.05 RunDialog 0x1060c).
* `run_setup;661408` (0xa17a0) is a 5-instruction wrapper that calls 0xa1700;
  the real 2.06 run_setup is 0x18ad0 (5/5, calls 0x2056c = 2.06 setupmain, as
  2.05 run_setup 0x17c3c calls 0x1f48c = setupmain).
* `GameStruct;113220` is the OriGameStruct constructor; the GameStruct wrapper
  is 0x1bacc (12/12).
* 0x32ff8 is scriptrt's `getlong` (identical to fget_long); `getlong` is
  absent from the 2.06 list.

## Known limitations / pending

* Library candidates for liballeg.a / libjgmod.a / libamp.a / libseer.a are
  NOT built yet (ags205/lib and ags205/deps/*/lib empty at run time), so
  Allegro/JGMOD/libamp/SeeR functions in the engine remain unresolved.
  Only AC.O (ac.cpp) and the toolchain's DJGPP libc.a were used.
* Only AC.O exists for the engine's own translation units; acdialog.cpp,
  acsetup.cpp, cdrom32.cpp, Clib32.cpp, lzw.cpp, mouse32.cpp, routefnd.cpp,
  scriptrt.cpp have no compiled object, which is why 88 of the hidden 2.05
  targets had no candidate.
* Switch jump tables embedded in `.text` decode differently on the two sides
  (their 4-byte table entries are addresses with different values). Functions
  dominated by such a table can fall below the fuzzy threshold
  (e.g. libc `int86`). Small tables are handled by the fuzzy path with
  residual evidence (e.g. `run_graph_commandlist` was recovered at 0.861,
  483/561 instructions, 2 residual blocks).
* Identical machine code in two functions cannot be distinguished by signature
  alone. With both candidate objects present the tool reports a tie and
  refuses to accept (score below threshold); with one of them missing the
  surviving identical candidate is accepted at full score (measured:
  getlong -> fget_long).
* Functions shorter than 4 instructions are capped by the support factor
  (score <= n/4), so 1-instruction thunks are never accepted.
* The tool reads the engine with a linear disassembly sweep plus per-range
  disassembly of known symbol starts that the sweep mis-decodes; call sites
  inside unknown functions in regions where the sweep desyncs on data could
  be missed (measured 12 of 2074 call sites in known 2.05 function ranges
  were recovered only by the per-range pass).
