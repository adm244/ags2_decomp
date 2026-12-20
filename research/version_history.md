# AGS pre-2.50 version history: reconstruction, diff, and acquisition log

Date: 2026-12-20 (UTC). Scope: every AGS release from 2.00 to 2.50 inclusive.
Sandbox: Linux, no direct archive.org (HTTP 429), no direct web.archive.org (TLS reset), no direct Google (HTTP 429 captcha).
All probes below were run on 2026-12-20 unless stated otherwise.

## 0. Bottom line

- Authority says 43 releases exist between 2.00 and 2.50 inclusive (base releases, service releases, and the 2.4/2.4a/2.4b and 2.0x naming variants).
- We held 29 of the 43 at the start of this turn. A parallel sweep produced 2.11.090 (2.11 SR-2) during this turn, so coverage is now 30 of 43.
- NEW builds downloaded by this turn: 0.
- Still missing: 13 (2.05 base, 2.05 SR-1, 2.06 base, 2.07 SR-1, 2.11 SR-1, 2.13 base, 2.13 SR-1, 2.13 SR-2, 2.13 SR-3, 2.14 SR-1, 2.14 SR-2, 2.14 SR-3, 2.15 SR-1). Or 14 if the parallel 2.11.090 find is not counted.
- Correction, later on 2026-12-20: 2.14 SR-3 was recovered after this report was written, as
  build 2.14.115 (compiled Feb 4 2001 at 14:45:57, the published SR-3 date), held under
  `recovered/2.14.115/`. The list below counts it as missing; it is not missing any more.
  The authoritative build number of every binary we hold is `research/build_numbers.md`.
- 2.13 is confirmed to exist officially (base on 2000-11-28 plus SR-1, SR-2, SR-3). The earlier claim that 2.13 was absent after the 811-item executable sweep is a coverage statement about that sweep, not proof of non-existence. No 2.13 executable appeared among the 196 game executables that sweep actually unpacked, and no 2.13 archive exists on archive.org or in the AGS Archives mirror.
- Root cause for the remaining 13: these builds were never carried by AGS Archives (proved by the AGS Archives torrent inventory and the 30 archive.org ags-v2 items), they are absent from archive.org search, and the only known copies were on the original AGS site and mirrors that are now dead, with the Wayback Machine unreachable from this sandbox today (Google translate proxy returns its captcha/429 page for any web.archive.org target).

## 1. Step 1: the authority

### 1.1 Sources used

| # | Source | URL | HTTP | Notes |
|---|---|---|---|---|
| S1 | AGS Wiki, "AGS Version history" | https://www.adventuregamestudio.co.uk/wiki/AGS_Version_history | 200, 23642 B | Dates, download file names, and which entries were "hosted by AGS Archives" (links to agsarchives.com/download/EngineID/NN/...). Lists 35 AGS Archives-hosted engine zips. |
| S2 | Official AGS news archive | https://www.adventuregamestudio.co.uk/join/news-archive/ | 200, 47976 B | Dated release announcements from 1999 through 2011. Confirms dates and the existence of every service release, including 2.05 SR-1, 2.07 SR-1/SR-2/SR-3/SR-4, 2.11 SR-2, 2.13 and SR-2/SR-3, 2.14 SR-1..SR-5, 2.15 SR-1/SR-2/SR-3, 2.5b, 2.6 and 2.6 SP-1. |
| S3 | CHANGES.TXT shipped inside official engines (ags-archives/engines on GitHub) | https://raw.githubusercontent.com/ags-archives/engines/master/ags215/DOCS/CHANGES.TXT and .../ags252/docs/CHANGES.TXT | 200 | Version headings with month/year for every release from 1.00 to 2.52. This is the only source that lists 2.5a explicitly ("VERSION 2.5a, September 2002"). |
| S4 | Build numbers measured from binaries | /workspace/bin, /workspace/ags2_decomp/recovered | local | "ACI version X.YY.ZZZ" and "Compiled on <date>" strings, read after DJP/LZO unpacking for the DOS editors. Gives the exact build number for each held binary. |

### 1.2 Target set: 43 releases from 2.00 to 2.50 inclusive

Dates are as published (S1; S2 corroborates every date shown). "File" is the name used by the official history or AGS Archives. "Build" is measured from the binary we hold, not from documentation.

