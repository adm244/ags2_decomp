# Drive folder 1er1tBqO1fCV1A5UVi0NnuP2TexqipX8V: engine and editor archives, measured builds, and the 13-build diff

Date: 2026-12-20 (UTC). Scope: the engine/editor archives of the owner shared Google Drive folder
(id `1er1tBqO1fCV1A5UVi0NnuP2TexqipX8V`, the agsarchives.com mirror, 3,939 files / 54.75 GB). Only the
engine side was downloaded; the 3,500+ game archives were left alone.

Method: every build number below was read from the executable itself. DOS engines 2.00-2.15 are
DJP-wrapped DJGPP-COFF images and are measured after LZO1X unpacking (`ACI version X.YY.ZZZ` /
`Compiled on ...`); 2.4x-2.7x are Win32 PE files that carry the string plainly; AGS 3.x moved the build
into `(ACI version %s)` followed by a PE `FileVersion` resource, so those are read from the version
resource. No build number in this report comes from a filename.

## 0. Result

- The `engines/` subfolder holds **55 archives** (all downloaded, 174 MB, sizes verified against Drive
  metadata, 0 skipped; every one is under 200 MB). The subfolder is flat: it has no nested folders.
- **NEW engine build numbers recovered from this folder: none.** All 24 distinct 2.x engine-runtime
  build numbers in `engines/` are builds we already hold; 29 of the 49 2.x executable records are
  byte-identical to files in `bin/` or `recovered/`.
- **Of the 13 missing builds, 1 is present here: 2.06 base**, as build **2.06.053** (Win32
  `DEMO/ACWIN.EXE` inside `ags_206.zip`, compiled Mar 7 2000 at 17:33:00, sha256
  `4ffcb1356c494599...`). A peer had already staged the identical binary as
  `recovered/2.06.053/ACWIN.EXE`. The folder has no DOS `ac.exe` of that build. The other 12 remain
  missing.
- The folder does add 12 AGS **editor** binaries whose build numbers were not in `bin/` (2.40.194,
  2.50.258, 2.51.290, 2.52.297, 2.54.323, 2.55.359, 2.56.413, 2.61.490, 2.62.509, 2.70.601, 2.71.631,
  2.72.652). They are editor builds, not engine builds; their numbers are the ones already listed for
  the ags-v2_5_x zips in `research/missing_builds.md`. They stay in `/workspace/dl/drive_engines/` and
  are indexed in section 2 below; they were not committed.

## 1. What was done

- `tools/fetch_drive_folder.py`: `--list-only` no longer truncates at `items[:400]`; items now carry the
  full path prefix, recursion goes to depth 6, and a new `--list-out` writes the whole inventory to a
  file. Complete inventory: `dl/drive_list_full.txt`, 5,083 entries (1,144 folders, 3,939 files).
  The `engines` subtree in that listing is 55 files and 0 folders.
- `tools/drive_fetch_ids.py`: per-id downloader with HTTP Range resume and size verification (Drive
  connections here cut a transfer short at ~4-6 MB; plain get-truncated-and-overwrite lost files).
  Manifest for the download: `dl/engines_manifest.tsv` (55 rows). Files: `dl/drive_engines/`.
- `tools/scan_engine_archives.py`: extracts zip, rar (`unrar`, falling back to `unar` for RAR4 filters)
  and Inno Setup installers (`innoextract`), follows one level of nested archives, and reports the
  measured build, compile stamp and sha256 of every executable. Raw output: `dl/engine_scan.json`,
  `dl/engine_scan.tsv` (106 executable records).
- The tracking token was read from the credentials file by the tools and was never printed, never in
  argv, never written to the repository.

## 2. Measured inventory

### 2.1 2.x archives (49 executable records)

