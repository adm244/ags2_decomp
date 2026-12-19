# Methodology kit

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