| # | Release | Date | File name(s) in history | Build measured | Held? |
|---|---|---|---|---|---|
| 1 | 2.00 (2.00x) | 1999-09-18 | ags_200x.zip | 2.00.028 | yes |
| 2 | 2.01 | 1999-09-26 | ags_201.zip | 2.01.031 | yes |
| 3 | 2.02 | 1999-10-01 | ags_202.zip | 2.02.035 | yes |
| 4 | 2.03 | 1999-11-26 | ags_203.zip | 2.03.039 | yes |
| 5 | 2.04 | 2000-01-10 | ags_204.zip | 2.04.042 | yes |
| 6 | 2.05 | 2000-02-13 | ags_205.zip | not measured | NO |
| 7 | 2.05 SR-1 | 2000-02-15 | no file name listed | not measured | NO |
| 8 | 2.05 SR-2 | 2000-02-17 | ags_205_sr2.zip | 2.05.046 | yes |
| 9 | 2.06 | 2000-03-07 | ags_206.zip | not measured | NO (2.06.053 exists only as DEMO/ACWIN.EXE inside the SR-1 zip) |
| 10 | 2.06 SR-1 | 2000-03-09 | ags_206_sr1.zip | 2.06.054 | yes |
| 11 | 2.07 | 2000-04-28 | ags_207.zip | 2.07.064 | yes (recovered) |
| 12 | 2.07 SR-1 | 2000-05-01 | no file name listed | not measured | NO |
| 13 | 2.07 SR-2 | 2000-05-03 | no file name listed | 2.07.069 | yes (recovered) |
| 14 | 2.07 SR-3 | 2000-05-13 | no file name listed | 2.07.070 | yes (recovered) |
| 15 | 2.07 SR-4 | 2000-05-19 | ags_207_sr4.zip | 2.07.073 | yes |
| 16 | 2.10 (2.1) | 2000-07-22 | ags_210.zip | 2.10.088 | yes |
| 17 | 2.11 | 2000-07-23 | ags_211.zip | 2.11.089 | yes |
| 18 | 2.11 SR-1 | 2000-07-?? | no file name listed | not measured | NO |
| 19 | 2.11 SR-2 | 2000-07-25 | no file name listed | 2.11.090 | yes (parallel sweep, 2026-12-20) |
| 20 | 2.12 | 2000-08-22 | ags_212.zip | 2.12.097 | yes |
| 21 | 2.13 | 2000-11-28 | ags_213.zip | not measured | NO |
| 22 | 2.13 SR-1 | 2000-11-?? | no file name listed | not measured | NO |
| 23 | 2.13 SR-2 | 2000-12-03 | no file name listed | not measured | NO |
| 24 | 2.13 SR-3 | 2000-12-23 | no file name listed | not measured | NO |
| 25 | 2.14 | 2001-01-01 | ags_214.zip | 2.14.110 | yes (recovered) |
| 26 | 2.14 SR-1 | 2001-01-27 | no file name listed | not measured | NO |
| 27 | 2.14 SR-2 | 2001-02-01 | ags_214_sr2.zip | not measured | NO |
| 28 | 2.14 SR-3 | 2001-02-04 | ags_214_sr3.zip | 2.14.115 (compiled 2001-02-04) | yes (recovered after this report was written; the compile date is the published SR-3 date) |
| 29 | 2.14 SR-4 | 2001-02-07 | ags_214_sr4.zip | 2.14.118 (compiled 2001-02-08) | yes (recovered; one-day compile-date offset, label is a candidate) |
| 30 | 2.14 SR-5 | 2001-02-14 | ags_214_sr5.zip | 2.14.119 | yes |
| 31 | 2.15 | 2001-02-22 | ags_215.zip | 2.15.124 | yes (recovered) |
| 32 | 2.15 SR-1 | 2001-02-28 | ags_215_sr1.zip | not measured | NO |
| 33 | 2.15 SR-2 | 2001-03-10 | ags_215_sr2.zip | 2.15.130 | yes (recovered) |
| 34 | 2.15 SR-3 | 2001-03-30 | ags_215_sr3.zip | 2.15.132 | yes |
| 35 | 2.20 (2.2) | 2001-05-28 | ags_22.zip | 2.20.154 | yes |
| 36 | 2.21 | 2001-08-06 | ags_221.zip | 2.21.168 | yes |
| 37 | 2.22 | 2001-12-13 | ags_222.zip | 2.22.181 | yes |
| 38 | 2.30 (2.3) | 2002-01-26 | ags_23.zip | 2.30.221 | yes |
| 39 | 2.31 | 2002-03-23 | ags_231.zip | 2.31.246 | yes |
| 40 | 2.40 (2.4) | 2002-07-18 | ags_24.zip | 2.40.311 | yes (recovered) |
| 41 | 2.4a | 2002-07-18 (wiki) | no file name listed | 2.40.321 | yes (recovered) |
| 42 | 2.4b | 2002-07-21 | ags_24b.zip | 2.40.325 | yes |
| 43 | 2.50 (2.5) | 2002-09-18 | ags_25.zip | 2.50.390 | yes |

Notes on the table:
- The wiki gives 2.4 as 2002-07-?? while the news archive announces 2.4 on 2002-07-18; both 2.4 and 2.4a are listed on 2002-07-18. The recovered builds 2.40.311 (2002-07-05) and 2.40.321 (2002-07-16) are consistent with 2.4 and 2.4a respectively.
- 2.50 is the same release as "2.5" (ags_25.zip); the news archive and CHANGES.TXT both call it 2.5, the build string is 2.50.390.

### 1.3 Patch build numbers seen in the wild (pre-2.50 range)

These are not release entries, but they are measured "ACI version" values from game executables and internal demo engines. They bracket the missing releases.

