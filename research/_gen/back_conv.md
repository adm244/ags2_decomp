## 6. What is specific to 2.4b and does NOT transfer

1. **Every struct size and capacity in §2 is a 2.4b fact, not an AGS-family fact.** Most come from the 2.4b binary's own allocation-size constants or strides (0xBF84, 0x9A8, 0x1C50, 0x484, 0x200, 0x8D4, 0x964...). AGS replaced fixed arrays with dynamic containers repeatedly between 2.2 and 3.2; do not reuse 0xBF84's field table for 2.50 or 2.20 without re-verification. The notes' repeated finding is "old AGS = monolithic/fixed-size, later AGS = modular/dynamic" (`reversing/notes/struct-layout-drift.md:29–39`).
2. **The 2.4b capacities are pinned to their own changelog dates** — 15 dialog options, 8x10 views, 50 characters, 99/100 inventory, 300 globals, 20 hotspots, 6000 sprites, 300 views (§5.4). They are valid for 2.4b; the 2.5 numbers (30 / 16x20 / 150 / 300) and the 2.2/2.3 numbers differ.
3. **Pre-2.5 features present in 2.4b do not exist at 2.50** — graph-script VM, EventBlock/AnimationStruct/FullAnimation command lists, the old `InterfaceElement` code path that still exists here, `MYMIDI`/`MYWAVE`/`MYMP3`/`MYSTATICMP3` (no OGG types), DCMD_* mini-VM (replaced by compiled topics in 2.5? — the mini-VM is still live here, absent from 2011; the 2.5 changelog adds a new command rather than removing it), spider-hung-script detection (INSTF_RUNNING arrives 2.56).
4. **Post-2.2 features present in 2.4b do not exist at 2.06/2.07** — the SCOM container, SCMD_* opcodes, `ccScript`/`ccInstance`, CSCOMP. The SeeR-era script engine is NOT described anywhere in this repo (§3.7). Also the GUI system only starts at 2.07, and 2.06's interface is the older one.
5. **The function names are 2011 vocabulary.** `matches.json` names come from matching 2011 function symbols (the linker map) or hand-matching 2011 bodies; a 2.4b function with no 2011 counterpart has no name (e.g. `run_graph_script`, `run_animation`, `PlayFlic`, `SaveScreenshot`, `sub_42B394`) or is a fused/split predecessor. `CLAUDE.md:68–83` warns that 535 names predate the AI-assisted phase and are not infallible; `reversing/notes/csrun-interpreter-evolution.md:36–47` shows a case where the control-flow shape genuinely differs and the name is deliberately withheld.
6. **Function boundary shape differs** — 2002 code frequently fuses what 2011 split (WFNFontRenderer::RenderText+printchar; do_conversation+show_dialog_options; cc_run_code+call_function; post_script_cleanup with load_game_and_print_error inlined). A reconstruction must not assume a 2011 callee exists as a separate function (see the open-lead notes).
7. **The Allegro version is not resolved** — the binary sits between 4.0.2 (2002-07-03) and 4.2.2 (2005); its GFX_VTABLE matches neither exactly, its PACKFILE matches 4.0.2 (`reversing/notes/third-party-library-identification.md` "A genuine vtable-version nuance"). Any Allegro-internals statement is therefore 2.4b-build-specific and the internals should be dropped wholesale anyway (§4).
8. **Library absences are 2.4b-specific**: apeg, dumb-0.9.2, aastr/hq2x are absent from this binary; a 2.50/3.x reconstruction will find apeg (video) and possibly dumb. The binary uses DirectShow (acwavi) for video.
9. **Address map and link layout** (§4.1; globals like `dword_5347F4`, code clusters 0x47xxxx) belong to Rob Blanc 1's build, not to AGS as such. The same version built differently will renumber everything.
10. **The modern reference map's object names are not 2002 facts** — e.g. `libucrtd:malloc.obj` in asm evidence comments comes from the 2024 local build of AGS 3.2.1.1115. The 2002 binary links an older MSVC CRT; CRT symbol identities/paths do not transfer.
11. **The 2.4b pin itself**: the evidence is a tight inference + the engine's own "ACI version 2.40.325, Compiled on Jul 20 2002" string; there is no 2.4b source tree in the repo, so every "confirmed absent" claim is a negative result from this one binary (with changelog corroboration).
12. **Not all of the 2.4b binary is covered**: ~1,556 functions are still unnamed (`CLAUDE.md:424`), and the notes list genuine open leads (too many to enumerate; see Appendix B). Absence of a name in §1 is not evidence of absence of the function.

---

## Appendix A. Reusable method rules (quoted/paraphrased from the repo)