| archive | member | build (measured) | compile stamp | raw bytes | sha256 (16) | byte-identical to a held file |
|---|---|---|---|---|---|---|
| `ags_200x.zip` | ac.exe | 2.00.028 | Sep 17 1999 at 15:38:58 | 359508 | `7349e4b0855fbbbe` | bin/ags-200x/ac.exe |
| `ags_201.zip` | ac.exe | 2.01.031 | Sep 24 1999 at 15:53:21 | 360128 | `0583e021475882f8` | bin/ags-201/ac.exe |
| `ags_202.zip` | ac.exe | 2.02.035 | Oct  2 1999 at 16:49:08 | 362512 | `8147c8a6d9136416` | bin/ags-202/ac.exe |
| `ags_203.zip` | ac.exe | 2.03.039 | Nov 22 1999 at 11:23:35 | 389128 | `2727891fc5961e83` | bin/ags-203/ac.exe |
| `ags_203.zip` | DEMO/acwin.exe | 2.03.039 | Nov 24 1999 at 21:56:48 | 122880 | `fe908651154970cf` | no |
| `ags_204.zip` | ac.exe | 2.04.042 | Jan  8 2000 at 20:35:16 | 390432 | `724177fccfcee247` | bin/ags-204/ac.exe |
| `ags_204.zip` | DEMO/acwin.exe | 2.04.042 | Jan 11 2000 at 11:59:36 | 131072 | `6bf6d42d0ec6181b` | no |
| `ags_205.zip` | DEMO/ACWIN.EXE | 2.04.042 | Jan 11 2000 at 11:59:36 | 131072 | `6bf6d42d0ec6181b` | no |
| `ags_205.zip` | AC.EXE | 2.05.046 | Feb 17 2000 at 18:30:18 | 391328 | `f8ef30a2ef9fd157` | bin/ags-205/ac.exe |
| `ags_206.zip` | DEMO/ACWIN.EXE | 2.06.053 | Mar  7 2000 at 17:33:00 | 155648 | `4ffcb1356c494599` | no |
| `ags_206.zip` | AC.EXE | 2.06.054 | Mar  9 2000 at 13:34:37 | 393032 | `55ef320bd402e593` | bin/ags-206/ac.exe |
| `ags_207.zip` | ac.exe | 2.07.073 | May 19 2000 at 21:56:55 | 397124 | `73d23009a2a58487` | bin/ags-207/ac.exe |
| `ags_210.zip` | DEMO/ACWIN.EXE | 2.10.087 | Jul 22 2000 at 16:01:25 | 307200 | `cfff5384ebbc24be` | no |
| `ags_211.zip` | DEMO/ACWIN.EXE | 2.10.087 | Jul 22 2000 at 16:01:25 | 307200 | `cfff5384ebbc24be` | no |
| `ags_212.zip` | DEMO/ACWIN.EXE | 2.10.087 | Jul 22 2000 at 16:01:25 | 307200 | `cfff5384ebbc24be` | no |
| `ags_210.zip` | ac.exe | 2.10.088 | Jul 22 2000 at 19:30:11 | 401980 | `41fe9890c4a21ecc` | bin/ags-210/ac.exe |
| `ags_211.zip` | ac.exe | 2.11.089 | Jul 23 2000 at 16:59:13 | 401948 | `52f92f92b60d58c4` | bin/ags-211/ac.exe |
| `ags_212.zip` | ac.exe | 2.12.097 | Aug 22 2000 at 18:42:10 | 402820 | `7045a1d083659e62` | bin/ags-212/ac.exe |
| `ags_214_sr5.zip` | ACDOS.EXE | 2.14.119 | Feb 14 2001 at 17:02:48 | 417360 | `0efde332f779505f` | bin/ags-214-sr5/acdos.exe |
| `ags_214_sr5.zip` | ACWIN.EXE | 2.14.119 | Feb 14 2001 at 22:51:26 | 692224 | `9a34bdb46273140c` | bin/ags-214-sr5/acwin.exe |
| `ags_215_sr3.zip` | ACDOS.EXE | 2.15.132 | Mar 29 2001 at 17:34:51 | 420360 | `cdd8fc04f46ebd09` | bin/ags-215-sr3/acdos.exe |
| `ags_215_sr3.zip` | ACWIN.EXE | 2.15.132 | Mar 30 2001 at 11:07:15 | 786432 | `e4329ff2be04072b` | bin/ags-215-sr3/acwin.exe |
| `ags_22.zip` | ACDOS.EXE | 2.20.154 | May 27 2001 at 16:25:39 | 354020 | `f9266a7555a22ffc` | bin/ags-22/acdos.exe |
| `ags_22.zip` | ACWIN.EXE | 2.20.154 | May 27 2001 at 16:39:55 | 651264 | `a7f619016585213f` | bin/ags-22/acwin.exe |
| `ags_221.zip` | ACDOS.EXE | 2.21.168 | Aug  6 2001 at 23:05:28 | 353196 | `c5e4115feef22207` | bin/ags-221/acdos.exe |
| `ags_221.zip` | ACWIN.EXE | 2.21.168 | Aug  6 2001 at 23:00:09 | 651264 | `d2f295d9e7122186` | bin/ags-221/acwin.exe |
| `ags_222.zip` | ACDOS.EXE | 2.22.181 | Dec 13 2001 at 23:11:03 | 356772 | `5d65c72e5b08f68f` | bin/ags-222/acdos.exe |
| `ags_222.zip` | ACWIN.EXE | 2.22.181 | Dec 13 2001 at 23:15:08 | 659456 | `d42f872fa77b0550` | bin/ags-222/acwin.exe |
| `ags_23.zip` | ACDOS.EXE | 2.30.221 | Jan 25 2002 at 01:12:47 | 457048 | `6dca0da51ff8e919` | bin/ags-23/acdos.exe |
| `ags_23.zip` | ACWIN.EXE | 2.30.221 | Jan 25 2002 at 00:56:32 | 643072 | `46005b9d745aeb4a` | bin/ags-23/acwin.exe |
| `ags_231.zip` | ACDOS.EXE | 2.31.246 | Mar 21 2002 at 16:10:57 | 460852 | `07d697e75c703d71` | bin/ags-231/acdos.exe |
| `ags_231.zip` | ACWIN.EXE | 2.31.246 | Mar 21 2002 at 16:00:32 | 655360 | `b8ddc91face7148d` | bin/ags-231/acwin.exe |
| `ags_24b.zip` | agsedit.exe | 2.40.194 | none | 1646592 | `e92cdb641321b4f9` | no |
| `ags_24b.zip` | acdos.exe | 2.40.325 | Jul 21 2002 at 02:14:52 | 615088 | `242941e53db17286` | bin/ags-24b/acdos.exe |
| `ags_24b.zip` | acwin.exe | 2.40.325 | Jul 20 2002 at 18:56:30 | 843833 | `1fb452d2fe4b44ab` | bin/ags-24b/acwin.exe |
| `ags_25.zip` | agsedit.exe | 2.50.258 | none | 1970176 | `251f387a4a45c108` | no |
| `ags_25.zip` | acwin.exe | 2.50.390 | Sep 13 2002 at 19:35:25 | 1028153 | `a743b7c70c12a64c` | bin/ags-25/acwin.exe |
| `ags_251a.zip` | agsedit.exe | 2.51.290 | none | 1998848 | `7f22bbb813d6e967` | no |
| `ags_252.zip` | agsedit.exe | 2.52.297 | none | 1998848 | `f5425020dfd85ecd` | no |
| `ags_254.zip` | agsedit.exe | 2.54.323 | none | 2043904 | `0c46984761a890ed` | no |
| `ags_255.zip` | agsedit.exe | 2.55.359 | none | 2203648 | `cd64764301ed12e4` | no |
| `ags_256d.zip` | agsedit.exe | 2.56.413 | none | 2772992 | `cc978bc22fda2ba8` | no |
| `acwin-2.60.694-nomp3.zip` | acwin.exe | 2.60.694 | Dec 24 2003 at 23:03:28 | 1101879 | `65b2992f30cf6167` | no |
| `ags_261.zip` | agsedit.exe | 2.61.490 | none | 3104829 | `3d18a44e05baf464` | no |
| `ags_262.zip` | agsedit.exe | 2.62.509 | none | 3227709 | `b392679f576ef5d9` | no |
| `ags_27.zip` | agsedit.exe | 2.70.601 | none | 2797568 | `36bae84f94d294c5` | no |
| `ags_271.zip` | agsedit.exe | 2.71.631 | none | 2838528 | `9bb2ee3636657e2b` | no |
| `ags_272.zip` | agsedit.exe | 2.72.652 | none | 2850816 | `9db6abb341bc2dda` | no |
| `ags_272.zip` | acwin.exe | 2.72.920 | Jul  4 2006 at 19:17:44 | 1368064 | `bea7a8554b3124ef` | bin/ags-272/acwin.exe |