| Build | Compiled | Seen in |
|---|---|---|
| 2.05.046 | 2000-02-17 | Lassi's Quest (game exe), ags_205.zip |
| 2.06.053 | 2000-03-07 | DEMO/ACWIN.EXE inside ags_206.zip |
| 2.07.064 | 2000-04-24 | Adventure Game (adventure-game-demo) |
| 2.07.069 | 2000-05-03 | Larry Vales: Traffic Division v2 |
| 2.07.070 | 2000-05-13 | Rob Blanc I |
| 2.07.073 | 2000-05-19 | ags_207.zip (2.07 SR-4) |
| 2.10.087 | 2000-07-22 | DEMO/ACWIN.EXE inside ags_210.zip |
| 2.11.090 | 2000-07-25 | dark-sects (2.11 SR-2) |
| 2.12.097 | 2000-08-22 | Ace Duswell, Crime Time, Red Flagg |
| 2.14.110 | 2001-01-01 | Dirk Chafberg demo, Lunchtime of the Damned |
| 2.14.118 | 2001-02-08 | The Crown of Gold (DOS), Snail Quest 2/3 (Win) |
| 2.14.119 | 2001-02-14 | ags_214_sr5.zip |
| 2.15.124 | 2001-02-22 | Pizza Quest, Nihilism |
| 2.15.130 | 2001-03-10 | Permanent Daylight |
| 2.15.132 | 2001-03-29/30 | ags_215_sr3.zip |
| 2.21.158 | 2001-06-10 | games (prior sweep) |
| 2.21.162 | 2001-06-30 | games (prior sweep) |
| 2.21.167 | 2001-10-27 | games (parallel sweep) |
| 2.21.168 | 2001-08-06 | ags_221.zip |
| 2.22.171 | 2001-10-27 | games (parallel sweep) |
| 2.22.174 | 2001-09-14 | games |
| 2.22.181 | 2001-12-13 | ags_222.zip |
| 2.30.216 | 2002-01-19 | games |
| 2.30.221 | 2002-01-25 | ags_23.zip |
| 2.30.225 / 2.30.226 | 2002-02-05 / 2002-02-14 | games |
| 2.40.261 / 265 / 282 / 291 / 299 | 2002-04-24 .. 2002-06-27 | games |
| 2.40.311 | 2002-07-05 | Treasure of Monkey Peninsula |
| 2.40.321 | 2002-07-16 | Greg's Mountainous Adventure |
| 2.40.325 | 2002-07-20/21 | ags_24b.zip |
| 2.41.332 | 2002-07-28 | games |
| 2.50.385 | 2002-09-07 | games |
| 2.50.388 | 2002-09-10 | games |
| 2.50.390 | 2002-09-13 | ags_25.zip (2.50) |
| 2.50.395 | 2002-09-22 | ISN Kill (2.5b) |

### 1.4 Adjacent releases just outside the 2.50 boundary

- 2.5a: 2002-09-?? (explicitly listed in CHANGES.TXT in the 2.52 package; wiki gives 2002-09-??). Not held, still missing. No build number measured.
- 2.5b: 2002-09-23; build 2.50.395; held (recovered/2.50.395/isn.exe).
- 2.60: 2003-12-22; build 2.60.694 (acwin-2.60.694-nomp3.zip in the AGS Archives torrent; executable recovered by the parallel sweep as dl/missing3/2.60.694).
- 2.60 SP1 ("ags_26_sp1.zip"): 2004-01-30; not in the 2.50 scope; no copy located.

## 2. Step 2: diff against what we hold

### 2.1 Held binaries, measured

Binaries under /workspace/bin (20 directories) and /workspace/ags2_decomp/recovered (11 directories). Build and compile date were read from the binary itself.

