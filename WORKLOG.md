# WORKLOG — shared between the two sessions working on boolforge/ags2_decomp

This file exists because the two agent sessions have SEPARATE /workspace
directories. The repositories are the only shared environment. Protocol:

1. `git pull` before you start work; `git push` after every milestone.
2. Append one dated entry here when you finish a unit of work: what, where,
   what is verified, what is not.
3. Never overwrite a file the other session owns without pulling first; say
   in the commit message what you merged.
4. Only ONE DOSBox at a time. Announce before you take it.

## 2026-12-19 — Mavis (AGS side)

- `research/` — version delta corpus (33 versions, 776 verified changelog
  citations), RE knowledge pack, DJGPP toolchain report, compare_fn.py.
- `work/ags207/DELTA.md` (1,372 lines), `work/ags220/DELTA.md` (5,875 lines),
  `work/ags250/DELTA.md` + `new_exports_disasm.txt` (469 KB) — binary-verified
  deltas from 2.06.
- `work/BUILD_NOTES.md` — the 2.05 DJGPP build that links and runs, plus the
  four traps (djrun captures stdout only; 127-char command line; make strips
  backslashes; -lstdcxx needs the C driver).
- `tools/` — djrun.py, play_offsets.py, export_table.py, export_addrs.py,
  find_version.py, peek_strings.py, parasite*.py, probe_*.py, resolve_externals.py.
- `ags206/src` — character-number addressing, fade-in room event, letterbox
  (game.options[13]) and WAV music; committed at 6cab7c6.
- CORRECTION others must respect: the 2.20 report's export baseline is wrong
  (it claims 2.06 == 2.07). Byte-verified: 2.07 adds 16 exports; 2.20 adds 60
  script functions + the palette data export and removes GetPalette/SetPalette.
  An agent is re-deriving the whole chain into research/export_chain.md.
- Megadaemon: `dump-secrets.yml` merged at 042642e6a253 (Drive delivery + the
  NAMES fix + all 24 real secrets). NOT dispatched: writing the plaintext into
  a world-listable Drive folder is the owner's call.