### 2.2 1.x, 3.x and source archives (57 executable records)

| archive | member | build (measured) | compile stamp | raw bytes | sha256 (16) | byte-identical to a held file |
|---|---|---|---|---|---|---|
| `AGS-3.0.0.exe` | app/AGS.Native.dll | 3.0.0.23 | none | 1363968 | `e245731e97d9d436` | no |
| `AGS-3.0.0.exe` | app/acwin.exe | 3.00.1000 | none | 1458228 | `338d62d2421a1f31` | no |
| `AGS-3.0.0.exe` | app/AGS.Types.dll | 3.0.0.23 | none | 163840 | `b800714e7c8df8ae` | no |
| `AGS-3.0.1.exe` | app/AGS.Native.dll | 3.0.1.35 | none | 1368064 | `e2384021c01ca7e3` | no |
| `AGS-3.0.1.exe` | app/acwin.exe | 3.01.1018 | none | 1458228 | `2eb848c155a7a8c6` | no |
| `AGS-3.0.1.exe` | app/AGS.Types.dll | 3.0.1.35 | none | 172032 | `b086d235035d9eea` | no |
| `AGS-3.0.1.exe` | app/AGS.CScript.Compiler.dll | 3.0.1.35 | none | 40960 | `60a4fcab38a34e4c` | no |
| `AGS-3.0.2-SP1.exe` | app/AGS.Native.dll | 3.0.2.44 | none | 1257472 | `c1ae743cb65f09d1` | no |
| `AGS-3.0.2-SP1.exe` | app/acwin.exe | 3.02.1025 | none | 1450036 | `f574d95703ce4b48` | no |
| `AGS-3.0.2-SP1.exe` | app/AGS.Types.dll | 3.0.2.44 | none | 176128 | `e7182c2391d52ea3` | no |
| `AGS-3.0.2-SP1.exe` | app/AGS.CScript.Compiler.dll | 3.0.2.44 | none | 53248 | `efcf57b07f33c7ca` | no |
| `AGS-3.0.2.exe` | app/AGS.Native.dll | 3.0.2.42 | none | 1257472 | `4a438596d5624a69` | no |
| `AGS-3.0.2.exe` | app/acwin.exe | 3.02.1025 | none | 1450036 | `f574d95703ce4b48` | no |
| `AGS-3.0.2.exe` | app/AGS.Types.dll | 3.0.2.42 | none | 176128 | `08d490b0280240d0` | no |
| `AGS-3.0.2.exe` | app/AGS.CScript.Compiler.dll | 3.0.2.42 | none | 53248 | `11c77f43f16d3c93` | no |
| `AGS-3.1.1.exe` | app/AGS.Native.dll | 3.1.1.67 | none | 1352192 | `50e981d584ae644d` | no |
| `AGS-3.1.1.exe` | app/acwin.exe | 3.11.1057 | none | 1769984 | `6f048ed54b5a13a0` | no |
| `AGS-3.1.1.exe` | app/AGS.Types.dll | 3.1.1.67 | none | 170496 | `7ebe8d733b8d67c4` | no |
| `AGS-3.1.1.exe` | app/AGS.CScript.Compiler.dll | 3.1.1.67 | none | 42496 | `fc860cc012dd33a9` | no |
| `AGS-3.3.0-noMP3.zip` | acwin.exe | 3.3.0.1156 | none | 2105344 | `a6977cbd192e1972` | no |
| `AGS-3.3.0.exe` | app/AGS.Native.dll | 3.3.0.1156 | none | 2578944 | `8c00d5a54ea9832c` | no |
| `AGS-3.3.0.exe` | app/acwin.exe | 3.3.0.1156 | none | 2143232 | `61174228134b15c9` | no |
| `AGS-3.3.0.exe` | app/AGS.Types.dll | 3.3.0.1156 | none | 227328 | `6357caf4b0d72c95` | no |
| `AGS-3.3.0.exe` | app/AGS.CScript.Compiler.dll | 3.3.0.1156 | none | 43008 | `13a885046c809357` | no |
| `AGS-3.3.0.zip` | AGS_3_3_0/AGS.Native.dll | 3.3.0.1156 | none | 2578944 | `8c00d5a54ea9832c` | no |
| `AGS-3.3.0.zip` | AGS_3_3_0/acwin.exe | 3.3.0.1156 | none | 2143232 | `61174228134b15c9` | no |
| `AGS-3.3.0.zip` | AGS_3_3_0/AGS.Types.dll | 3.3.0.1156 | none | 227328 | `6357caf4b0d72c95` | no |
| `AGS-3.3.0.zip` | AGS_3_3_0/AGS.CScript.Compiler.dll | 3.3.0.1156 | none | 43008 | `13a885046c809357` | no |
| `AGSEditor-Source-3.2.0.103.zip` | References/AGS.Native.dll | 3.2.0.103 | none | 1359872 | `80d0901d44b8767d` | no |
| `Adventure Creator 1.0.rar` | ADVEN.EXE | 1.00 SR-1 | none | 181154 | `22ef8350cc729258` | no |
| `ac_100.zip` | ADVEN.EXE | 1.00 SR-1 | none | 181154 | `22ef8350cc729258` | no |
| `acwin-3.12.1074-nomp3.zip` | acwin.exe | 3.12.1074 | none | 1731072 | `f78bf2fa7a877534` | no |
| `ags-3.2.1-nomp3.zip` | acwin.exe | 3.21.1115 | none | 1748480 | `7ed5d9a4eb637c74` | no |
| `ags-3.2.1.exe` | app/AGS.Native.dll | 3.2.1.111 | none | 1360384 | `a798589fb1998ae1` | no |
| `ags-3.2.1.exe` | app/acwin.exe | 3.21.1115 | none | 1792512 | `8397e3d5f0a75c3a` | no |
| `ags-3.2.1.exe` | app/AGS.Types.dll | 3.2.1.111 | none | 196608 | `5f1cefe6b206c843` | no |
| `ags-3.2.1.exe` | app/AGS.CScript.Compiler.dll | 3.2.1.111 | none | 43008 | `e5758d8550a8e4a0` | no |
| `ags-3.3.0b.exe` | app/AGS.Native.dll | 3.3.0.1130 | none | 2597376 | `e3edc9bb6c80535f` | no |
| `ags-3.3.0b.exe` | app/acwin.exe | 3.2.1.1115 | none | 2185728 | `38b956c919bfabbb` | no |
| `ags-3.3.0b.exe` | app/AGS.Types.dll | 3.3.0.1130 | none | 212480 | `f76fcbe5b1a01807` | no |
| `ags-3.3.0b.exe` | app/AGS.CScript.Compiler.dll | 3.3.0.1130 | none | 43008 | `9bae5ccfa620d564` | no |
| `ags_31.exe` | app/AGS.Native.dll | 3.1.0.60 | none | 1265664 | `b95ea7d8af723d6f` | no |
| `ags_31.exe` | app/acwin.exe | 3.10.1050 | none | 1462324 | `3b10c3914d4da997` | no |
| `ags_31.exe` | app/AGS.Types.dll | 3.1.0.60 | none | 180224 | `c8a49b34422d27ae` | no |
| `ags_31.exe` | app/AGS.CScript.Compiler.dll | 3.1.0.60 | none | 53248 | `f36d100f27d16bf2` | no |
| `ags_312sp1.exe` | app/AGS.Native.dll | 3.1.2.82 | none | 1359360 | `e5a93412a0f386e8` | no |
| `ags_312sp1.exe` | app/acwin.exe | 3.12.1074 | none | 1775104 | `8ff12af463cdd0b4` | no |
| `ags_312sp1.exe` | app/AGS.Types.dll | 3.1.2.82 | none | 172544 | `c1498e167bdc30e7` | no |
| `ags_312sp1.exe` | app/AGS.CScript.Compiler.dll | 3.1.2.82 | none | 42496 | `64e3ca75bf28f72e` | no |
| `ags_312sp1.rar` | AGS.Native.dll | 3.1.2.82 | none | 1359360 | `e5a93412a0f386e8` | no |
| `ags_312sp1.rar` | acwin.exe | 3.12.1074 | none | 1775104 | `8ff12af463cdd0b4` | no |
| `ags_312sp1.rar` | AGS.Types.dll | 3.1.2.82 | none | 172544 | `c1498e167bdc30e7` | no |
| `ags_312sp1.rar` | AGS.CScript.Compiler.dll | 3.1.2.82 | none | 42496 | `64e3ca75bf28f72e` | no |
| `ags_32.exe` | app/AGS.Native.dll | 3.2.0.103 | none | 1359872 | `80d0901d44b8767d` | no |
| `ags_32.exe` | app/acwin.exe | 3.20.1110 | none | 1792512 | `0fc6801e6f4df6ad` | no |
| `ags_32.exe` | app/AGS.Types.dll | 3.2.0.103 | none | 189440 | `12be24773358ce45` | no |
| `ags_32.exe` | app/AGS.CScript.Compiler.dll | 3.2.0.103 | none | 43008 | `e3f98c8109bf37d4` | no |

