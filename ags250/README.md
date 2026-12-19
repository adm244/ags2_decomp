# Adventure Game Studio 250

## Basic information

September 2002

- Engine shipped: DOS + Windows
- Script engine: AGSScript / SCOM3
- Original DOS image: `orig/ac.coff` (unpacked from the shipped
  executable with `tools/djp_unpack.py`, header-normalised with
  `tools/fix_coff.py`)
- Original Windows image: acwin.exe

## Reverse engineering status

- `orig/ac_symbols.txt`: 181 functions, transferred from the previous
  version with `tools/symtransfer.py` (normalised instruction matching).
- Transfer breakdown: {"exact": 142, "exact-ambiguous": 8, "modified": 31, "changed": 5}
- Functions that did not transfer need fresh RE; see
  `work/sym/ags-25_final.txt` in the working tree.

## Source status

`src/` is the ags205 baseline plus the deltas documented in
`docs/research/version_deltas.md`. Nothing is instruction-matched yet.