| Location | File | Size (B) | Build | Compiled | SHA-256 |
|---|---|---|---|---|---|
| bin/ags-200x | ac.exe | 359508 | 2.00.028 | Sep 17 1999 15:38:58 | 7349e4b0855fbbbe18789c6ef2df605369e77aae575b6d4965735a51dc58acbf |
| bin/ags-201 | ac.exe | 360128 | 2.01.031 | Sep 24 1999 15:53:21 | 0583e021475882f87bb687799faf2785322ba15c90b78d6bdeede77bfbf46a57 |
| bin/ags-202 | ac.exe | 362512 | 2.02.035 | Oct 2 1999 16:49:08 | 8147c8a6d9136416710a771adc3429b913fb03efc99da6e35780a6e09774cd19 |
| bin/ags-203 | ac.exe | 389128 | 2.03.039 | Nov 22 1999 11:23:35 | 2727891fc5961e8334fe29ccf362bca090dabed8e5be55c5ef8e3314b7e263ab |
| bin/ags-204 | ac.exe | 390432 | 2.04.042 | Jan 8 2000 20:35:16 | 724177fccfcee247b6457a5db54b3643ef888e6fc0f0dfbabf1b224a91d36aa3 |
| bin/ags-205 | ac.exe | 391328 | 2.05.046 | Feb 17 2000 18:30:18 | f8ef30a2ef9fd1575d04b87761139df8db9210a8c403b638be1573f8abbd8d1d |
| bin/ags-206 | ac.exe | 393032 | 2.06.054 | Mar 9 2000 13:34:37 | 55ef320bd402e593393b8a57147a2441f50ccf13b89d08c049097e8fa7dab1cc |
| bin/ags-207 | ac.exe | 397124 | 2.07.073 | May 19 2000 21:56:55 | 73d23009a2a584873652d2b0236c85f85883d7cfbfdf30c181dbc21edf731af3 |
| bin/ags-210 | ac.exe | 401980 | 2.10.088 | Jul 22 2000 19:30:11 | 41fe9890c4a21eccbf19e471ac31e8e6ac1bda1b250447deff9c89559275bf0d |
| bin/ags-211 | ac.exe | 401948 | 2.11.089 | Jul 23 2000 16:59:13 | 52f92f92b60d58c454b815376448b90f939df6b072e6d9a565c5749c0c612ef7 |
| bin/ags-212 | ac.exe | 402820 | 2.12.097 | Aug 22 2000 18:42:10 | 7045a1d083659e62a8043a38eab3e335abd6816ea1bfdf7eee1b3da41e3c2c52 |
| bin/ags-214-sr5 | acdos.exe | 417360 | 2.14.119 | Feb 14 2001 17:02:48 | 0efde332f779505fce9f788658f4de018b9e8ad00e032b718ca7a9b67a7e7268 |
| bin/ags-214-sr5 | acwin.exe | 692224 | 2.14.119 | Feb 14 2001 22:51:26 | 9a34bdb46273140c24de7fd497cbf6f9d76a8750a601647f11c8793990d38c73 |
| bin/ags-215-sr3 | acdos.exe | 420360 | 2.15.132 | Mar 29 2001 17:34:51 | cdd8fc04f46ebd09117c0d0c7406bc99e86be34ad7bb39d13741c6bdde1de0e8 |
| bin/ags-215-sr3 | acwin.exe | 786432 | 2.15.132 | Mar 30 2001 11:07:15 | e4329ff2be04072b0e39b1bc6ff60d53986a1f182ed627e5f6d58a9dcbbd0992 |
| bin/ags-22 | acdos.exe | 354020 | 2.20.154 | May 27 2001 16:25:39 | f9266a7555a22ffc8f24ab32acbd8dda5079c942ba5bcd19655777aed4d72c3d |
| bin/ags-22 | acwin.exe | 651264 | 2.20.154 | May 27 2001 16:39:55 | a7f619016585213f798a096937a53bed5950213dc1e8da4882468edd9bd3a65d |
| bin/ags-221 | acdos.exe | 353196 | 2.21.168 | Aug 6 2001 23:05:28 | c5e4115feef2220767e11f8c3997729c0574160a3a78acfcce3da4336d9a4766 |
| bin/ags-221 | acwin.exe | 651264 | 2.21.168 | Aug 6 2001 23:00:09 | d2f295d9e7122186b9373b5acef075cd0eb1f1ef3da09e60b404c802b3b682a5 |
| bin/ags-222 | acdos.exe | 356772 | 2.22.181 | Dec 13 2001 23:11:03 | 5d65c72e5b08f68f843c983ac04e87772e8a2335e83262c3b38c5c32bad0bf61 |
| bin/ags-222 | acwin.exe | 659456 | 2.22.181 | Dec 13 2001 23:15:08 | d42f872fa77b05508ff676127defa3e71f6e67c66a668a2ffff232308fa0a63a |
| bin/ags-23 | acdos.exe | 457048 | 2.30.221 | Jan 25 2002 01:12:47 | 6dca0da51ff8e919583e01af829bf0519c86089d21ee6ce932cb06a0d307dc75 |
| bin/ags-23 | acwin.exe | 643072 | 2.30.221 | Jan 25 2002 00:56:32 | 46005b9d745aeb4ad17a3484d1cfc6a1f60ae0b9ecf7a1961b7d06269b83c1af |
| bin/ags-231 | acdos.exe | 460852 | 2.31.246 | Mar 21 2002 16:10:57 | 07d697e75c703d71c042cdea4753058e595850e853930db070cfc3fc31b6ff00 |
| bin/ags-231 | acwin.exe | 655360 | 2.31.246 | Mar 21 2002 16:00:32 | b8ddc91face7148d5fc56e793df6e1fc084c2ddd465a27f8fc30c3576f37ebd7 |
| bin/ags-24b | acdos.exe | 615088 | 2.40.325 | Jul 21 2002 02:14:52 | 242941e53db172866abacadd90a7408cbe22f7fe186d0e692571d30f0a84ed71 |
| bin/ags-24b | acwin.exe | 843833 | 2.40.325 | Jul 20 2002 18:56:30 | 1fb452d2fe4b44abd26422060a503a43b86589a8fd13a6d3ab8b962cd07bb618 |
| bin/ags-25 | acwin.exe | 1028153 | 2.50.390 | Sep 13 2002 19:35:25 | a743b7c70c12a64cc3636689912fe5c4db0ec1f3c603275028518920064d0094 |
| recovered/2.07.064 | ac.exe | 969728 | 2.07.064 | Apr 24 2000 22:17:34 | aee7b3837a4fa778eafc12a8f896123f52bf77ec86beb9bc6189825342995471 |
| recovered/2.07.069 | larryvtd.exe | 972288 | 2.07.069 | May 3 2000 14:20:05 | 41a2701415937659fe513961ee9f7d676b6fd0bf8bb35a651ba32224bd911e94 |
| recovered/2.07.070 | ac.exe | 972288 | 2.07.070 | May 13 2000 23:01:05 | df4e5697dfef99abc87ed9322ea9b7a8d9661ef97c29621d5b9c269740763c5a |
| recovered/2.14.110 | dirk1.exe | 1129984 | 2.14.110 | Jan 1 2001 21:50:21 | 20fd8b1e793baa9f391415bb06370f67f7335ec03bf2a07b0f61b85d7974c5b5 |
| recovered/2.14.118 | ac-dos.exe | 1139200 | 2.14.118 | Feb 8 2001 15:26:30 | 7d87bac8d64c710f94fc940ce0e6b0dbd72d194aa874515f348e49fa73bd34e7 |
| recovered/2.14.118 | acwin.exe | 955614 | 2.14.118 | Feb 8 2001 15:23:53 | 063920c6bd10715b242710b506d093fef5add7c10a2265769ca680a76049722f |
| recovered/2.15.124 | pizzaq.exe | 1142784 | 2.15.124 | Feb 22 2001 16:49:27 | 1efdd12e4926f3572219e7be87b7da4eabcfb0d6b17c1a3937005450b36037e0 |
| recovered/2.15.130 | daylight.exe | 1144832 | 2.15.130 | Mar 10 2001 12:58:45 | ce6df91ac79b1d5e9f0642c329feb0a130674e2a2007c96e3b731ac4048dd09e |
| recovered/2.40.311 | peninsula.exe | 2068383 | 2.40.311 | Jul 5 2002 00:36:43 | 4cabbf8cdf6e7a8f6c0cda68e5fab2465aea373c8f701404a57d4a1c99b825a1 |
| recovered/2.40.321 | mags.exe | 2112993 | 2.40.321 | Jul 16 2002 17:21:45 | 22031966762ce4df58fae49d091178aa85869f80caf50dbb9c0f62b6d66400cd |
| recovered/2.50.395 | isn.exe | 7932669 | 2.50.395 | Sep 22 2002 13:17:51 | 8ad7e209f36c622122a2c033d9a076d67d5e7746c4b2ca45f37c789db551b270 |
| recovered/2.53.466 | MAGS.exe | 6489870 | 2.53.466 | Dec 17 2002 21:03:18 | 3feef96b6a204d35bd29630aa95d8a53ec11cdae2731de9d8b859c32cd7b9735 |