Notes on section 2.2:
- AGS 1.x `ac_100.zip` and `Adventure Creator 1.0.rar` carry `ADVEN.EXE` with the literal string
  `Adventure Creator Run-time Engine[Version 1.00 SR-1 (Nov 1998)`. The other four 1.x archives
  (`ac_11.zip`, `ac_112.zip`, `ac_113.zip`, `ac_114.zip`, plus `Adventure Creator 1.1.rar`) ship an
  `ADVEN.EXE` that contains no version string at all (0 matches for `Adventure Creator`, `Version 1.`),
  and the version in their `AC.DOC` is documentation text, not a binary stamp: v1.1, v1.12a, v1.13,
  v1.14. Those are documentation values, not measurements.
- `Adventure Creator 1.1.rar` (749,809 B) is RAR4 with compression filters that both `unrar` and `7z`
  fail on; `unar` extracts it. Its `ADVEN.EXE` (md5 `56c31439532111961493f9ed6bafad53`) is
  byte-identical to the `ADVEN.EXE` in `ac_11.zip`, so it is the same 1.x release.
- `AGSEditor-Source-3.2.0.103.zip` is C# source (747 files) with `References/AGS.Native.dll` carrying
  FileVersion 3.2.0.103; no engine executable.
- The 3.x installers (`AGS-3.0.x.exe`, `AGS-3.1.1.exe`, `ags-3.2.1.exe`, `ags-312sp1.exe`, `ags_31.exe`,
  `ags_32.exe`, the 3.3.0 installers) are Inno Setup 5.x; `innoextract` unpacks them. From 3.3.0 on the
  engine carries no literal build, only FileVersion `3.3.0.1156` (3.3.0 and 3.3.0-noMP3) and
  `3.3.0.1130` (`ags-3.3.0b.exe`, whose `app/acwin.exe` still reports `3.2.1.1115` as FileVersion).
