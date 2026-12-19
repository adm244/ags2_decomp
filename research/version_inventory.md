# VERSION INVENTORY — what we have, what the owner provided, what the repositories have

Generated 2026-12-19 from the filesystem, the owner's Drive tree and the reference
repositories. No claim here is from memory.

## 1. The owner's Drive folder (`ags-engines`, 42 top-level folders, 560 files)

| group | folders | collected? |
|---|---|---|
| AGS 1.x | ac-100, ac-11, ac-112, ac-113, ac-114 | **NO** |
| AGS 2.x engines | ags-200x, 201, 202, 203, 204, 205, 206, 207, 210, 211, 212, 214-sr5, 215-sr3, 22, 221, 222, 23, 231, 24b, 25, 251a, 252, 254, 255, 256d, 261, 262, 27, 271, 272 | **YES, 30 of 30** |
| 3.x and variants | ags-321-nomp3, ags-330, ags-330-nomp3, ags_312sp1, acwin-2.60.694-nomp3, acwin-3.12.1074-nomp3 | NO (outside the 2.50 ceiling) |
| editor source | agseditor-source-3.2.0.103 | **NO — and it should be collected** |

## 2. What we hold on disk

- `/workspace/bin/` — 30 version directories, **45 executables**. Exactly the 2.x set above.
- `/workspace/unpacked/` — 25 DOS builds normalized to COFF (2.00-2.62).
- `/workspace/unpacked_pe/` — 11 UPX-unpacked Windows builds.
- `/workspace/dl/missing/` — 5 original zips (2.05 SR-2, 2.06 SR-1, 2.11, 2.12, 2.14 SR-5).
- `/workspace/dl/legacy-archives/` — 3 zips (2.31, 2.62, 2.72).

## 3. What the repositories have

- `adm244/ags2_decomp` upstream: **2.00-2.05, 100% matched** (ags200..ags205).
- our fork: ags206 (281/297 engine functions matched), ags207, ags220, ags250 (trees, 0 matched).
- `dreammaster/reverse-engineering-notes`: `ags-archives/` holds DOCS/CHANGES for 39 versions
  (2.00-2.72 plus 3.00-3.30) — documentation, not binaries.
- `/workspace/ref/ags-legacy`: the AGS 3.2.1-era source, reference only.

## 4. The gaps, stated plainly

| item | status |
|---|---|
| 2.13 and its SR-1..SR-3 | **no binary exists anywhere** we can reach; its changelog survives inside `ags214/DOCS/CHANGES.TXT` |
| base 2.4 / 2.4a | not archived; we hold 2.4b |
| 2.5a / 2.5b | not archived; we hold 2.50 |
| intermediate SRs (2.07 SR-1..3, 2.11 SR-1..2, 2.14 SR-1..4, 2.15 SR-1..2) | not archived; each version has at least one build |
| base 2.05 / 2.06 / 2.07 | **false gap**: archive.org's `ags_205.zip` IS SR-2, and our SR-2 is byte-identical to the binary upstream matches at 100% |

## 5. What we should collect next, and why

1. **`agseditor-source-3.2.0.103`** — a real editor source tree. Several open questions are
   editor-side and cannot be answered from `ac.coff`: the script-function letter of the new
   2.06 room event (the binary contains no room-event name table), and the `.dta` writer,
   which must emit DWORD options for 2.50.
2. **The five AGS 1.x builds** (ac-100, ac-11, ac-112, ac-113, ac-114) — cheap to fetch and
   useful as lineage evidence for naming and struct evolution.
3. The 3.x builds are outside the 2.50 ceiling: reference only, do not spend effort.