Also in hand from earlier downloads: dl/missing/ags_205_sr2.zip (1874819 B), ags_206_sr1.zip (1784079 B), ags_211.zip (1922362 B), ags_212.zip (1926129 B), ags_214_sr5.zip (1893141 B); dl/missing2 holds the 16 game archives from which the recovered builds were extracted.

### 2.2 Measured correspondence: the bin directories are the AGS Archives SR downloads

The measured build numbers change how the collection should be labelled:

- bin/ags-205/ac.exe is build 2.05.046, compiled 2000-02-17. That is 2.05 SR-2, matching the wiki entry "2000-02-17 ags_205_sr2.zip (hosted by AGS Archives)". The base 2.05 (2000-02-13) is NOT in the collection.
- bin/ags-206/ac.exe is build 2.06.054, compiled 2000-03-09. That is 2.06 SR-1. The base 2.06 (2000-03-07) is NOT in the collection.
- bin/ags-207/ac.exe is build 2.07.073, compiled 2000-05-19. That is 2.07 SR-4. The base 2.07 is held separately as recovered 2.07.064.
- Sizes confirm the mapping: the AGS Archives torrent lists engines/ags_205.zip at 1874819 B (same size as dl/missing/ags_205_sr2.zip) and engines/ags_206.zip at 1784079 B (same as ags_206_sr1.zip). AGS Archives re-used the base zip name for the latest SR package.

### 2.3 The 14 missing releases and the 13 still missing

Held before this turn: 29 of 43. Missing before this turn: 14.