- All 3.x builds are outside the 2.50 ceiling and were measured only because they sit in `engines/`.

## 3. Diff against what we hold

2.x engine-runtime builds present in `engines/` (24 distinct):

```
2.00.028  2.01.031  2.02.035  2.03.039  2.04.042  2.05.046  2.06.053  2.06.054
2.07.073  2.10.087  2.10.088  2.11.089  2.12.097  2.14.119  2.15.132  2.20.154
2.21.168  2.22.181  2.30.221  2.31.246  2.40.325  2.50.390  2.60.694  2.72.920
```

Each is either byte-identical to a held file or is the DEMO companion of a build we hold:

| measured here | same build already held as | note |
|---|---|---|
| 2.00.028, 2.01.031, 2.02.035, 2.03.039, 2.04.042, 2.05.046, 2.06.054, 2.07.073, 2.10.088, 2.11.089, 2.12.097, 2.14.119, 2.15.132, 2.20.154, 2.21.168, 2.22.181, 2.30.221, 2.31.246, 2.40.325, 2.50.390, 2.72.920 | `bin/ags-*/` (sha256 match) | identical |
| 2.03.039, 2.04.042, 2.10.087 | `bin/ags-203`, `bin/ags-204`, `bin/ags-210` (DOS ac.exe of the same build) | `DEMO/acwin.exe` companion |
| 2.06.053 | `recovered/2.06.053/ACWIN.EXE` (staged by a peer, sha256 match) | the 2.06 base build, see section 4 |
| 2.60.694 | `recovered/2.60.694/` (staged by a peer from archive.org `trapped-in-a-building`, not from this folder) | `acwin-2.60.694-nomp3.zip` carries the same build number |

