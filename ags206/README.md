# Adventure Game Studio 206

## Basic information

March 2000

- Engine shipped: DOS only (DJGPP, GCC 2.8.1 era)
- Script engine: SeeR 0.94a
- Original DOS image: `orig/ac.coff` (unpacked from the shipped
  executable with `tools/djp_unpack.py`, header-normalised with
  `tools/fix_coff.py`)
- Original Windows image: none shipped

## Reverse engineering status

- `orig/ac_symbols.txt`: 263 functions, transferred from the previous
  version with `tools/symtransfer.py` (normalised instruction matching).
- Transfer breakdown: {"exact": 236, "changed": 51, "exact-ambiguous": 17, "modified": 44}
- Functions that did not transfer need fresh RE; see
  `work/sym/ags-206_final.txt` in the working tree.

## Source status

`src/` is the ags205 baseline plus the deltas documented in
`docs/research/version_deltas.md`. Nothing is instruction-matched yet.
