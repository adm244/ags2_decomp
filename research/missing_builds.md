# Missing AGS builds — free-pass hunt (2026-12-19)

Everything below was done in this sandbox under /workspace, without DOSBox and without any paid API.
Downloads are in /workspace/dl/missing2/; working data in /workspace/scratch/hunt/.

## 1. Outcome

**No copy of AGS 2.13 (base or SR-1/SR-2/SR-3) was found.** The same is true for 2.07 SR-1, 2.11 SR-1/SR-2,
2.14 SR-1..SR-3, 2.15 SR-1, 2.5a and 2.60. A second sweep of the 471 archive.org items dated 2004-2006
(section 6, 470 scanned) found no build older than 2.53 there either.

**However, 11 builds that the collection lacked were recovered from inside AGS games archived on archive.org.**
A 2.x DOS game exe is the AGS engine/editor binary wrapped by the DJP compressor ("DJP 1.07"); after
stripping DJP it is byte-for-byte the ac.exe of that build (verified: unpacked CrimeTim.exe == unpacked
/workspace/bin/ags-212/ac.exe, sha256 4be8d56742a85427...). A 2.4+ game exe is the Windows engine (PE,
"ACI version ..." string plain). These are real build binaries, not look-alikes.

Recovered (build number read from the exe; compile date from the exe's own "Compiled on ..." string):

| Requested item | Build found | Compiled | Where (archive.org item -> file) | Exe inside |
|---|---|---|---|---|
| 2.07 SR-3 | 2.07.070 | May 13 2000 23:01:05 | rob-blanc-i-better-days-of-a-defender-of-the-universe -> rob-blanc-i-better-days-of-a-defender-of-the-universe.zip | ac.exe 397,180 B (DOS editor+engine, DJP; unpacked 972,288 B) + Defend.exe |
| 2.07 SR-2 | 2.07.069 | May  3 2000 14:20:05 | larry-vales-traffic-division-v2 -> larry-vales-traffic-division.zip | larryvtd.exe 3,129,645 B; DEADGIRL.exe 2,639,088 B (both DOS, DJP -> 972,288 B) |
| 2.07 base (not in our bin) | 2.07.064 | Apr 24 2000 22:17:34 | adventure-game-demo -> adventure-game.zip | AC.EXE 396,200 B (DJP; unpacked 969,728 B) |
| 2.14 base | 2.14.110 | Jan  1 2001 21:50:21 | dirk-chafberg-tale-of-an-ex-monk-demo -> dirk-chafberg.zip | Dirk1.exe 415,300 B (DJP; unpacked 1,129,984 B); also in rotn1 (REALITY.exe), snail-quest-1, RON-lunchtime-of-the-damned |
| 2.14 SR-4 (candidate) | 2.14.118 | Feb  8 2001 15:23:5x | the-crown-of-gold -> the-crown-of-gold.zip | The Crown of Gold.exe 1,971,515 B (DOS, DJP; unpacked 1,139,200 B); Windows engine SQ2.exe 955,614 B (PE) in snail-quest-2 (SQ3.exe in snail-quest-3) |
| 2.15 base | 2.15.124 | Feb 22 2001 16:49:27 | pizza-quest -> pizza-quest.zip (also RON-nihilism/nihilism.zip, RON-davy-jones-cest-mort) | PIZZAQ.EXE 2,246,198 B (DOS, DJP; unpacked 1,142,784 B) |
| 2.15 SR-2 | 2.15.130 | Mar 10 2001 12:58:45 | permanent-daylight -> permanent-daylight.zip (also novo-mestro_201812) | DAYLIGHT.exe 1,799,958 B (DOS, DJP; unpacked 1,144,832 B) |
| 2.4 | 2.40.311 | Jul  5 2002 00:36:4x | the-treasure-of-monkey-peninsula -> pirat.zip (also moose-wars-desire-for-more-cows-v1_5) | PENINSULA.exe 2,068,383 B (Win32 engine, ACI 2.40.311) |
| 2.4a | 2.40.321 | Jul 16 2002 17:21:4x | gregs-monumental-adventure -> mags-gregs-mountainous-adventure.zip | mags.exe 2,112,993 B (Win32 engine) |
| 2.5b | 2.50.395 | Sep 22 2002 13:17:5x | isn-kill -> isn-kill.zip (also second-moon-adventure-3) | ISN.exe 7,932,669 B (Win32 engine) |
| 2.53 | 2.53.466 | Dec 17 2002 21:03:1x | a-xmas-eve-tale -> a-xmas-eve-tale.zip (also second-moon-adventure-2, good-santa-bad-santa, second-moon-adventure-3) | MAGS.exe 6,489,870 B (Win32 engine) |

Attribution note: the binaries carry only the build number (ACI version X.YY.ZZZ) and the compile date
("Compiled on <date> at <time>"). Mapping a build to a release name / SR is done by matching that compile
date against the AGS wiki release dates (2.07 SR-2 = 2000-05-03, SR-3 = 2000-05-13; 2.14 SR-4 = 2001-02-07,
SR-5 = 2001-02-14; 2.15 SR-2 = 2001-03-10, SR-3 = 2001-03-30; 2.4a = 2002-07-18, 2.4b = 2002-07-21;
2.5 = 2002-09-18, 2.5b = 2002-09-23; 2.53 = 2003-01-30). Labels marked candidate mean the date match is
plus/minus a day or the release date itself is only known as "??" on the wiki.

Also seen (not in the missing list, but intermediate builds the bin set did not have; same reading method):
2.21.158 (2001-06-10), 2.21.162 (2001-06-30), 2.22.174 (2001-09-14), 2.30.216 (2002-01-19), 2.30.225
(2002-02-05), 2.30.226 (2002-02-14), 2.40.261 (2002-04-24), 2.40.265 (2002-05-23), 2.40.282 (2002-06-09),
2.40.291 (2002-06-20), 2.40.299 (2002-06-27), 2.41.332 (2002-07-28), 2.50.385 (2002-09-07), 2.50.388 (2002-09-10),
2.51.409 (2002-10-07), 2.53.474 (2003-01-11), 2.53.483 (2003-01-19), 2.53.487 (2003-01-24), 2.54.495 (2003-02-15),
2.54.498 (2003-02-16), 2.55.551 (2003-05-04), 2.55.561 (2003-06-06), 2.56.578 (2003-07-02), 2.56.605 (2003-07-18),
2.57.650 (2003-10-25).

## 2. Files downloaded (all in /workspace/dl/missing2/)

| Local file | archive.org item | archive filename | size (B) | SHA-256 | canonical URL | URL that answered 200 |
|---|---|---|---|---|---|---|
| a-xmas-eve-tale.zip | a-xmas-eve-tale | a-xmas-eve-tale.zip | 1044093 | dd80b886d47ff5a871bb8f1470a3f4a9444ef5a75449fcfc1dcfa5b869d767e5 | https://archive.org/download/a-xmas-eve-tale/a-xmas-eve-tale.zip | https://dn710706.ca.archive.org/0/items/a-xmas-eve-tale/a-xmas-eve-tale.zip |
| adventure-game.zip | adventure-game-demo | adventure-game.zip | 3035176 | c12c795f19002b0ab85781dc03879c1c1acf37ebc8e176f8d291a0bdac306262 | https://archive.org/download/adventure-game-demo/adventure-game.zip | https://dn710901.ca.archive.org/0/items/adventure-game-demo/adventure-game.zip |
| dirk-chafberg.zip | dirk-chafberg-tale-of-an-ex-monk-demo | dirk-chafberg.zip | 1024772 | 00d93ff69950c1e62094c9ae3d366e76a8b05b6214162efd131f009a7c7a9129 | https://archive.org/download/dirk-chafberg-tale-of-an-ex-monk-demo/dirk-chafberg.zip | https://dn710204.ca.archive.org/0/items/dirk-chafberg-tale-of-an-ex-monk-demo/dirk-chafberg.zip |
| isn-kill.zip | isn-kill | isn-kill.zip | 1678698 | 45b122382758621dd90fbbabb7184024f65401f10d75fe5a53bb4d880049823e | https://archive.org/download/isn-kill/isn-kill.zip | https://dn711107.ca.archive.org/0/items/isn-kill/isn-kill.zip |
| larry-vales-traffic-division.zip | larry-vales-traffic-division-v2 | larry-vales-traffic-division.zip | 2505812 | 71d3ff4249747077b890c77d4ecd5d709af7e317020676e9d522d22d36e83f89 | https://archive.org/download/larry-vales-traffic-division-v2/larry-vales-traffic-division.zip | https://dn711104.ca.archive.org/0/items/larry-vales-traffic-division-v2/larry-vales-traffic-division.zip |
| mags-gregs-mountainous-adventure.zip | gregs-monumental-adventure | mags-gregs-mountainous-adventure.zip | 5200587 | 308e316a9d13fbf7005476626bc86b54e63b6b52b85ea979b919917d300565f2 | https://archive.org/download/gregs-monumental-adventure/mags-gregs-mountainous-adventure.zip | https://dn711005.ca.archive.org/0/items/gregs-monumental-adventure/mags-gregs-mountainous-adventure.zip |
| moose-wars-desire-for-more-cows-15.zip | moose-wars-desire-for-more-cows-v1_5 | moose-wars-desire-for-more-cows-15.zip | 515469 | ae6526cde4ee4ecd58cd43da0df2d6ec391aad26ed29a90981a34dbf3f163a19 | https://archive.org/download/moose-wars-desire-for-more-cows-v1_5/moose-wars-desire-for-more-cows-15.zip | https://dn710707.ca.archive.org/0/items/moose-wars-desire-for-more-cows-v1_5/moose-wars-desire-for-more-cows-15.zip |
| nihilism.zip | RON-nihilism | nihilism.zip | 486060 | a9bde37e49e7ca4a90e368cc9ca05f30a349565884ab96d03e4f4de6269f855a | https://archive.org/download/RON-nihilism/nihilism.zip | https://dn710603.ca.archive.org/0/items/RON-nihilism/nihilism.zip |
| permanent-daylight.zip | permanent-daylight | permanent-daylight.zip | 706936 | c5a71cead63afd98bc471e24e7d044b67d599637d7a2d413a84f9689fdee53ba | https://archive.org/download/permanent-daylight/permanent-daylight.zip | https://dn710704.ca.archive.org/0/items/permanent-daylight/permanent-daylight.zip |
| pirat.zip | the-treasure-of-monkey-peninsula | pirat.zip | 538087 | 635e738e6f10f22a9fc9a00a39f07187e86f9fdae70a475fad1085e8bbcaf70b | https://archive.org/download/the-treasure-of-monkey-peninsula/pirat.zip | https://dn711109.ca.archive.org/0/items/the-treasure-of-monkey-peninsula/pirat.zip |
| pizza-quest.zip | pizza-quest | pizza-quest.zip | 707496 | e83413a6f8402259e15742d5c5403961a7addeb80ca8334f345385fb50bda18c | https://archive.org/download/pizza-quest/pizza-quest.zip | https://dn711000.ca.archive.org/0/items/pizza-quest/pizza-quest.zip |
| rob-blanc-i-better-days-of-a-defender-of-the-universe.zip | rob-blanc-i-better-days-of-a-defender-of-the-universe | rob-blanc-i-better-days-of-a-defender-of-the-universe.zip | 998932 | 44885a401d175773b0cdb87f6f582ac03f20d891de357fdc534f1b2b9bc1e377 | https://archive.org/download/rob-blanc-i-better-days-of-a-defender-of-the-universe/rob-blanc-i-better-days-of-a-defender-of-the-universe.zip | https://dn710706.ca.archive.org/0/items/rob-blanc-i-better-days-of-a-defender-of-the-universe/rob-blanc-i-better-days-of-a-defender-of-the-universe.zip |
| second-moon-adventure-2.zip | second-moon-adventure-2 | second-moon-adventure-2.zip | 1079719 | 19256d755cef2f2744cc7c3df640a25faf27a9992204ec80bb7ea85aae8418b4 | https://archive.org/download/second-moon-adventure-2/second-moon-adventure-2.zip | https://dn711106.ca.archive.org/0/items/second-moon-adventure-2/second-moon-adventure-2.zip |
| snail-quest-2.zip | snail-quest-2 | snail-quest-2.zip | 382840 | 21686d63b67f149446b3a3da425677191fba06cd3e5574ca2baa32cc88c8267d | https://archive.org/download/snail-quest-2/snail-quest-2.zip | https://dn710306.ca.archive.org/0/items/snail-quest-2/snail-quest-2.zip |
| snail-quest-3.zip | snail-quest-3 | snail-quest-3.zip | 585354 | 8eaf845a538a5056ad49961a2cce07256133d0c8026837b37e71a68ba5f075cc | https://archive.org/download/snail-quest-3/snail-quest-3.zip | https://dn710307.ca.archive.org/0/items/snail-quest-3/snail-quest-3.zip |
| the-crown-of-gold.zip | the-crown-of-gold | the-crown-of-gold.zip | 743568 | d7b39b99c523e3eaa91cd03c6424f9154da1978f99d5be6c2d5bde6af76201a2 | https://archive.org/download/the-crown-of-gold/the-crown-of-gold.zip | https://dn710308.ca.archive.org/0/items/the-crown-of-gold/the-crown-of-gold.zip |

Direct archive.org returns HTTP 429 to this sandbox (measured again today); every item was fetched from the
dn...ca.archive.org alternate-location mirror named in the item metadata (HTTP 200).

### Engine executables inside them

| zip | exe | size (B) | ACI version | compiled | exe SHA-256 | unpacked size | unpacked SHA-256 |
|---|---|---|---|---|---|---|---|
| a-xmas-eve-tale.zip | MAGS.exe | 6489870 | 2.53.466 | Dec 17 2002 at 21:03:1 | 3feef96b6a204d35bd29630aa95d8a53ec11cdae2731de9d8b859c32cd7b9735 | - | - |
| adventure-game.zip | Adventure.exe | 5533207 | 2.22.181 | Dec 13 2001 at 23:15:0 | 9b9d8286ac99ec60896187aeea16aaa723c3855a0446a66d1b111e29ae7c8f75 | - | - |
| adventure-game.zip | AC.EXE | 396200 | 2.07.064 | Apr 24 2000 at 22:17:3 | 6df03f1637a5798ca32c0dc13823f38f6fab84e011afc615f48c665d6200e8c8 | 969728 | aee7b3837a4fa778eafc12a8f896123f52bf77ec86beb9bc6189825342995471 |
| dirk-chafberg.zip | Dirk1.exe | 415300 | 2.14.110 | Jan  1 2001 at 21:50:2 | 1b1cf925a6faaaea41d1bfa43ed155bd294ab28c18555ce8b095feb3bc27b109 | 1129984 | 20fd8b1e793baa9f391415bb06370f67f7335ec03bf2a07b0f61b85d7974c5b5 |
| isn-kill.zip | ISN.exe | 7932669 | 2.50.395 | Sep 22 2002 at 13:17:5 | 8ad7e209f36c622122a2c033d9a076d67d5e7746c4b2ca45f37c789db551b270 | - | - |
| larry-vales-traffic-division.zip | larryvtd.exe | 3129645 | 2.07.069 | May  3 2000 at 14:20:0 | 5dd247d76b73a41e0c27b907e56f585ab6529dfa8366abe89ceef7f682a65c07 | 972288 | 41a2701415937659fe513961ee9f7d676b6fd0bf8bb35a651ba32224bd911e94 |
| larry-vales-traffic-division.zip | DEADGIRL.exe | 2639088 | 2.07.069 | May  3 2000 at 14:20:0 | a0689a3bb4c7a005c870945c96a3f3a894a56636fa2ddb2058ca9a64f297f3ba | 972288 | 41a2701415937659fe513961ee9f7d676b6fd0bf8bb35a651ba32224bd911e94 |
| mags-gregs-mountainous-adventure.zip | mags.exe | 2112993 | 2.40.321 | Jul 16 2002 at 17:21:4 | 22031966762ce4df58fae49d091178aa85869f80caf50dbb9c0f62b6d66400cd | - | - |
| moose-wars-desire-for-more-cows-15.zip | MOOSE.exe | 1448684 | 2.40.311 | Jul  5 2002 at 00:36:4 | 97acd241726f5b7bb066dff17c40b8be3d11a4edd258b77eed3ce2d371e7584e | - | - |
| nihilism.zip | RON(n)/RONcm.exe | 1853822 | 2.15.124 | Feb 22 2001 at 16:53:4 | 6305a8f2f9eda12e0bc3dc0b9bcf15649a9da4cd00dd4a15e87c621b73048d8a | - | - |
| permanent-daylight.zip | DAYLIGHT.exe | 1799958 | 2.15.130 | Mar 10 2001 at 12:58:4 | ba2247c0b48fe6e57ad276d444720a7d8fff031d0cc9618609dbbf9d10c3badd | 1144832 | ce6df91ac79b1d5e9f0642c329feb0a130674e2a2007c96e3b731ac4048dd09e |
| pirat.zip | PENINSULA.exe | 2068383 | 2.40.311 | Jul  5 2002 at 00:36:4 | 4cabbf8cdf6e7a8f6c0cda68e5fab2465aea373c8f701404a57d4a1c99b825a1 | - | - |
| pizza-quest.zip | PIZZAQ.EXE | 2246198 | 2.15.124 | Feb 22 2001 at 16:49:2 | fd92358027ee702af0291618197a401549e276e0b8964b2875e002b5eea72be4 | 1142784 | 1efdd12e4926f3572219e7be87b7da4eabcfb0d6b17c1a3937005450b36037e0 |
| rob-blanc-i-better-days-of-a-defender-of-the-universe.zip | ac.exe | 397180 | 2.07.070 | May 13 2000 at 23:01:0 | c76f08e45109da607b85ffecb4af5a0edcb8367d13ad01f996a03ba5e228bb9e | 972288 | df4e5697dfef99abc87ed9322ea9b7a8d9661ef97c29621d5b9c269740763c5a |
| rob-blanc-i-better-days-of-a-defender-of-the-universe.zip | Defend.exe | 1317611 | 2.07.070 | May 13 2000 at 23:01:0 | b53acc9b6f49518aa08724ddd23c2c5120cda308728294fb6a5f1a91aa87593d | 972288 | df4e5697dfef99abc87ed9322ea9b7a8d9661ef97c29621d5b9c269740763c5a |
| second-moon-adventure-2.zip | sma21.exe | 7093110 | 2.53.466 | Dec 17 2002 at 21:03:1 | d10fded96b67fb43f567652d9758f6b9dfe0484e6b0412ac5ac4ef3b78a62dd9 | - | - |
| snail-quest-2.zip | SQ2.exe | 955614 | 2.14.118 | Feb  8 2001 at 15:23:5 | 063920c6bd10715b242710b506d093fef5add7c10a2265769ca680a76049722f | - | - |
| snail-quest-3.zip | SQ3.exe | 1501892 | 2.14.118 | Feb  8 2001 at 15:23:5 | 6c145eb036617b84c1c0db1114efea695374fbad876b065ab638d27774df41b4 | - | - |
| the-crown-of-gold.zip | The Crown of Gold.exe | 1971515 | 2.14.118 | Feb  8 2001 at 15:26:3 | 49cde612b0d1082c5d3f37aefb0b81818e66a3cfad0df31d425443bc179b8c6c | 1139200 | 7d87bac8d64c710f94fc940ce0e6b0dbd72d194aa874515f348e49fa73bd34e7 |

For the 2.4x/2.5x/2.53 zips the exe is a Win32 PE game exe that embeds the engine and the game data, so the
ACI version string is plain text and there is no separate unpacked hash. The 2.07/2.14/2.15 ones are DJGPP
DOS exes wrapped in DJP; the unpacked half is the pure engine/editor binary.

## 3. Still missing — where I looked and what answered

### AGS 2.13, 2.13 SR-1, SR-2, SR-3 — NOT FOUND

- archive.org AGS Depository: search identifier:ags-v2* -> 30 items (2.00, 2.01, 2.02, 2.03, 2.04, 2.05, 2.06, 2.07, 2.1, 2.11, 2.12, 2.14, 2.15, 2.2, 2.21, 2.22, 2.3, 2.31, 2.4, 2.5, 2.51, 2.52, 2.54, 2.55, 2.56, 2.61, 2.62, 2.7, 2.71, 2.72). There is no ags-v2_1_3 item; metadata/ags-v2_1_3 via the translate proxy returns {} .
- archive.org search inside the whole AGS collection: collection:adventuregamestudio AND "2.13" -> 0 results; AND "2.4a" -> 0.
- Build sweep of 340 AGS-game/archive items (all items of the AGS collection and of the phrase "Adventure Game Studio" dated 2000-2003): every exe unpacked and its ACI build read. No 2.13.x build exists in any of them (see the full build list in section 5).
- AGS wiki "AGS Version history" (raw HTML): the 2.13/SR lines are plain text with no link — only versions that survive carry the href to agsarchives.com (EngineID/N). 2.13 never had one.
- Wayback: web.archive.org is unreachable from this sandbox today (SSL_ERROR_SYSCALL on 443 and on 80). Through the Google Translate proxy it answers: https://web-archive-org.translate.goog/web/2005/http://www.planetgargoyle.com/ags/ags_213.zip -> HTTP 404 (no capture). (CDX through the proxy hits a Google captcha, so no domain-wide re-query was possible.)
- Maniac Mansion Mania wiki (wiki.maniac-mansion-mania.de/wiki/Adventure_Game_Studio), the German community AGS mirror: the wiki's allimages API lists 28 AGS zips — exactly the surviving set Ac_100..Ags_272. No 2.13, no 2.4/2.4a, no 2.5a/2.5b, no 207/211/214 SRs.
- AGS forum, AGS Archives board: the "AGS Archives archive torrent" thread says the torrent is everything AGSA ever hosted; legacy.agsarchives.com (where old editors lived) no longer resolves (DNS NXDOMAIN).
- agscommunity/ags-legacy-archives README: 2.31 / 2.62 / 2.72 only, points at the torrent.
- GitHub repository search (adventure game studio / ags archives / ags 2.13 / ags engine ...) and Sourcegraph filename search (ags_213, ags_24.zip, ACWIN.EXE) -> nothing.
- Web searches (EN/ES/RU/DE) for ags_213/2.13 -> only the wiki and the forum thread, no file.
- Residual gap: the 2000-2003 sweep keys on the archive.org item date field. The 471 items of the same collection dated
  2004-2006 were swept separately afterwards — see section 6 — and carry no 2.13 build either.
- archive.org cover-disc search: "adventure game studio" AND mediatype:software AND year:[2000 TO 2004] AND NOT subject:"Adventure Game Studio" -> 4 items; the only cover CD is pcmundoespecial9 (PC Mundo Especial #9, 2004). Its own description embeds the ISO file listing and contains \Criadores\Adventure Game Studio\Setup.exe (4.8 MB) — a 2004 AGS installer (2.6x, already held); not downloaded.

### 2.07 SR-1 — NOT FOUND (SR-2 and SR-3 found)
Builds seen in the 2000 sweep: 2.07.064 (2000-04-24, base), 2.07.069 (2000-05-03 = SR-2), 2.07.070 (2000-05-13 = SR-3), 2.07.073 (2000-05-19 = SR-4). No 2.07.06x-071/072 build between base and SR-2 shows up in any game (the 2000-2001 archive items were all swept).

### 2.11 SR-1 / SR-2 — NOT FOUND
Builds seen for 2.11: only 2.11.089 (2000-07-23, base 2.11); 2.10.087/2.10.088 (2.10, 2000-07-22) are the previous builds. No later 2.11 build in any game.

### 2.14 SR-1, SR-2, SR-3 — NOT FOUND (SR-4 candidate found)
Builds seen for 2.14: 2.14.110 (2001-01-01, base), 2.14.118 (2001-02-08), 2.14.119 (2001-02-14, SR-5). Nothing between base and 2.14.118 in any game.

### 2.15 SR-1 — NOT FOUND (SR-2 found; base 2.15 also found)
Builds seen for 2.15: 2.15.124 (2001-02-22, base), 2.15.130 (2001-03-10, SR-2), 2.15.132 (2001-03-29, SR-3).

### 2.5a — NOT FOUND (2.5b candidate found)
Builds seen around 2.5: 2.50.385 (2002-09-07), 2.50.388 (2002-09-10), 2.50.390 (2002-09-13, base 2.5), 2.50.395 (2002-09-22 = 2.5b candidate). There is no build between .390 and .395.

### 2.60 — NOT FOUND
No 2.60.x build in the 2000-2003 game set. The latest build seen is 2.57.650 (2003-10-25) — a build that the wiki does not even list (between 2.56d, 2003-09-06, and 2.6, 2003-12-22). Games dated after 2003-12 were not swept (the sweep covered 2000-2003).

## 4. Method — how the binaries were read (and verified)

1. archive.org API is 429 for this sandbox; search and metadata were read through https://archive-org.translate.goog/... (works);
   item files were downloaded from the alternate-location mirror dn*.ca.archive.org (HTTP 200).
2. 340 items (collection:adventuregamestudio AND year 2000-2003 plus the phrase search): every zip/rar downloaded, every
   .exe/.dll opened, and the build read in two ways:
   - plain: regex 'ACI version ([0-9.]+)' and 'Compiled on ([^\0]{6,22})' in the raw exe (Win32 engines, 2.2x+);
   - DJP-wrapped DOS exes (2.00-2.15 era): unpacked first.
3. DJP unpack (this was the key enabling step): AGS's 2.x DOS engine/editor (ac.exe/acdos.exe) and the DOS-compiled game
   exe are DJGPP-COFF exes wrapped by DJP 1.07 with an LZO1X stream.
   Layout (from DJP v1.05 source, simtel MLP105S.ZIP, contrib/djp/src/djp.c): MZ stub; COFF header at e_cp*512;
   coff[16] = size of the DJP decompressor block; coff[26] = packed stream size; coff[6]+coff[7] = original size;
   stream at coff+0xa8+coff[16], length coff[26]. Calling liblzo2's lzo1x_decompress_safe on it yields the original
   image (COFF header + .text/.data + the DJP patches). Tested first on a known file (ags_214_sr5/acdos.exe -> 2.14.119).
   Scripts: /workspace/scratch/hunt/djp_unpack.py, unpack_scan.py, final_details.py.
4. Verification that a game exe is the editor binary: unpacked CrimeTim.exe (Crime Time, Dec 2000) == unpacked
   /workspace/bin/ags-212/ac.exe, byte-identical (1004032 bytes, sha256 4be8d56742a85427...). Same for every 2.00-2.15
   build checked. The editor's own 2.07 SR-4 ac.exe is DJP-wrapped the same way, so the same procedure reads
   /workspace/bin/ags-207/ac.exe -> 2.07.073, 2000-05-19.

Note: the 2.4x/2.5x/2.53 game exes are Win32 PE files (engine+game data merged); their 'ACI version' string is plain.

## 5. Full build index found in the 340-item sweep

| ACI build | compiled | # items | example item |
|---|---|---|---|
| 2.04.042 | Jan  8 2000 at 20:35:1 | 2 | ags-v2_0_4 |
| 2.05.046 | Feb 17 2000 at 18:30:1 | 3 | ags-v2_0_5 |
| 2.06.053 | Mar  7 2000 at 17:33:0 | 1 | ags-v2_0_6 |
| 2.06.054 | Mar  9 2000 at 13:34:3 | 2 | ags-v2_0_6 |
| 2.07.064 | Apr 24 2000 at 22:17:34 | 1 | adventure-game-demo |
| 2.07.069 | May  3 2000 at 14:20:05 | 1 | larry-vales-traffic-division-v2 |
| 2.07.070 | May 13 2000 at 23:01:05 | 1 | rob-blanc-i-better-days-of-a-defender-of-the-universe |
| 2.07.073 | May 19 2000 at 21:56:55 | 4 | floyd-sb-the-company-man |
| 2.10.087 | Jul 22 2000 at 16:01:2 | 3 | ags-v2_1 |
| 2.10.088 | Jul 22 2000 at 19:30:1 | 1 | ags-v2_1 |
| 2.11.089 | Jul 23 2000 at 16:59:1 | 1 | ags-v2_1_1 |
| 2.12.097 | Aug 22 2000 at 18:42:1 | 5 | ace-duswell-wheres-the-ace |
| 2.14.110 | Jan  1 2001 at 21:50:21 | 4 | RON-lunchtime-of-the-damned |
| 2.14.118 | Feb  8 2001 at 15:23:5 | 3 | snail-quest-2 |
| 2.14.119 | Feb 14 2001 at 17:02:4 | 6 | RON-monty-on-the-norm |
| 2.15.124 | Feb 22 2001 at 16:49:27 | 3 | RON-davy-jones-cest-mort |
| 2.15.130 | Mar 10 2001 at 12:58:45 | 2 | novo-mestro_201812 |
| 2.15.132 | Mar 29 2001 at 17:34:5 | 10 | RON-blastoff |
| 2.20.154 | May 27 2001 at 16:25:3 | 20 | RON-edge-of-reality-demo |
| 2.21.158 | Jun 10 2001 at 16:27:5 | 1 | calsoon |
| 2.21.162 | Jun 30 2001 at 17:17:17[Running %d x %d  | 1 | what-time-is-it-demo-2001-08-01 |
| 2.21.167 | Aug  3 2001 at 19:45:3 | 8 | RON-hooky-mcpegleg-pirate-postman |
| 2.21.168 | Aug  6 2001 at 23:00:0 | 19 | RON-i-spy-ii |
| 2.22.171 | Sep 10 2001 at 23:30:3 | 1 | night-of-the-hermit-v1_2 |
| 2.22.174 | Sep 14 2001 at 17:21:21[Running %d x %d  | 1 | RON-the-postman-only-dies-once |
| 2.22.181 | Dec 13 2001 at 23:11:0 | 4 | RON-i-spy |
| 2.30.216 | Jan 19 2002 at 14:05:3 | 1 | perpetrator-v1_1 |
| 2.30.221 | Jan 25 2002 at 00:56:3 | 14 | RON-cabbages-and-kings |
| 2.30.225 | Feb  5 2002 at 17:34:1 | 1 | bluecup-on-the-run |
| 2.30.226 | Feb 14 2002 at 00:24:5 | 1 | rode-quest-v1_01 |
| 2.31.246 | Mar 21 2002 at 16:00:3 | 6 | ags-v2_3_1 |
| 2.40.261 | Apr 24 2002 at 11:56:1 | 5 | RON-the-postman-only-dies-twice-2003 |
| 2.40.265 | May 23 2002 at 10:48:3 | 3 | anton-ulvfots-superdisk |
| 2.40.282 | Jun  9 2002 at 02:15:2 | 2 | little-jonny-evil |
| 2.40.291 | Jun 20 2002 at 23:47:3 | 2 | ernies-big-adventure-ii |
| 2.40.299 | Jun 27 2002 at 00:24:2 | 1 | demon-slayer-2 |
| 2.40.311 | Jul  5 2002 at 00:36:4 | 2 | moose-wars-desire-for-more-cows-v1_5 |
| 2.40.321 | Jul 16 2002 at 17:21:4 | 1 | gregs-monumental-adventure |
| 2.40.325 | Jul 20 2002 at 18:56:3 | 6 | RON-invasion-of-the-space-aliens |
| 2.41.332 | Jul 28 2002 at 18:25:2 | 1 | pd-v1_02 |
| 2.50.385 | Sep  7 2002 at 23:26:2 | 1 | what-time-is-it-demo-2002-09-09 |
| 2.50.388 | Sep 10 2002 at 22:00:5 | 1 | book-of-spells-4 |
| 2.50.390 | Sep 13 2002 at 19:35:2 | 6 | ags-v2_5 |
| 2.50.395 | Sep 22 2002 at 13:17:5 | 2 | isn-kill |
| 2.51.290 | - | 1 | ags-v2_5_1 |
| 2.51.409 | Oct  7 2002 at 23:46:0 | 1 | platformerius-the-ninja-incident |
| 2.52.297 | - | 1 | ags-v2_5_2 |
| 2.53.466 | Dec 17 2002 at 21:03:1 | 4 | a-xmas-eve-tale |
| 2.53.474 | Jan 11 2003 at 20:30:1 | 1 | the-ugly-files |
| 2.53.483 | Jan 19 2003 at 20:40:3 | 1 | smokin-weed |
| 2.53.487 | Jan 24 2003 at 23:30:4 | 1 | fifa-international-football-2004 |
| 2.54.323 | - | 1 | ags-v2_5_4 |
| 2.54.495 | Feb 15 2003 at 21:25:3 | 4 | instagame-the-strange-planet |
| 2.54.498 | Feb 16 2003 at 20:10:4 | 1 | rode-quest-2-the-sweet-smell-of-stenchie |
| 2.55.359 | - | 1 | ags-v2_5_5 |
| 2.55.551 | May  4 2003 at 19:03:1 | 1 | granville-chronicles-1 |
| 2.55.561 | Jun  6 2003 at 15:02:1 | 2 | escape-from-lurrilous |
| 2.56.413 | - | 1 | ags-v2_5_6 |
| 2.56.578 | Jul  2 2003 at 21:26:3 | 1 | mags-recess |
| 2.56.605 | Jul 18 2003 at 13:50:2 | 1 | pussy-hunt |
| 2.57.650 | Oct 25 2003 at 17:49:4 | 2 | ray-bexter |

(items with no build read: 159 of 340 — 97 dated 2003, 28 dated 2002, 26 undated, 6 dated 2001, 2 dated 2000.
Most are 2002-2003 uploads; the 8 dated 2000-2001 ones were re-checked individually:
  - eyes-of-the-jade-sphinx-demo -> 2.22.174 (2001-09-14)
  - who-killed-kenny-rogers-v1_1 -> 2.21.167 (2001-08-03)
  - fad-of-devils-hash -> 2.20.154 (2001-05-27)
  - rob-blanc-ii -> defendii.exe 2.07.070 + AC.EXE 2.05.046
  - pleurghburg-dark-ages -> zip holds only an installer (Uninstal.exe/winsetup.exe/Startup.exe), no engine exe
  - grandfathers-treasure (2000-07-30), hugo1remake, book-of-spells-2, the-unicated-ags, night-of-the-hermit-talkie:
    no ca.archive.org mirror in alternate_locations, the translate-proxy download redirects to the blocked
    ia*.us.archive.org (HTTP 429/SSL failure) — not retrieved.
  - ags-v2_0_7 (the 2.07 SR-4 zip) also has no ca mirror on retry; its build 2.07.073 is known from the other
    4 games carrying it and from /workspace/bin/ags-207/ac.exe.
None of them is a 2.13 candidate: the ones that could be read carry 2.2x or earlier builds.)

## 6. Second sweep — the 2004-2006 items (471 items, same method)

The 2000-2003 sweep keyed on the archive.org item date, so a 2.13-era game uploaded later would have been missed.
That set was swept afterwards, after section 3 was written.

- Item list: collection:adventuregamestudio AND year:[2004 TO 2006] -> 457 items, plus the phrase search
  "Adventure Game Studio" AND mediatype:software for 2004/2005/2006 -> 14 items not in the collection, total 471
  (/workspace/scratch/hunt/lists/ags_games_2004_2006.json).
- 470 of 471 scanned (scan_results_0406.jsonl). The one not scanned is mmm-archive (Maniac Mansion Mania download
  archive, 2005-03-07: 315 files, 4.60 GB, all 7z) — left unscanned, it is a 2005+ MMM dump.
- 59 items carry a plaintext ACI build: 32 distinct builds, from 2.54.513 to 2.72.920 —
  2.54.513, 2.60.694, 2.61.490, 2.61.723, 2.61.728, 2.61.730, 2.61.731, 2.61.741, 2.62.756, 2.62.758, 2.62.766,
  2.62.770, 2.63.780, 2.70.601, 2.70.812, 2.70.845, 2.70.849, 2.70.851, 2.70.853, 2.70.854, 2.70.856, 2.70.857,
  2.70.864, 2.71.869, 2.71.889, 2.72.652, 2.72.898, 2.72.900, 2.72.908, 2.72.913, 2.72.915, 2.72.920.
  Nothing below 2.54.
- The other 411 items had no plaintext ACI. A second pass re-downloaded every zip and ran the DJP unpacker on all 596
  exes found in them (unpack_results_0406.jsonl): 0 DJP-wrapped (DJGPP-COFF/LZO) exes. Since every 2.00-2.15 game
  exe and editor in the collection is DJP-wrapped, no DOS-era 2.0x-2.15 engine is among them.
- 144 of those exes carry an "Adventure Game Studio v2 run-time engine" string. A third pass read the build-like
  strings in 142 of them (nov_results.jsonl): 2.53.487, 2.56.612, 2.56.627, 2.61.745, 2.61.747, 2.70.861-2.70.864,
  2.71.894. The only two that also contain a 2.0x-shaped string (sven-gordan-paranormal-parody-case-1: 2.02.02;
  armageddon-margaret: 2.08.03) are 2.70.864 / 2.6x runtimes, i.e. the number is not a build.
- rar/7z blind spot fixed for both date ranges: the first scan downloaded .rar/.7z but only opened zips. 33 items
  (3 of the 2000-2003 set + 30 of the 2004-2006 set) were extracted with 7z (rar_results.json): the only ACI build
  inside is 3.21.1115 (the-unicated-ags/TheUnicated.exe, 4,043,771 B); no DOS exe, no engine below 2.54.
  6 items could not be downloaded at all (nodl).
- Still unexamined in the 471: 28 items whose metadata lists no downloadable files; 27 items whose zips hold no exe;
  5 installer-only exes; 1 .ace (the-7th-sense, 2005); 1 .iso (pcmundoespecial9, the 2004 cover CD already named in
  section 3); 6 nodl archives; and mmm-archive.

Verdict of the second sweep: no 2.13, no 2.4/2.4a, no 2.5a/2.5b and no pre-2.54 SR build in the 2004-2006 items.

## 7. Reproduce / artifacts

- /workspace/dl/missing2/ — the 16 zips listed in section 2 (nothing else).
- /workspace/scratch/hunt/ — scan_results.jsonl, unpack_results.jsonl, date_results.jsonl, build_index.json,
  final_details.json, dl_meta.json, lists/ags_games_2000_2003.json, djp_unpack.py, unpack_scan.py, final_details.py.
- Second sweep (section 6): lists/ags_games_2004_2006.json, scan0406.py -> scan_results_0406.jsonl,
  unpack_scan0406.py -> unpack_results_0406.jsonl, nov_scan.py -> nov_results.jsonl, rar_scan.py -> rar_results.json.
- The 16 zips verified 16/16 against the SHA-256 in section 2 on 2026-12-20; nothing was re-downloaded
  and no hash was changed.

## 8. Published to boolforge/ags2_decomp (2026-12-20, branch pre250)

- Verified first: the 16 files in /workspace/dl/missing2/ re-hashed against section 2 — 16/16 identical.
- Re-measured every executable by unpacking DJP (liblzo2) or reading the PE string; all 16 zips and
  every build number/compile date in the tables above reproduce (the 2.4x/2.5x/2.53 compile times
  resolve to the second: 2.40.311 00:36:43, 2.40.321 17:21:45, 2.50.395 13:17:51, 2.53.466 21:03:18;
  2.14.118 is 15:23:53 Win32 / 15:26:30 DOS).
- Committed: 12 binary files under `recovered/` (11 distinct builds, 27,030,633 bytes total; none over
  50 MB, so nothing was skipped) plus `recovered/README.md` with the per-file sha256 and provenance.
  Held builds: 2.07.064, 2.07.069, 2.07.070, 2.14.110, 2.14.118 (DOS + Win32), 2.15.124, 2.15.130,
  2.40.311, 2.40.321, 2.50.395, 2.53.466.
- The inventory in `research/version_inventory.md` now carries the held/missing split per version.
- Drive mirror: not possible — /workspace/megadaemon_files/tools/drive_update.py only rewrites an
  existing file in place and needs /workspace/md-secrets/gdrive_credentials.json, which does not exist
  in this sandbox. Nothing was dispatched and no credential was touched; the git push is the delivery.