Editor builds in `engines/` (12 distinct; `bin/` holds only ac/acwin/acdos, so none of these is in `bin/`):
2.40.194 (`ags_24b`), 2.50.258 (`ags_25`), 2.51.290 (`ags_251a`), 2.52.297 (`ags_252`),
2.54.323 (`ags_254`), 2.55.359 (`ags_255`), 2.56.413 (`ags_256d`), 2.61.490 (`ags_261`),
2.62.509 (`ags_262`), 2.70.601 (`ags_27`), 2.71.631 (`ags_271`), 2.72.652 (`ags_272`).
The editor binaries carry no `Compiled on` string, so no compile stamp is available for them.

## 4. The 13 missing builds

The 13 builds the version history says exist and we did not hold, checked one by one:

| missing build | release date | what this folder has | verdict |
|---|---|---|---|
| 2.05 base | 2000-02-13 | `ags_205.zip` measures 2.05.046 (Feb 17 2000) = 2.05 SR-2 | not present |
| 2.05 SR-1 | 2000-02-15 | no archive; no 2.05 build between 2.04.042 and 2.05.046 | not present |
| 2.06 base | 2000-03-07 | `ags_206.zip` -> `DEMO/ACWIN.EXE` = **2.06.053**, compiled Mar 7 2000 17:33:00 | **present (Win32 engine; no DOS ac.exe of this build)** |
| 2.07 SR-1 | 2000-05-01 | `ags_207.zip` measures 2.07.073 (May 19 2000) = SR-4 | not present |
| 2.11 SR-1 | 2000-07-?? | `ags_211.zip` = 2.11.089 (base) + DEMO 2.10.087 | not present |
| 2.13 base | 2000-11-28 | no `ags_213*` archive anywhere in the folder | not present |
| 2.13 SR-1 | 2000-11-?? | none | not present |
| 2.13 SR-2 | 2000-12-03 | none | not present |
| 2.13 SR-3 | 2000-12-23 | none | not present |
| 2.14 SR-1 | 2001-01-27 | `ags_214_sr5.zip` = 2.14.119 (Feb 14 2001) = SR-5 | not present |
| 2.14 SR-2 | 2001-02-01 | none | not present |
| 2.14 SR-3 | 2001-02-04 | none | not present |
| 2.15 SR-1 | 2001-02-28 | `ags_215_sr3.zip` = 2.15.132 (Mar 29/30 2001) = SR-3 | not present |

