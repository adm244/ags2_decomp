# Adventure Game Studio 220

## Basic information

May 2001

- Engine shipped: DOS + Windows
- Script engine: AGSScript / SCOM3 (replaces SeeR)
- Original DOS image: `orig/ac.coff` (unpacked from the shipped
  executable with `tools/djp_unpack.py`, header-normalised with
  `tools/fix_coff.py`)
- Original Windows image: none shipped

## Reverse engineering status

- `orig/ac_symbols.txt`: 221 functions, transferred from the previous
  version with `tools/symtransfer.py` (normalised instruction matching).
- Transfer breakdown: {"exact": 201, "exact-ambiguous": 8, "changed": 8, "modified": 14}
- Functions that did not transfer need fresh RE; see
  `work/sym/ags-22_final.txt` in the working tree.

## Source status

`src/` is the ags205 baseline plus the deltas documented in
`docs/research/version_deltas.md`. Nothing is instruction-matched yet.