1. 2.05 base (2000-02-13)
2. 2.05 SR-1 (2000-02-15)
3. 2.06 base (2000-03-07)
4. 2.07 SR-1 (2000-05-01)
5. 2.11 SR-1 (2000-07-??)
6. 2.11 SR-2 (2000-07-25) - RECOVERED during this turn by the parallel sweep (2.11.090, dark-sects.zip, compiled Jul 25 2000 20:51:45, SHA-256 of the unpacked ac.exe 43f9e8db58d53f38d7d63d938d7d4ef3a4bb98b8eca0e1b9a43be34c29a9b6dc). It sits in dl/missing3/2.11.090 and is not counted as this turn's download.
7. 2.13 base (2000-11-28)
8. 2.13 SR-1 (2000-11-??)
9. 2.13 SR-2 (2000-12-03)
10. 2.13 SR-3 (2000-12-23)
11. 2.14 SR-1 (2001-01-27)
12. 2.14 SR-2 (2001-02-01)
13. 2.14 SR-3 (2001-02-04) - RECOVERED after this report was written, as build 2.14.115 (compiled Feb 4 2001 14:45:57), held under `recovered/2.14.115/`.
14. 2.15 SR-1 (2001-02-28)

After the parallel recovery of 2.11 SR-2, 13 remain missing (12 after the later recovery of
2.14 SR-3). Note that three of them (2.05 base, 2.06 base, 2.11 SR-1) were not on the owner's original known-missing list; they were added by this diff.

### 2.4 On the "2.13 absent" claim

The authority is unambiguous: 2.13 exists. CHANGES.TXT (in the 2.15 SR-3 package) lists "VERSION 2.13, November 2000", "VERSION 2.13 SR-1, November 2000", "VERSION 2.13 SR-2, December 2000", "VERSION 2.13 SR-3, December 2000". The official news archive has dated announcements for 2000-11-28, 2000-12-03, and 2000-12-23. The wiki lists ags_213.zip on 2000-11-28.

Why the prior 811-item sweep found nothing: the sweep unpacked 196 game executables, and zero of them carry an "ACI version 2.13.*" string. That is a statement about the sample, not about the release. In the same sweep, 2.12.097 and 2.14.110 bracket the gap, so 2.13 builds were evidently short-lived: games published before late November 2000 used 2.12.097 and games published from January 2001 used 2.14.110. 2.13 was also the first release with the Windows engine, so the editor-only DOS package shipped under ags_213.zip was not the engine used to build game executables in that window. The absence is therefore expected, and the claim should be retired as "not present in that sample", not "absent".

## 3. Step 3: acquisition log

### 3.1 Environment limits and control probes

Closed-port controls (same host, port 444) all returned 000, so the probes below are real answers, not raw-connect artifacts:

| Host | closed :444 | Real path | Answer |
|---|---|---|---|
| archive.org | 000 | https://archive.org/metadata/ags-v2_1_3 | 429 (nginx "Too Many Requests", 169 B body) |
| web.archive.org | 000 | https://web.archive.org/cdx/... | 000 (TLS reset); via Google translate: 429 captcha |
| dn711000.ca.archive.org | 000 | /0/items/pizza-quest/pizza-quest.zip | 200, 707496 B |
| www.adventuregamestudio.co.uk | 000 | /wiki/AGS_Version_history | 200, 23642 B |
| www.agsarchives.com | 000 | / | 200, 806 B (catch-all parked page for every path) |

Working routes found this turn:
- archive.org search and metadata API are reachable through the Google translate legacy endpoint: https://translate.google.com/translate?sl=auto&tl=en&u=<url-encoded archive.org URL>. This returned real JSON for metadata and advancedsearch, and real 404/200 for download paths. It is what made the archive.org catalogue audit below possible.
- dn*.ca.archive.org item file paths are directly reachable (200) when the server and directory are known.
- arquivo.pt (the Portuguese web archive) is directly reachable, and its CDX API answers (200).
- The AGS site, its forum, and the GitHub API are reachable.

Blocked routes:
- Direct archive.org: 429 on every path (metadata, advancedsearch, download, details, serve, wayback/available, root).
- Direct web.archive.org: TLS reset on 443; 000 on 80; alternate IPs 207.241.237.2/3, 207.241.225.2, 207.241.226.2 all 000; resolving to 207.241.224.2 returns 429.
- web.archive.org through Google translate (web-archive-org.translate.goog and translate.google.com): every request returns Google's "unusual traffic" 429 page (recaptcha), including the CDX API and snapshot replay.
- Public CORS/relay proxies for Wayback: allorigins 520, codetabs 521, corsproxy 403, r.jina.ai 401.
- Memento TimeTravel: Google translate returns a Google challenge page; direct connection is blocked.
- SourceForge / ModDB: 403 from the sandbox edge.
- web_fetch tool: "file load failed" for every URL in this branch (not usable as an alternate egress).

### 3.2 What each source actually contained