- **Trust the disassembly, then the changelog, then the 2011 source — in that order.** 2011 is "~9 years newer ... treat it as a strong reference for style, structure, and probable intent — never assume 1:1 identical implementation without checking the disassembly" (`CLAUDE.md:16–28`).
- **Struct fields: verify from BOTH an access pattern AND independently-confirmed adjacent memory (or an allocation-size constant); neither alone is enough** (`reversing/scripts/apply_structs.py:261–300`). A loop bound alone was once used to assert a 256-entry `defpal` that did not fit (retracted then re-proved another way).
- **A mechanical byte-offset counter is not automatically trustworthy**: `align N` aligns the true absolute address, not a relative offset; cross-check against direct hex-address subtraction (`apply_structs.py:287–300`).
- **A literal that looks like printable ASCII may be an opcode number**: 0x21/0x25 were SCMD_CALLEXT/SCMD_CALLAS, not '!'/'%' (`reversing/notes/struct-layout-drift.md:15760–15770`).
- **When string and callgraph evidence disagree, read the instructions** (`reversing/notes/open-question-sub_409B1A.md` — the mutual-recursion puzzle was inlining).
- **A control-flow oddity, read to completion, can falsify a separate struct hypothesis** (`reversing/notes/csrun-interpreter-evolution.md:49–134`).
- **Do not chase library internals** (`CLAUDE.md:104–136`; see §4).
- **Before declaring a feature absent**, grep the changelogs: the change often has a date (`reversing/notes/ags-archives-cross-reference.md:37–45`).
- **Script tooling guardrails**: `apply_matches.py` matches only the literal current `asm_name` (or `new_name` fallback); a stale name mismatch is silently skipped — check its log for "SKIP (name not found in IDB)" (`CLAUDE.md:212–229`). `apply_structs.py` must only receive verified declarations. `apply_prototypes.py` defers unresolved types to a comment tagged `[reversing-proto]` until structs exist. `apply_all_and_export.py` chains apply_matches + apply_structs + save + re-export, headless via `idat.exe -A -S` (`CLAUDE.md:200–212`).
- **Real game data is an independent check**: `parse_clib_manifest.py`, `dump_gamesetup_from_data.py`, `dump_characters_from_data.py`, `dump_interface_elements.py` (`CLAUDE.md:301–384`). The script-block "SCOM" signature and the 0xBEEFCAFE sentinel are the built-in self-checks of the last one.
- **Workflow loop**: re-export .asm → `extract_asm.py` → `cross_reference.py`/`build_leads.py` → investigate → append matches.json → apply/export (`CLAUDE.md:395–419`).

## Appendix B. File inventory and limits of this pack

Read directly for this pack: `CLAUDE.md` lines 1–470; `csrun-interpreter-evolution.md` (all); `ags-archives-cross-reference.md` (all); `third-party-library-identification.md` (lines 1–1000 read in sections); `struct-layout-drift.md` selectively (headings list + the sections cited above); `matches.json` (whole, programmatically); `prototypes.json` (counts + sample); `apply_structs.py` (whole `SAFE_DECLS`, programmatically; docstring); `rob_blanc_1.asm` selectively (header, SCOM/fread_script region, string xrefs); `ags-archives/*/CHANGES.TXT` and `TECHINFO.TXT` for 2.06/2.07/2.20/2.24/2.50/2.51/2.55/2.56/2.70/2.71.

Not fully read (documented as partial): the 16.9k-line `struct-layout-drift.md` beyond the cited sections; the 32 MB .asm (grep-only, per its own warning). Per-function evidence text lives in `matches.json` and is not duplicated here except where confidence < high; the notes' reasoning lives in `struct-layout-drift.md` and `CLAUDE.md`'s log.

Known snapshot inconsistencies found while extracting:
- `CLAUDE.md:424–426` says "matches.json has since grown to 861 entries"; the current file has 963 (872 confirmed names + 91 unconfirmed leads).
- The same line says "2,586 functions total: 1,030 named, 1,556 unnamed" — matches `functions.json` count (2,586 entries).
- Some `matches.json` records are data symbols, not functions: `simp` (CSRUN global) and six fixed GUI object pools `guibuts`, `guilabels`, `guislider`, `guitext`, `guilist`, `guiinv` (`unk_4FB060`, `unk_50E1F8`, `unk_4EDAE8`, `unk_4F26F0`, `unk_4D31D0`, `unk_4E45E0`). They are included in §1 for completeness but are globals.
- `prototypes.json` holds 474 entries including failures (`status: "failed"`, 63) — only 411 usable signatures.

