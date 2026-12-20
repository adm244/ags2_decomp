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
| base 2.4 / 2.4a | **resolved (§6)**: recovered 2.40.311 and 2.40.321 from archived games; 2.4b (2.40.325) was already held |
| 2.5a / 2.5b | 2.5b candidate (2.50.395) recovered (§6); **2.5a still missing** |
| intermediate SRs (2.07 SR-1, 2.11 SR-1..2, 2.14 SR-1..3, 2.15 SR-1) | still missing (§6). 2.07 SR-2/SR-3, 2.14 SR-4 candidate and 2.15 SR-2 were recovered from archived games |
| base 2.05 / 2.06 / 2.07 | **false gap**: archive.org's `ags_205.zip` IS SR-2, and our SR-2 is byte-identical to the binary upstream matches at 100% |

## 5. What we should collect next, and why

1. **`agseditor-source-3.2.0.103`** — a real editor source tree. Several open questions are
   editor-side and cannot be answered from `ac.coff`: the script-function letter of the new
   2.06 room event (the binary contains no room-event name table), and the `.dta` writer,
   which must emit DWORD options for 2.50.
2. **The five AGS 1.x builds** (ac-100, ac-11, ac-112, ac-113, ac-114) — cheap to fetch and
   useful as lineage evidence for naming and struct evolution.
3. The 3.x builds are outside the 2.50 ceiling: reference only, do not spend effort.


## 6. Recovered builds — per version, held vs missing (measured 2026-12-20)

Corrected later on 2026-12-20 after the full measurement of every binary we hold
(`research/build_numbers.md`): the held/missing split below now counts the builds that were
recovered after this table was first written (2.06 base, 2.11 SR-2, 2.14 SR-3, 2.60 base) and
names the release each build belongs to.

Ten builds the Drive set lacked were recovered from AGS games archived on archive.org and committed
under `recovered/` in this repo (provenance, hashes and method: `research/missing_builds.md` §8,
`recovered/README.md`). The directory has grown since that first batch; it holds
50 build directories today, all measured in `research/build_numbers.md`. Every build number below was read out of the binary itself
(`ACI version X.YY.ZZZ` + `Compiled on ...`), not from a folder name.

| version | builds held | still missing |
|---|---|---|
| 2.00 | 2.00.028 (ags-200x) | - |
| 2.01 | 2.01.031 (ags-201) | - |
| 2.02 | 2.02.035 (ags-202) | - |
| 2.03 | 2.03.039 (ags-203) | - |
| 2.04 | 2.04.042 (ags-204) | - |
| 2.05 | 2.05.046 SR-2 (ags-205) | **2.05 base, 2.05 SR-1** (the base-2.05 "gap" of §4 is a false gap) |
| 2.06 | 2.06.053 base (recovered), 2.06.054 SR-1 (ags-206) | - |
| 2.07 | 2.07.064 base (recovered), 2.07.069 SR-2 (recovered), 2.07.070 SR-3 (recovered), 2.07.073 SR-4 (ags207) | **2.07 SR-1** |
| 2.10 | 2.10.087 base demo engine (recovered), 2.10.088 base DOS engine (ags-210) | - |
| 2.11 | 2.11.089 base (ags-211), 2.11.090 SR-2 (recovered) | **2.11 SR-1** |
| 2.12 | 2.12.097 (ags-212) | - |
| 2.13 | none | **2.13 base + SR-1..SR-3: confirmed absent** (executable-level sweep of 811 archive.org items, 2000-2006) — do not re-hunt |
| 2.14 | 2.14.110 base (recovered), 2.14.115 SR-3 (recovered), 2.14.118 SR-4 candidate (recovered, DOS + Win32), 2.14.119 SR-5 (ags-214-sr5) | **2.14 SR-1, SR-2** |
| 2.15 | 2.15.124 base (recovered), 2.15.130 SR-2 (recovered), 2.15.132 SR-3 (ags-215-sr3) | **2.15 SR-1** |
| 2.20 | 2.20.154 (ags-22) | - |
| 2.21 | 2.21.168 (ags-221) | - |
| 2.22 | 2.22.181 (ags-222) | - |
| 2.30 | 2.30.221 (ags-23) | - |
| 2.31 | 2.31.246 (ags-231) | - |
| 2.4 | 2.40.311 base (recovered), 2.40.321 2.4a (recovered), 2.40.325 2.4b (ags-24b) | - |
| 2.5 | 2.50.390 base (ags-25), 2.50.395 2.5b candidate (recovered) | **2.5a** |
| 2.51 | 2.51.440 (ags-251a; the engine of the 2.51a package; the exe is UPX-packed, so the number is read from the unpacked image) | - |
| 2.52 | 2.52.455 (ags-252; UPX-packed, read from the unpacked image) | - |
| 2.53 | 2.53.466 (recovered; the Drive set had no 2.53 folder at all) | - |
| 2.54 | 2.54.522 (ags-254; UPX-packed, read from the unpacked image) | - |
| 2.55 | 2.55.560 (ags-255; UPX-packed, read from the unpacked image) | - |
| 2.56d | 2.56.627 (ags-256d) | - |
| 2.60 | 2.60.694 base (recovered) | **2.6 SP1** |
| 2.61 | 2.61.747 (ags-261) | - |
| 2.62 | 2.62.772 (ags-262; UPX-packed, read from the unpacked image) | - |
| 2.7 | 2.70.864 (ags-27) | - |
| 2.71 | 2.71.894 (ags-271) | - |
| 2.72 | 2.72.920 (ags-272) | - |

The missing list in full: **2.05 base, 2.05 SR-1, 2.07 SR-1, 2.11 SR-1, 2.14 SR-1, 2.14 SR-2,
2.15 SR-1, 2.5a, 2.6 SP1**, and **2.13 (base + SR-1..SR-3), confirmed absent**.

Counts: 50 recovered build directories holding 56 executables (2.14.118 and 2.30.216 in DOS and
Win32 form), 128,756,026 bytes — none over 50 MB, nothing skipped. The authoritative per-binary
measurement (build number, compile date, sha256) is `research/build_numbers.md`; the
machine-readable data is `research/build_numbers.json`. Every build number in the table above was
read out of the binary itself; the release label (base release or sub-release) is stated next to
it.