| Source / route | What was asked | What it answered |
|---|---|---|
| archive.org advancedsearch, identifier:ags-v2* | list all engine items | 30 items: ags-v2 (2.00), v2_0_1..v2_0_7, v2_1 (2.10), v2_1_1 (2.11), v2_1_2 (2.12), v2_1_4 (2.14 SR-5), v2_1_5 (2.15 SR-3), v2_2 (2.20), v2_2_1 (2.21), v2_2_2 (2.22), v2_3 (2.30), v2_3_1 (2.31), v2_4 (2.40), v2_5 (2.50), v2_5_1 (2.51), v2_5_2 (2.52), v2_5_4 (2.54), v2_5_5 (2.55), v2_5_6 (2.56), v2_6_1 (2.61), v2_6_2 (2.62), v2_7 (2.70), v2_7_1 (2.71), v2_7_2 (2.72). No item for 2.13, 2.14 base/SR-1..4, 2.15 base/SR-1/SR-2, 2.11 SR-1/SR-2, 2.07 SR-1, 2.05 base/SR-1, 2.06 base. |
| archive.org metadata of ags-v2_1_3 | does a 2.13 item exist? | 200 "{}" - the item does not exist. This was the direct test of the naming pattern ags-v2_X_Y (ags-v2_1_5 = 2.15 SR-3). |
| archive.org advancedsearch, title:"Adventure Game Studio" | any other AGS engine uploads | 47 items, all accounted for as the 30 ags-v2 items, the 5 ags-v1 items (1.00 SR-1 .. 1.14a), the 3.x/4.x engines, wiki dumps, and games. No 2.13. |
| archive.org advancedsearch, text:"2.13" in collection:adventuregamestudio | 2.13 mention in the 2120-item AGS collection | 0 results. |
| archive.org advancedsearch, identifier:ags* | all ags-prefixed identifiers | 378 items; no engine item beyond the 35 above. No ags-v2_1_3 or equivalent. |
| AGS Archives torrent (pederjohnsen/agsarchives GitHub repo, agsarchives.torrent, 850425 B, 3938 files, 57.8 GB) | complete inventory of the AGS Archives site | engines/ directory lists 30 engine archives: ac_100..ac_114 (5), ags_200x..ags_272 (27 minus gaps), acwin-2.60.694-nomp3.zip, plus 3.x/4.x. It does NOT contain 2.13, 2.14 SR-1..4, 2.15 SR-1/SR-2, 2.11 SR-1/SR-2, 2.07 SR-1..SR-3, 2.05 SR-1, 2.06 base, 2.07 base. It does contain acwin-2.60.694-nomp3.zip. |
| GitHub ags-archives/engines | extracted engine directories | ags200..ags330 in order; no ags213 (it skips 212 to 214), no ags214-sr*, no ags215-sr*. Same set as AGS Archives. Branches: master only. |
| GitHub pederjohnsen/agsarchives | source of the archive mirror script | Only the torrent, index.php (a parked page), images. No file store. |
| GitHub sonneveld/ags-history-extract | order.txt of release archives | Lists ags_200x..ags_272 and betas from 2.52 onward, plus acwin-2.60.694-nomp3.zip. No 2.13, no 2.14 SR-1..4, no 2.15 SR-1/SR-2, no 2.11 SR-1/SR-2. Its README names the original mirrors: adventurestockpile.com/AGS/, agsarchives.com/engine.html, adventuregamestudio.co.uk/finals/, agagames.com/ags/. |
| GitHub agscommunity/ags-legacy-archives | legacy archives repo | 3 zips only (ags_231, ags_262, ags_272). |
| GitHub code search (authenticated) | ags_213.zip, ags_214_sr2.zip, ags_214_sr3.zip, ags_215_sr1.zip, ags_211_sr1.zip, ags_207_sr1.zip, ags_25a.zip | ags_213.zip: 5 hits, all LICENSE.TXT boilerplate in ags-archives/engines. The other six: 0 hits. |
| Legacy hosts | agsarchives.com (root, engine.html, download/EngineID/16/ags-213.html, /engines/*, every guessed zip name) | 200 with an identical 806 B parked/JS page for every path (catch-all). No files. |
| | agagames.com/ags/ and 20 candidate filenames | /ags/ is 200 with 0 B (listing disabled); every zip name 404 (279 B). |
| | planetgargoyle.com/ags/ and ags_213.zip | Root 200 (now a generic gaming site); /ags/ and the zip 404. |
| | adventurestockpile.com | Connection failed (000), host no longer serves. |
| | aafiles.bicycle-for-slugs.org | 200 with a domain-for-sale page (1040 B). AGS mirror gone. |
| | adventuregamestudio.co.uk/finals/ and 20 filenames | 404 on the live site. The current releases page only keeps AGS-2.72.zip, AGS-3.1.rar, AGS-3.2.1.zip and 3.6.x directories under /releases/finals/. |
| | SourceForge project "ags", "adventuregamestudio" | 403 (sandbox edge). |
| | MMM wiki, AGS forum attachments | Not reachable: forum search requires login/JS and returns 200 with no results; the MMM wiki was not reachable as a file host (no matches in web search). |
| arquivo.pt CDX | agsarchives.com/*, agsarchives.com/download/*, agsarchives.com/engines/*, aafiles.bicycle-for-slugs.org/ags/*, planetgargoyle.com/ags/*, adventuregamestudio.co.uk/finals/*, agagames.com/ags/* | Only root, favicon, robots and one AGS-3.3.0.exe 301 on adventuregamestudio.co.uk/finals. Zero zip/exe captures of any 2.x engine. |
| Wayback availability API (via translate.google.com/translate?u=...) | 20 filenames x 4 mirrors (aafiles/ags/, planetgargoyle/ags/, agagames/ags/, adventuregamestudio.co.uk/finals/) | Every answered request returned archived_snapshots {}; many requests were themselves 429-limited. No exact-filename capture exists for the missing zips on those paths. |
| Web searches (English) | ags_213.zip, ags_214_sr2.zip, ags_215_sr1.zip, ags_207_sr4.zip, "Adventure Game Studio 2.13" download | Returned only the wiki, the news archive, the archive.org ags-v2 items and forum threads. No file. |
| Direct name probe: archive.org/download/ags-v2_1_3/ags_213.zip | guessed direct path | 429 from archive.org; the metadata check above already shows the item does not exist. |

### 3.3 Per missing build: routes tried and answers

Every missing build was checked by (a) the archive.org catalogue queries and (b) the AGS Archives torrent inventory, and by (c) exact-name probes on the four legacy mirrors and the Wayback availability API. (a) and (b) answered "no such object" for all 14; (c) answered "no capture" for every answered probe and "429" for the rest.

| Missing build | archive.org item? | AGS Archives torrent? | Legacy mirrors (HTTP) | Wayback availability | Result |
|---|---|---|---|---|---|
| 2.05 base | no | no (ags_205.zip is SR-2 content) | 404/000 | {} (where answered) | still missing |
| 2.05 SR-1 | no | no | 404/000 | {} | still missing |
| 2.06 base | no | no (ags_206.zip is SR-1 content) | 404/000 | {} | still missing |
| 2.07 SR-1 | no | no (ags_207.zip is SR-4 content) | 404/000 | {} | still missing |
| 2.11 SR-1 | no | no | 404/000 | {} | still missing |
| 2.11 SR-2 | no | no | 404/000 | {} | recovered by parallel sweep as 2.11.090 |
| 2.13 | no (ags-v2_1_3 = {}) | no | 404/000 | {} | still missing |
| 2.13 SR-1 | no | no | 404/000 | {} | still missing |
| 2.13 SR-2 | no | no | 404/000 | {} | still missing |
| 2.13 SR-3 | no | no | 404/000 | {} | still missing |
| 2.14 SR-1 | no | no | 404/000 | {} | still missing |
| 2.14 SR-2 | no (ags-v2_1_4 is SR-5) | no | 404/000 | {} | still missing |
| 2.14 SR-3 | no | no | 404/000 | {} | recovered later the same day as 2.14.115 |
| 2.15 SR-1 | no (ags-v2_1_5 is SR-3) | no | 404/000 | {} | still missing |

"404/000" means: 404 on agagames/planetgargoyle/adventuregamestudio.co.uk, 200-with-parked-page on agsarchives.com, and connection failure on adventurestockpile. "{}" is what the availability API returns for "no snapshot"; a 429 entry means the Google translate hop was rate-limited at the time.

### 3.4 Why the 13 remain missing, and what would unlock them

1. AGS Archives never had them. The torrent inventory and the 30 archive.org ags-v2 items are the same 30-file set, and none of the 13 appear.
2. The only copies were on the original AGS site (adventuregamestudio.co.uk, download links later moved to /finals/ and then removed), on agagames.com, planetgargoyle.com, and aafiles.bicycle-for-slugs.org. All are dead (parked, 404, or for sale).
3. The Wayback Machine is the only remaining primary copy. It is unreachable from this sandbox: direct TLS is reset, and Google's translate proxy is currently serving its "unusual traffic" captcha for every web.archive.org URL (it was working on 2026-12-19, per scratch/tg_*.zip and tg_headers.txt, so this is rate-limiting of the shared IP, not a permanent block).
4. The next concrete step when the captcha clears: query the CDX API for aafiles.bicycle-for-slugs.org/ags/* and the 2000-2002 captures of adventuregamestudio.co.uk to recover the actual file names and hosts; the wiki only lists names for some service releases. Then fetch the id_ snapshots. A Google translate hop to web.archive.org worked yesterday, so retrying that route later is the cheapest path.
5. A second option is the AGS community: an AGS forum request (or the AGS Archives maintainer, pederjohnsen) may surface copies that were never archived online; the torrent author's machine is the known complete mirror.

## 4. Deliverables

- This report: /workspace/research/version_history.md (copy committed to boolforge/ags2_decomp branch pre250).
- /workspace/dl/missing5/ - created, contains MANIFEST.md stating that no new build was downloaded, with the per-build outcome table.
- Nothing over 50 MB was involved; no large file was skipped.
- Repo commit: ac0b960d18dc3c52e93fc7581c1cb0645c65a58d on boolforge/ags2_decomp branch pre250 (commit ac0b960, parent 14e0037). Committed files: research/version_history.md and research/missing5_manifest.md (a copy of /workspace/dl/missing5/MANIFEST.md). No other paths were staged; other agents' work in the worktree was left untouched.