Closed by this folder: **1 of 13 (2.06 base, as 2.06.053)**. Still missing: 12 (2.05 base, 2.05 SR-1,
2.07 SR-1, 2.11 SR-1, 2.13 base, 2.13 SR-1, 2.13 SR-2, 2.13 SR-3, 2.14 SR-1, 2.14 SR-2, 2.14 SR-3,
2.15 SR-1).

Why nothing else closed: the `engines` subtree is the same AGS Archives engine set the earlier sweeps
already read (the 30 `ags_2xx` zips plus the 1.x and 3.x packs), and the sub-releases it does not carry
were never hosted there. The archive names are misleading and the measurements show it: `ags_205.zip`
is SR-2, `ags_207.zip` is SR-4, `ags_211.zip` is the base 2.11.

## 5. Name matches outside `engines/`

A full-listing search for engine/editor names outside `engines/` returns five files, all of them game
archives (not engine or editor packs) and all left untouched per the do-not-download-game-archives rule:

| path | bytes | name match | what it is |
|---|---|---|---|
| `bicycle/incoming/Akumayo/AGS_Chess.zip` | 620,676 | AGS | AGS game |
| `bicycle/incoming/Vargtass/AGS_Blackjack.zip` | 350,208 | AGS | AGS game |
| `mags/2009/2009-10/Ted_McBinky_and_his_Steam_Engine.rar` | 773,628 | Engine | MAGS game |
| `mags/2010/2010-04/AGS_Footballer_TechDemo.zip` | 3,167,738 | AGS | MAGS game demo |
| `games/2017/WillowHouse_V1_SourceAGS_334.zip` | 80,242,402 | AGS | exported AGS 3.3.4 game project source, not an editor package |

No archive named `sr1`, `sr2`, `sr3`, `ac.exe` or `ac_*` exists outside `engines/`.

## 6. Artifacts

| path | content |
|---|---|
| `/workspace/dl/drive_list_full.txt` | complete folder inventory, 5,083 entries |
| `/workspace/dl/drive_engines/` | the 55 downloaded archives (174 MB) |
| `/workspace/dl/engines_manifest.tsv` | id, name, size of the 55 archives |
| `/workspace/dl/engine_scan.json`, `.tsv` | per-executable measurement (build, stamp, sha256) |
| `/workspace/tools/fetch_drive_folder.py` | fixed lister (`--list-out`, no 400 cap, depth 6) |
| `/workspace/tools/drive_fetch_ids.py` | resumable per-id downloader |
| `/workspace/tools/scan_engine_archives.py` | archive extractor + binary build measurement |
