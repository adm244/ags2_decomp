# Adventure Game Studio 207

## Basic information

April 2000

- Engine shipped: DOS only (Windows engine withdrawn in 2.07)
- Script engine: SeeR 0.94a
- Original DOS image: `orig/ac.coff` (unpacked from the shipped
  executable with `tools/djp_unpack.py`, header-normalised with
  `tools/fix_coff.py`)
- Original Windows image: none shipped

## Reverse engineering status

- `orig/ac_symbols.txt`: 256 functions, transferred from the previous
  version with `tools/symtransfer.py` (normalised instruction matching).
- Transfer breakdown: {"exact": 227, "exact-ambiguous": 9, "modified": 20, "changed": 7}
- Functions that did not transfer need fresh RE; see
  `work/sym/ags-207_final.txt` in the working tree.

## Source status

`src/` is the ags205 baseline plus the deltas documented in
`docs/research/version_deltas.md`. Nothing is instruction-matched yet.
