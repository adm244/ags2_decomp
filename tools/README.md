# Methodology kit

## Where to start

* **The gate**: `judge.py` is the canonical judge (normalisation, extraction,
  comparison). It is merged into the sweep drivers; do not replace it with a
  copy from outside the repository.
* **The sweep**: `sweep.py` (and `sweep206.py`, `sweep207.py`) runs the full
  tree of a version through the judge and writes the per-symbol verdicts.
* **Traps**: `TRAPS.md` is the measured failure log - read it before acting.
* **Per-version status**: `../STATUS.md` is generated from the measured JSON by
  `status_report.py` (`python3 tools/status_report.py --check` guards it against
  drift); `../STATUS_MEASURED.md` and `../work/README.md` carry the long-form audit.
* **Research outputs**: `../research/README.md` (export chain, deltas, hidden bodies).
* **Deduplication and accept loop**: `accept_loop.py`, `second_pass.py`,
  `resolve_externals.py`, `parasite.py` / `parasite_bulk.py`.
* **DOSBox-free COFF disassembler**: `disasm_coff.py` wraps `llvm-objdump`
  on a temporary pruned copy of `<version>/orig/ac.coff` (never mutates
  originals), annotates calls and `.data` strings, flags duplicate symbols
  (`--duplicates`), and diffs normalized instructions across versions (`--diff`).
* **CI / fleet**: `ci_tree.py`, `harvest_ci.py`, `merge_ci.py`, `lanes/`
  (`build_queue.py`, `queue_runner.py`, `gate_draft.py`, `provision_all.sh`,
  `install_megadaemon.sh`, `fleet/`).

## Pipeline

These scripts reproduce the pipeline used to bring a new AGS 2.x version into
the project: acquire the original engine, recover a usable image from it, and
recover function identity from the previous version.

## 1. Acquire the originals

    python3 tools/drive_crawl.py <folder_id> 2          # map a public Drive folder
    python3 tools/drive_fetch_engines.py                # download every engine .exe

## 2. Recover a usable image

DOS engines ship packed; the shipped file is not the image the project matches
against.

* **2.00 - 2.4b** are packed with **djp 1.07** (ML1050, LZO 1.04).  The file is
  `go32stub` + a small DJGPP loader whose `.data` holds the LZO1X stream.
  `lzo1x.py` implements the decompressor; `djp_unpack.py` locates the blob and
  writes the image.
* **2.50+** are packed with **UPX** (`upx -d`).
* `extract_coff.py` strips the DOS stub from an unpacked executable.
* `fix_coff.py` normalises the header (djp/UPX drop the symbol table and the
  line-number data, and long section names need the removed string table).
  With `--prune` it also drops section headers whose data is past EOF.

Validation: the images produced for 2.00-2.05 are **byte-identical** to the
`orig/ac.coff` files already committed upstream.

    python3 tools/unpack_all.py        # unpack everything under ../bin
    python3 tools/fix_coff.py --prune unpacked/*/*.coff

## 3. Recover function identity

`symtransfer.py` disassembles two builds with objdump and normalises every
instruction, so layout differences do not defeat matching:

* an address inside `.text` becomes `T` (code reference)
* an address outside `.text` becomes `G` (global)
* immediates below 0x1000 are kept verbatim

Each function of the base symbol list (`name;start;end`) is located in the
target as a contiguous run of normalised instructions.  Unmatched functions
are re-probed with a short prefix and scored by similarity, which pairs
*modified* functions with their new counterpart.

`finalize_symbols.py` resolves address collisions and writes the symbol list.
`chain_transfer.py` / `chain_resume.py` run the transfer across a whole range
of versions, feeding each result into the next.

## 4. Export tables

`export_table.py` recovers the order of the script-export names from the
image: `setup_script_exports()` registers each name with a string literal, and
the compiler emits those literals in source order.

## 5. Instruction matching

Unchanged: `diff_symbol.sh` plus `make diff OBJECT=... SYMBOL=...`, which
compares the original image against the recompiled object function by
function.  It needs the original compiler (DJGPP GCC 2.8.1 for DOS, MSVC for
Windows) - see `docs/BUILD.MD`.
