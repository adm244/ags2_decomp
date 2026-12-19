# Hidden bodies: uncovered callee bodies of anchored wrapper symbols (2.20, 2.50)

**The real 2.20 DisplaySpeech body is at 73164 (0x11dcc), range 73164-76461, 942 instructions (941 excluding the single NOP), and it has NO entry of its own in ags220/orig/ac_symbols.txt** - the only entries at 77040-77096 cover the 21-instruction wrapper (DisplaySpeech + __sc_displayspeech).

The same gap also exists in 2.50: the real DisplaySpeech body is at 134668 (0x20e0c), range 134668-139844, 1489 instructions, and it is not covered by any entry in ags250/orig/ac_symbols.txt (only the 35-instruction wrapper at 140796-140905 is listed, under both names).

## Method (measured)

- Images: ags220/orig/ac.coff (2.20, MD5 2c98f7f8cb7458d654b0ffe6c504ad6f, .text 0x10f8-0xa6000) and ags250/orig/ac.coff (2.50, MD5 9b987994d150919990fe022f08ed6f65, .text 0x1120-0x13a200). All addresses are decimal VMAs unless prefixed 0x.
- Disassembly: GNU objdump 2.40 (objdump -d -M intel), re-run from each symbol/callee start with --start-address/--stop-address. A whole-file linear dump is NOT usable: embedded strings/data in .text desynchronise objdump and leave some instruction lines mnemonic-less.
- Anchored tables: ags220/orig/ac_symbols.txt = 660 entries (642 distinct ranges; 18 dual-name pairs), ags250/orig/ac_symbols.txt = 694 entries (675 distinct ranges; 19 dual-name pairs).
- Wrapper test: a table entry whose range is <= 40 linear instructions and whose last instruction is ret/retn or jmp (observed epilogues are add esp,N; leave; ret or leave; ret).
- Coverage test: the callee address is covered iff some table entry of the same version satisfies start <= callee <= end (containment, not just start equality). All direct in-image callees were checked; indirect calls and out-of-image targets are recorded as unresolved below.
- Callee body end: first ret that, after skipping alignment padding (90, 89 f6, 8d 76 00, ...), is NOT followed by a branch target of the same function (so early-return blocks are handled). A 1-instruction jmp thunk is followed to its target and the target body range/count is reported. Validation against all table symbols with byte size <= 600: 2.20 616/625 and 2.50 646/655 matched the table's own end address exactly; the 9 mismatches per version are special functions (exit, _exit, longjmp, setjmp, gppconio_init, __lseek, find_slash, msdos_toupper_fname, pop_dir, setup_screens, __djgpp_hw_exception, StrCaseComp). No hidden-callee end failed to resolve.
- Instruction count = number of objdump instruction lines from body start through the last instruction (the table end convention). norm also drops NOP padding (nop, mov esi,esi, mov edi,edi, lea esi,[esi+0], ...).

## 1. 2.20 DisplaySpeech body resolution

| item | value | evidence |
|---|---|---|
| anchored wrapper | DisplaySpeech / __sc_displayspeech, 77040-77096, 21 insns | ac_symbols.txt lines 106-107; ends add esp,0xc; leave; ret |
| wrapper call #1 | 64304 (0xfb30) at site 77069 | shared error helper (170 insns, 64304-64931), called by 40 wrappers; also uncovered |
| wrapper call #2 (real body) | **73164 (0x11dcc)** at site 77087 | push 0x1; push arg; call 0x11dcc; add esp,0xc - exact same shape as the 2.07 wrapper |
| body range | **73164-76461 (0x11dcc-0x12aad)** | starts push ebp; mov ebp,esp; sub esp,0x3c; ends pop ebx; pop esi; pop edi; leave; ret at 76461 |
| instruction count | **942** (941 after dropping 1 NOP) | objdump from 73164 through 76461 inclusive |
| string evidence | 0x11d36 (73014) = !DisplaySpeech: invalid character | pushed by the body error path at 73198 (2.07 has the same string at 0xee9f, immediately before its 61164 body) |
| covered by table? | **NO** | no entry has start <= 73164 <= end; gap between SetVoiceMode (72952-73013) and SetGlobalInt (76492-76558) |
| name it would need | **DisplaySpeech** | the 77040 entry should stay only as __sc_displayspeech (mirrors the 2.07 fix) |

2.07 cross-check: wrapper 63140-63196 (21 insns) calls 0xeeec = 61164, the real body 61164-62942 (498 linear insns in this measurement); 2.20 wrapper 77040-77096 (21 insns) calls 0x11dcc = 73164. In 2.50, wrapper 140796-140905 (35 insns) calls 0x20e0c = 134668, body 134668-139844 (1489 insns), likewise uncovered.

## 2. Audit summary

| version | table entries | wrapper ranges tested (<=40 insns, ends ret/jmp) | direct in-image callee checks | covered | **uncovered checks** | distinct wrapper-range to callee pairs | distinct uncovered callees | indirect/unresolved calls | wrappers ending in tail jmp | out-of-image targets |
|---|---|---|---|---|---|---|---|---|---|---|
| 2.20 | 660 | 390 | 445 | 294 | **151** | 141 | 64 | 17 | 0 | 0 |
| 2.50 | 694 | 402 | 488 | 275 | **213** | 201 | 80 | 14 | 0 | 0 |

(The uncovered-check count is per anchored symbol; when two names share one range, the pair is listed once in the tables below, hence 151->141 rows for 2.20 and 213->201 rows for 2.50.)

## 2.1 2.20 - hidden bodies

Total hidden pairs: 141; one-to-one hidden bodies (callee called by exactly one wrapper range): 42 rows, of which 23 have an unambiguous proposed name and 19 belong to wrappers with multiple unique uncovered callees; shared uncovered helpers (callee called by >1 wrapper range): 99 rows.

### 2.20 - one-to-one hidden bodies (callee used by exactly one wrapper range)

| wrapper name(s) and range | wrapper insns | callee address | callee body range | callee insns (norm) | covered by table? | name it would need |
|---|---|---|---|---|---|---|
| "vga256" 5576-5648 | 16 | 289468 / 0x46abc | 289468-290413 (0x46abc-0x46e6d) | 229 (224) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "vga256" 5576-5648 | 16 | 291668 / 0x47354 | 291668-292715 (0x47354-0x4776b) | 269 (266) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "set_game_speed" 28060-28130 | 25 | 326176 / 0x4fa20 | 326176-326386 (0x4fa20-0x4faf2) | 72 (72) | NO | "set_game_speed" (derived from wrapper) |
| "my_fade_out" 31460-31517 | 20 | 322132 / 0x4ea54 | 322132-322151 (0x4ea54-0x4ea67) | 6 (6) | NO | "my_fade_out" (derived from wrapper) |
| "new_room" 38940-38975 | 14 | 32356 / 0x7e64 | 32356-32860 (0x7e64-0x805c) | 135 (132) | NO | ambiguous - wrapper has 3 unique uncovered callees |
| "new_room" 38940-38975 | 14 | 33112 / 0x8158 | 33112-38893 (0x8158-0x97ed) | 1621 (1601) | NO | ambiguous - wrapper has 3 unique uncovered callees |
| "new_room" 38940-38975 | 14 | 38900 / 0x97f4 | 38900-38939 (0x97f4-0x981b) | 13 (13) | NO | ambiguous - wrapper has 3 unique uncovered callees |
| "processallevents" 41944-42047 | 34 | 40644 / 0x9ec4 | 40644-41943 (0x9ec4-0xa3d7) | 374 (370) | NO | "processallevents" (derived from wrapper) |
| "poll_mp3" 67092-67131 | 12 | 179176 / 0x2bbe8 | 179176-179924 (0x2bbe8-0x2bed4) | 174 (174) | NO | "poll_mp3" (derived from wrapper) |
| "DisplaySpeech" / "__sc_displayspeech" 77040-77096 | 21 | 73164 / 0x11dcc | 73164-76461 (0x11dcc-0x12aad) | 942 (941) | NO | "DisplaySpeech" (derived from wrapper) |
| "CaptureScreen" 78452-78541 | 32 | 30880 / 0x78a0 | 30880-31173 (0x78a0-0x79c5) | 81 (80) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "CaptureScreen" 78452-78541 | 32 | 295604 / 0x482b4 | 295604-295626 (0x482b4-0x482ca) | 6 (6) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "SaveScreenShot" 78956-79001 | 19 | 371928 / 0x5acd8 | 371928-372029 (0x5acd8-0x5ad3d) | 42 (41) | NO | "SaveScreenShot" (derived from wrapper) |
| "play_sound" 86444-86573 | 40 | 346144 / 0x54820 | 346144-346231 (0x54820-0x54877) | 33 (32) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "play_sound" 86444-86573 | 40 | 346524 / 0x5499c | 346524-346672 (0x5499c-0x54a30) | 54 (54) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "IsSoundPlaying" 86576-86625 | 20 | 347276 / 0x54c8c | 347276-347317 (0x54c8c-0x54cb5) | 14 (14) | NO | "IsSoundPlaying" (derived from wrapper) |
| "RunDialog" 87256-87337 | 27 | 113920 / 0x1bd00 | 113920-115588 (0x1bd00-0x1c384) | 515 (509) | NO | "RunDialog" (derived from wrapper) |
| "stopmusic" 95792-95969 | 39 | 385060 / 0x5e024 | 385060-385154 (0x5e024-0x5e082) | 34 (34) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "stopmusic" 95792-95969 | 39 | 385208 / 0x5e0b8 | 385208-385220 (0x5e0b8-0x5e0c4) | 5 (5) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "stopmusic" 95792-95969 | 39 | 559668 / 0x88a34 | 559668-560118 (0x88a34-0x88bf6) | 142 (141) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "stopmusic" 95792-95969 | 39 | 561220 / 0x89044 | 561220-561343 (0x89044-0x890bf) | 33 (33) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "SeekMODPattern" 96104-96140 | 14 | 561160 / 0x89008 | 561160-561219 (0x89008-0x89043) | 11 (11) | NO | "SeekMODPattern" (derived from wrapper) |
| "SetSoundVolume" 96620-96676 | 20 | 345960 / 0x54768 | 345960-346140 (0x54768-0x5481c) | 61 (61) | NO | "SetSoundVolume" (derived from wrapper) |
| "InputBox" 98144-98174 | 12 | 162008 / 0x278d8 | 162008-162291 (0x278d8-0x279f3) | 101 (101) | NO | "InputBox" (derived from wrapper) |
| "CallGlobalScript" 101996-102072 | 24 | 30212 / 0x7604 | 30212-30297 (0x7604-0x7659) | 35 (34) | NO | "CallGlobalScript" (derived from wrapper) |
| "FadeIn" 103176-103197 | 9 | 32068 / 0x7d44 | 32068-32125 (0x7d44-0x7d7d) | 21 (21) | NO | "FadeIn" (derived from wrapper) |
| "invscreen" 125504-125565 | 22 | 120668 / 0x1d75c | 120668-125501 (0x1d75c-0x1ea3d) | 981 (971) | NO | "invscreen" (derived from wrapper) |
| "do_main_cycle" 132224-132273 | 19 | 131856 / 0x20310 | 131856-132221 (0x20310-0x2047d) | 89 (88) | NO | "do_main_cycle" (derived from wrapper) |
| "__my_wbutt" 157536-157632 | 38 | 9420 / 0x24cc | 9420-9441 (0x24cc-0x24e1) | 9 (9) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "__my_wbutt" 157536-157632 | 38 | 323660 / 0x4f04c | 323660-323822 (0x4f04c-0x4f0ee) | 71 (71) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "GetLanguageString" 178668-178749 | 30 | 178240 / 0x2b840 | 178240-178472 (0x2b840-0x2b928) | 70 (69) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "GetLanguageString" 178668-178749 | 30 | 181632 / 0x2c580 | 181632-181636 (0x2c580-0x2c584) | 4 (4) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "GetLanguageString" 178668-178749 | 30 | 207432 / 0x32a48 | 207432-207713 (0x32a48-0x32b61) | 99 (98) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "GetLanguageString" 178668-178749 | 30 | 207716 / 0x32b64 | 207716-207740 (0x32b64-0x32b7c) | 10 (10) | NO | ambiguous - wrapper has 4 unique uncovered callees |
| "cd_sendrequest" 181892-182026 | 40 | 617752 / 0x96d18 (tail-jump thunk -> 0x9c2ec); via tail-jump thunk 0x96d18->0x9c2ec | 639724-639755 (0x9c2ec-0x9c30b) | 13 (13) | NO | "cd_sendrequest" (derived from wrapper) |
| "lzwexpand_to_mem" 231956-232025 | 23 | 231552 / 0x38880 | 231552-231954 (0x38880-0x38a12) | 131 (131) | NO | "lzwexpand_to_mem" (derived from wrapper) |
| "can_see_from" 260180-260273 | 28 | 316864 / 0x4d5c0 | 316864-317652 (0x4d5c0-0x4d8d4) | 279 (277) | NO | "can_see_from" (derived from wrapper) |
| "putw" 610012-610065 | 26 | 647440 / 0x9e110 | 647440-647566 (0x9e110-0x9e18e) | 55 (55) | NO | "putw" (derived from wrapper) |
| "getw" 610104-610164 | 28 | 619956 / 0x975b4 | 619956-620072 (0x975b4-0x97628) | 50 (50) | NO | "getw" (derived from wrapper) |
| "gppconio_init" 614932-615063 | 28 | 613864 / 0x95de8 | 613864-614051 (0x95de8-0x95ea3) | 65 (65) | NO | "gppconio_init" (derived from wrapper) |
| "_dos_setfileattr" 632824-632922 | 33 | 664492 / 0xa23ac | 664492-664506 (0xa23ac-0xa23ba) | 7 (7) | NO | "_dos_setfileattr" (derived from wrapper) |
| "_doscan" 648248-648276 | 10 | 648280 / 0x9e458 | 648280-649025 (0x9e458-0x9e741) | 257 (254) | NO | "_doscan" (derived from wrapper) |

### 2.20 - shared uncovered helpers (callee called by >1 wrapper range)

| wrapper name(s) and range | wrapper insns | callee address | callee body range | callee insns (norm) | covered by table? | name it would need |
|---|---|---|---|---|---|---|
| "wsetmode" 5652-5684 | 11 | 606424 / 0x940d8 | 606424-607353 (0x940d8-0x94479) | 442 (438) | NO | shared helper (called by 3 wrapper ranges) |
| "wgetmode" 5688-5733 | 13 | 606424 / 0x940d8 | 606424-607353 (0x940d8-0x94479) | 442 (438) | NO | shared helper (called by 3 wrapper ranges) |
| "wfreesprites" 7168-7265 | 31 | 295628 / 0x482cc | 295628-295796 (0x482cc-0x48374) | 66 (64) | NO | shared helper (called by 3 wrapper ranges) |
| "wputblock" 9160-9244 | 36 | 304160 / 0x4a420 | 304160-305277 (0x4a420-0x4a87d) | 329 (327) | NO | shared helper (called by 2 wrapper ranges) |
| "wcopyscreen" 10388-10476 | 36 | 304160 / 0x4a420 | 304160-305277 (0x4a420-0x4a87d) | 329 (327) | NO | shared helper (called by 2 wrapper ranges) |
| "fputstring" 12268-12343 | 29 | 609340 / 0x94c3c | 609340-609466 (0x94c3c-0x94cba) | 55 (55) | NO | shared helper (called by 3 wrapper ranges) |
| "fgetstring" 12344-12425 | 33 | 609876 / 0x94e54 | 609876-609992 (0x94e54-0x94ec8) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "freeall" 12760-12845 | 32 | 295628 / 0x482cc | 295628-295796 (0x482cc-0x48374) | 66 (64) | NO | shared helper (called by 3 wrapper ranges) |
| "INIreadchar" 24368-24397 | 13 | 609876 / 0x94e54 | 609876-609992 (0x94e54-0x94ec8) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "INIreadint" 25560-25645 | 34 | 610520 / 0x950d8 | 610520-610536 (0x950d8-0x950e8) | 8 (8) | NO | shared helper (called by 2 wrapper ranges) |
| "RestartGame" 27488-27594 | 35 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "RestartGame" 27488-27594 | 35 | 117600 / 0x1cb60 | 117600-120665 (0x1cb60-0x1d759) | 835 (832) | NO | shared helper (called by 4 wrapper ranges) |
| "UpdatePalette" / "setpal" 27596-27622 | 10 | 321920 / 0x4e980 | 321920-322101 (0x4e980-0x4ea35) | 58 (58) | NO | shared helper (called by 3 wrapper ranges) |
| "RestoreGameSlot" 28284-28327 | 16 | 117600 / 0x1cb60 | 117600-120665 (0x1cb60-0x1d759) | 835 (832) | NO | shared helper (called by 4 wrapper ranges) |
| "GetSaveSlotDescription" 28344-28401 | 23 | 117600 / 0x1cb60 | 117600-120665 (0x1cb60-0x1d759) | 835 (832) | NO | shared helper (called by 4 wrapper ranges) |
| "GetSaveSlotDescription" 28344-28401 | 23 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "RestoreGameDialog" / "restore_game_dialog" 28436-28554 | 36 | 117600 / 0x1cb60 | 117600-120665 (0x1cb60-0x1d759) | 835 (832) | NO | shared helper (called by 4 wrapper ranges) |
| "SetCursorMode" / "set_cursor_mode" 42612-42727 | 37 | 42084 / 0xa464 | 42084-42291 (0xa464-0xa533) | 57 (57) | NO | shared helper (called by 2 wrapper ranges) |
| "SetInvItemPic" 42780-42900 | 37 | 42084 / 0xa464 | 42084-42291 (0xa464-0xa533) | 57 (57) | NO | shared helper (called by 2 wrapper ranges) |
| "SetInvItemPic" 42780-42900 | 37 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "FileClose" 64932-64948 | 8 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "poll_mp3" 67092-67131 | 12 | 181492 / 0x2c4f4 | 181492-181629 (0x2c4f4-0x2c57d) | 30 (30) | NO | shared helper (called by 2 wrapper ranges) |
| "ensure_text_valid" 68960-69005 | 19 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "RemoveOverlay" 71216-71263 | 18 | 30760 / 0x7828 | 30760-30845 (0x7828-0x787d) | 30 (29) | NO | shared helper (called by 2 wrapper ranges) |
| "RemoveOverlay" 71216-71263 | 18 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "MoveOverlay" 71968-72095 | 38 | 30760 / 0x7828 | 30760-30845 (0x7828-0x787d) | 30 (29) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveOverlay" 71968-72095 | 38 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetVoiceMode" 72952-73013 | 21 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetGlobalInt" 76492-76558 | 21 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "GetGlobalInt" 76588-76657 | 23 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetScreenTransition" 76704-76746 | 15 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetSkipSpeech" 76800-76842 | 15 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "DisplaySpeech" / "__sc_displayspeech" 77040-77096 | 21 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "EndCapture" 78596-78632 | 12 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "ObjectOff" 82208-82287 | 27 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "ObjectOn" 82324-82403 | 27 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetObjectGraphic" 82448-82528 | 27 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "StringToInt" 85236-85261 | 12 | 610520 / 0x950d8 | 610520-610536 (0x950d8-0x950e8) | 8 (8) | NO | shared helper (called by 2 wrapper ranges) |
| "play_sound" 86444-86573 | 40 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "play_sound" 86444-86573 | 40 | 346444 / 0x5494c | 346444-346523 (0x5494c-0x5499b) | 31 (31) | NO | shared helper (called by 2 wrapper ranges) |
| "AddInventory" / "add_inventory" 86920-86986 | 21 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "RunDialog" 87256-87337 | 27 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "GetObjectX" 92392-92453 | 23 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "GetObjectY" 92492-92553 | 23 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "IsObjectAnimating" 92596-92665 | 25 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "RemoveWalkableArea" 95176-95240 | 20 | 32864 / 0x8060 | 32864-33045 (0x8060-0x8115) | 63 (63) | NO | shared helper (called by 2 wrapper ranges) |
| "RemoveWalkableArea" 95176-95240 | 20 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "RestoreWalkableArea" 95304-95368 | 20 | 32864 / 0x8060 | 32864-33045 (0x8060-0x8115) | 63 (63) | NO | shared helper (called by 2 wrapper ranges) |
| "RestoreWalkableArea" 95304-95368 | 20 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "DisableHotspot" 95412-95471 | 19 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "EnableHotspot" 95516-95575 | 19 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetWalkBehindBase" 95632-95703 | 22 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "FlipScreen" 95740-95788 | 17 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "stopmusic" 95792-95969 | 39 | 181492 / 0x2c4f4 | 181492-181629 (0x2c4f4-0x2c57d) | 30 (30) | NO | shared helper (called by 2 wrapper ranges) |
| "stopmusic" 95792-95969 | 39 | 346444 / 0x5494c | 346444-346523 (0x5494c-0x5499b) | 31 (31) | NO | shared helper (called by 2 wrapper ranges) |
| "stopmusic" 95792-95969 | 39 | 561344 / 0x890c0 | 561344-561349 (0x890c0-0x890c5) | 2 (2) | NO | shared helper (called by 2 wrapper ranges) |
| "SeekMODPattern" 96104-96140 | 14 | 561344 / 0x890c0 | 561344-561349 (0x890c0-0x890c5) | 2 (2) | NO | shared helper (called by 2 wrapper ranges) |
| "SetMusicVolume" 96400-96448 | 16 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetMusicVolume" 96400-96448 | 16 | 96144 / 0x17790 | 96144-96338 (0x17790-0x17852) | 60 (60) | NO | shared helper (called by 2 wrapper ranges) |
| "SetMusicMasterVolume" 96504-96564 | 21 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetMusicMasterVolume" 96504-96564 | 21 | 96144 / 0x17790 | 96144-96338 (0x17790-0x17852) | 60 (60) | NO | shared helper (called by 2 wrapper ranges) |
| "SetSoundVolume" 96620-96676 | 20 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "SetPlayerCharacter" 97580-97674 | 31 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "QuitGame" 98088-98142 | 18 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "FileRead" 98344-98432 | 32 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "FileWriteInt" 98436-98470 | 15 | 609340 / 0x94c3c | 609340-609466 (0x94c3c-0x94cba) | 55 (55) | NO | shared helper (called by 3 wrapper ranges) |
| "FileReadInt" 98516-98573 | 22 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "FileReadInt" 98516-98573 | 22 | 609876 / 0x94e54 | 609876-609992 (0x94e54-0x94ec8) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "FileReadRawChar" 98576-98601 | 12 | 609876 / 0x94e54 | 609876-609992 (0x94e54-0x94ec8) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "StopDialog" 102176-102209 | 10 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "CyclePalette" 103060-103112 | 20 | 321920 / 0x4e980 | 321920-322101 (0x4e980-0x4ea35) | 58 (58) | NO | shared helper (called by 3 wrapper ranges) |
| "SetPalRGB" 103116-103172 | 23 | 321920 / 0x4e980 | 321920-322101 (0x4e980-0x4ea35) | 58 (58) | NO | shared helper (called by 3 wrapper ranges) |
| "GetInvName" 104728-104813 | 29 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "GetInvName" 104728-104813 | 29 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "MoveCharacter" 104816-104844 | 14 | 93080 / 0x16b98 | 93080-93434 (0x16b98-0x16cfa) | 122 (122) | NO | shared helper (called by 3 wrapper ranges) |
| "MoveCharacterDirect" 104848-104876 | 14 | 93080 / 0x16b98 | 93080-93434 (0x16b98-0x16cfa) | 122 (122) | NO | shared helper (called by 3 wrapper ranges) |
| "MoveObject" 105216-105246 | 15 | 92748 / 0x16a4c | 92748-93009 (0x16a4c-0x16b51) | 86 (86) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveObjectDirect" 105248-105278 | 15 | 92748 / 0x16a4c | 92748-93009 (0x16a4c-0x16b51) | 86 (86) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveCharacterToObject" 107496-107600 | 39 | 93080 / 0x16b98 | 93080-93434 (0x16b98-0x16cfa) | 122 (122) | NO | shared helper (called by 3 wrapper ranges) |
| "GetLanguageString" 107992-108073 | 29 | 170008 / 0x29818 | 170008-170519 (0x29818-0x29a17) | 155 (151) | NO | shared helper (called by 2 wrapper ranges) |
| "GetLanguageString" 107992-108073 | 29 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "SetBackgroundFrame" 108260-108347 | 25 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "InterfaceElement" 151268-151360 | 23 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "quitdialog" 164840-164933 | 38 | 170008 / 0x29818 | 170008-170519 (0x29818-0x29a17) | 155 (151) | NO | shared helper (called by 2 wrapper ranges) |
| "quitdialog" 164840-164933 | 38 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "MyLabel" 165052-165147 | 37 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "PushButton" 165312-165415 | 39 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "additem" 167512-167622 | 39 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "additem" 167512-167622 | 39 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |
| "cd_getdriveletters" 181796-181889 | 28 | 617744 / 0x96d10 (tail-jump thunk -> 0x9c30c); via tail-jump thunk 0x96d10->0x9c30c | 639756-639787 (0x9c30c-0x9c32b) | 13 (13) | NO | shared helper (called by 2 wrapper ranges) |
| "cd_sendrequest" 181892-182026 | 40 | 617744 / 0x96d10 (tail-jump thunk -> 0x9c30c); via tail-jump thunk 0x96d10->0x9c30c | 639756-639787 (0x9c30c-0x9c32b) | 13 (13) | NO | shared helper (called by 2 wrapper ranges) |
| "myputc" 231440-231529 | 27 | 609340 / 0x94c3c | 609340-609466 (0x94c3c-0x94cba) | 55 (55) | NO | shared helper (called by 3 wrapper ranges) |
| "intr" 254944-255080 | 34 | 606424 / 0x940d8 | 606424-607353 (0x940d8-0x94479) | 442 (438) | NO | shared helper (called by 3 wrapper ranges) |
| "mfreemem" 256340-256429 | 28 | 295628 / 0x482cc | 295628-295796 (0x482cc-0x48374) | 66 (64) | NO | shared helper (called by 3 wrapper ranges) |
| "save_script_configuration" 265548-265565 | 7 | 64304 / 0xfb30 | 64304-64931 (0xfb30-0xfda3) | 170 (167) | NO | shared helper (called by 40 wrapper ranges) |
| "vsprintf" 609284-609338 | 20 | 641248 / 0x9c8e0 | 641248-641637 (0x9c8e0-0x9ca65) | 95 (94) | NO | shared helper (called by 3 wrapper ranges) |
| "sprintf" 610232-610285 | 19 | 641248 / 0x9c8e0 | 641248-641637 (0x9c8e0-0x9ca65) | 95 (94) | NO | shared helper (called by 3 wrapper ranges) |
| "printf" 610328-610367 | 14 | 641248 / 0x9c8e0 | 641248-641637 (0x9c8e0-0x9ca65) | 95 (94) | NO | shared helper (called by 3 wrapper ranges) |
| "tzdir" 666072-666202 | 36 | 610288 / 0x94ff0 | 610288-610324 (0x94ff0-0x95014) | 20 (20) | NO | shared helper (called by 9 wrapper ranges) |

### 2.20 - unresolved indirect calls inside wrapper candidates (17 cases)

| wrapper name(s) and range | call site | operand | resolution |
|---|---|---|---|
| "bmp_read_line" 151724-151762 | 151743 | esi | UNRESOLVED (indirect) |
| "bmp_write_line" 151764-151802 | 151783 | esi | UNRESOLVED (indirect) |
| "clear_to_color" 151804-151836 | 151824 | edi | UNRESOLVED (indirect) |
| "rectfill" 152196-152253 | 152241 | edx | UNRESOLVED (indirect) |
| "line" 152256-152313 | 152301 | edx | UNRESOLVED (indirect) |
| "hline" 152316-152370 | 152358 | edx | UNRESOLVED (indirect) |
| "putpixel" 152372-152423 | 152411 | edx | UNRESOLVED (indirect) |
| "getpixel" 152424-152475 | 152457 | ecx | UNRESOLVED (indirect) |
| "drawifneeded" 165416-165478 | 165466 | edi | UNRESOLVED (indirect) |
| "rectfill" 165632-165689 | 165677 | edx | UNRESOLVED (indirect) |
| "drawandmouse" 169712-169769 | 169747 | edi | UNRESOLVED (indirect) |
| "line" 169828-169885 | 169873 | edx | UNRESOLVED (indirect) |
| "getpixel" 264824-264875 | 264857 | ecx | UNRESOLVED (indirect) |
| "__main" 639656-639720 | 639707 | eax | UNRESOLVED (indirect) |
| "_close" 665176-665272 | 665209 | edx | UNRESOLVED (indirect) |
| "_fwalk" 665684-665747 | 665723 | edi | UNRESOLVED (indirect) |
| "__FSEXT_call_open_handlers" 673032-673095 | 673064 | eax | UNRESOLVED (indirect) |

## 2.2 2.50 - hidden bodies

Total hidden pairs: 201; one-to-one hidden bodies (callee called by exactly one wrapper range): 54 rows, of which 37 have an unambiguous proposed name and 17 belong to wrappers with multiple unique uncovered callees; shared uncovered helpers (callee called by >1 wrapper range): 147 rows.

### 2.50 - one-to-one hidden bodies (callee used by exactly one wrapper range)

| wrapper name(s) and range | wrapper insns | callee address | callee body range | callee insns (norm) | covered by table? | name it would need |
|---|---|---|---|---|---|---|
| "wputblock" 7920-8004 | 36 | 252564 / 0x3da94 | 252564-252653 (0x3da94-0x3daed) | 42 (42) | NO | "wputblock" (derived from wrapper) |
| "wgtprintf" 10112-10184 | 25 | 9948 / 0x26dc | 9948-10109 (0x26dc-0x277d) | 62 (61) | NO | "wgtprintf" (derived from wrapper) |
| "set_game_speed" 54176-54246 | 25 | 443036 / 0x6c29c | 443036-443058 (0x6c29c-0x6c2b2) | 9 (9) | NO | "set_game_speed" (derived from wrapper) |
| "restore_after_dialog" 55632-55665 | 12 | 55540 / 0xd8f4 | 55540-55563 (0xd8f4-0xd90b) | 9 (9) | NO | "restore_after_dialog" (derived from wrapper) |
| "my_fade_out" 60000-60057 | 20 | 59352 / 0xe7d8 | 59352-59998 (0xe7d8-0xea5e) | 179 (175) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "my_fade_out" 60000-60057 | 20 | 400252 / 0x61b7c | 400252-400272 (0x61b7c-0x61b90) | 7 (7) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "SetAreaLightLevel" 63668-63761 | 26 | 63508 / 0xf814 | 63508-63625 (0xf814-0xf889) | 34 (33) | NO | "SetAreaLightLevel" (derived from wrapper) |
| "MoveToWalkableArea" 64200-64313 | 40 | 63764 / 0xf914 | 63764-64147 (0xf914-0xfa93) | 126 (125) | NO | "MoveToWalkableArea" (derived from wrapper) |
| "new_room" 78340-78391 | 19 | 62716 / 0xf4fc | 62716-63320 (0xf4fc-0xf758) | 155 (154) | NO | ambiguous - wrapper has 3 unique uncovered callees |
| "new_room" 78340-78391 | 19 | 65216 / 0xfec0 | 65216-78218 (0xfec0-0x1318a) | 2544 (2522) | NO | ambiguous - wrapper has 3 unique uncovered callees |
| "new_room" 78340-78391 | 19 | 78300 / 0x131dc | 78300-78339 (0x131dc-0x13203) | 13 (13) | NO | ambiguous - wrapper has 3 unique uncovered callees |
| "processallevents" 80828-80931 | 34 | 78848 / 0x13400 | 78848-80774 (0x13400-0x13b86) | 543 (535) | NO | "processallevents" (derived from wrapper) |
| "ChangeCursorGraphic" 82052-82157 | 33 | 12352 / 0x3040 | 12352-12440 (0x3040-0x3098) | 32 (31) | NO | "ChangeCursorGraphic" (derived from wrapper) |
| "run_event_block_inv" 84424-84528 | 33 | 195252 / 0x2fab4 | 195252-195872 (0x2fab4-0x2fd20) | 195 (193) | NO | "run_event_block_inv" (derived from wrapper) |
| "do_corner" 126504-126619 | 40 | 11736 / 0x2dd8 | 11736-12146 (0x2dd8-0x2f72) | 116 (114) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "do_corner" 126504-126619 | 40 | 106176 / 0x19ec0 | 106176-106604 (0x19ec0-0x1a06c) | 156 (155) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "DisplaySpeech" / "__sc_displayspeech" 140796-140905 | 35 | 134668 / 0x20e0c | 134668-139844 (0x20e0c-0x22244) | 1489 (1489) | NO | "DisplaySpeech" (derived from wrapper) |
| "GetMessageText" 142028-142072 | 16 | 141740 / 0x229ac | 141740-142027 (0x229ac-0x22acb) | 84 (82) | NO | "GetMessageText" (derived from wrapper) |
| "RawRestoreScreen" 142820-142921 | 34 | 46656 / 0xb640 | 46656-46831 (0xb640-0xb6ef) | 44 (43) | NO | "RawRestoreScreen" (derived from wrapper) |
| "RawClearScreen" 142924-142994 | 21 | 253476 / 0x3de24 | 253476-253511 (0x3de24-0x3de47) | 19 (19) | NO | "RawClearScreen" (derived from wrapper) |
| "SaveScreenShot" 144192-144277 | 33 | 461312 / 0x70a00 | 461312-461443 (0x70a00-0x70a83) | 54 (52) | NO | "SaveScreenShot" (derived from wrapper) |
| "AnimateCharacter" 146384-146414 | 15 | 146584 / 0x23c98 | 146584-147066 (0x23c98-0x23e7a) | 149 (148) | NO | "AnimateCharacter" (derived from wrapper) |
| "RunDialog" 156016-156117 | 32 | 197488 / 0x30370 | 197488-199961 (0x30370-0x30d19) | 710 (702) | NO | "RunDialog" (derived from wrapper) |
| "GetCharacterAt" 159396-159461 | 24 | 158220 / 0x26a0c | 158220-159395 (0x26a0c-0x26ea3) | 369 (363) | NO | "GetCharacterAt" (derived from wrapper) |
| "SeekMODPattern" 163904-163940 | 14 | 774776 / 0xbd278 | 774776-774835 (0xbd278-0xbd2b3) | 11 (11) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "SeekMODPattern" 163904-163940 | 14 | 774960 / 0xbd330 | 774960-774965 (0xbd330-0xbd335) | 2 (2) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "SeekMP3PosMillis" 163944-164004 | 21 | 740492 / 0xb4c8c | 740492-740588 (0xb4c8c-0xb4cec) | 36 (35) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "SeekMP3PosMillis" 163944-164004 | 21 | 1082244 / 0x108384 | 1082244-1082276 (0x108384-0x1083a4) | 10 (10) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "GetMP3PosMillis" 164008-164093 | 29 | 741408 / 0xb5020 | 741408-741512 (0xb5020-0xb5088) | 31 (31) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "GetMP3PosMillis" 164008-164093 | 29 | 1082696 / 0x108548 | 1082696-1082756 (0x108548-0x108584) | 18 (18) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "SeekMIDIPosition" 164096-164121 | 10 | 477260 / 0x7484c | 477260-478131 (0x7484c-0x74bb3) | 221 (221) | NO | "SeekMIDIPosition" (derived from wrapper) |
| "SetSoundVolume" 164692-164800 | 39 | 50316 / 0xc48c | 50316-50679 (0xc48c-0xc5f7) | 118 (118) | NO | "SetSoundVolume" (derived from wrapper) |
| "InputBox" 167080-167143 | 21 | 261032 / 0x3fba8 | 261032-261315 (0x3fba8-0x3fcc3) | 101 (101) | NO | "InputBox" (derived from wrapper) |
| "ListBoxClear" 172540-172580 | 17 | 37792 / 0x93a0 | 37792-37900 (0x93a0-0x940c) | 28 (28) | NO | "ListBoxClear" (derived from wrapper) |
| "ListBoxAdd" 172632-172695 | 25 | 37648 / 0x9310 | 37648-37788 (0x9310-0x939c) | 42 (42) | NO | "ListBoxAdd" (derived from wrapper) |
| "CallRoomScript" 177540-177601 | 18 | 246728 / 0x3c3c8 | 246728-246854 (0x3c3c8-0x3c446) | 46 (46) | NO | "CallRoomScript" (derived from wrapper) |
| "FadeIn" 178788-178809 | 9 | 61164 / 0xeeec | 61164-62243 (0xeeec-0xf323) | 334 (329) | NO | "FadeIn" (derived from wrapper) |
| "SetViewport" 186228-186276 | 12 | 108000 / 0x1a5e0 | 108000-108172 (0x1a5e0-0x1a68c) | 40 (40) | NO | "SetViewport" (derived from wrapper) |
| "SetBackgroundFrame" 186484-186576 | 26 | 186368 / 0x2d800 | 186368-186430 (0x2d800-0x2d83e) | 20 (20) | NO | "SetBackgroundFrame" (derived from wrapper) |
| "StrToLowerCase" 190172-190222 | 17 | 1218016 / 0x1295e0 | 1218016-1218052 (0x1295e0-0x129604) | 18 (15) | NO | "StrToLowerCase" (derived from wrapper) |
| "StrToUpperCase" 190224-190274 | 17 | 1217072 / 0x129230 | 1217072-1217108 (0x129230-0x129254) | 18 (15) | NO | "StrToUpperCase" (derived from wrapper) |
| "invscreen" 213088-213161 | 24 | 206560 / 0x326e0 | 206560-213085 (0x326e0-0x3405d) | 1347 (1337) | NO | "invscreen" (derived from wrapper) |
| "do_main_cycle" 224740-224789 | 19 | 78392 / 0x13238 | 78392-78461 (0x13238-0x1327d) | 20 (20) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "do_main_cycle" 224740-224789 | 19 | 224244 / 0x36bf4 | 224244-224737 (0x36bf4-0x36de1) | 117 (115) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "__my_wbutt" 256528-256624 | 38 | 8240 / 0x2030 | 8240-8261 (0x2030-0x2045) | 9 (9) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "__my_wbutt" 256528-256624 | 38 | 401588 / 0x620b4 | 401588-401798 (0x620b4-0x62186) | 95 (95) | NO | ambiguous - wrapper has 2 unique uncovered callees |
| "quitdialog" 263536-263637 | 37 | 141556 / 0x228f4 | 141556-141641 (0x228f4-0x22949) | 24 (24) | NO | "quitdialog" (derived from wrapper) |
| "cd_sendrequest" 276780-276914 | 40 | 1222816 / 0x12a8a0 (tail-jump thunk -> 0x131ef0); via tail-jump thunk 0x12a8a0->0x131ef0 | 1253104-1253135 (0x131ef0-0x131f0f) | 13 (13) | NO | "cd_sendrequest" (derived from wrapper) |
| "lzwexpand_to_mem" 318712-318781 | 23 | 318308 / 0x4db64 | 318308-318710 (0x4db64-0x4dcf6) | 131 (131) | NO | "lzwexpand_to_mem" (derived from wrapper) |
| "gppconio_init" 1215892-1216023 | 28 | 1214824 / 0x128968 | 1214824-1215011 (0x128968-0x128a23) | 53 (53) | NO | "gppconio_init" (derived from wrapper) |
| "putw" 1216640-1216693 | 26 | 1263680 / 0x134840 | 1263680-1263806 (0x134840-0x1348be) | 55 (55) | NO | "putw" (derived from wrapper) |
| "getw" 1216704-1216764 | 28 | 1224272 / 0x12ae50 | 1224272-1224388 (0x12ae50-0x12aec4) | 50 (50) | NO | "getw" (derived from wrapper) |
| "_dos_setfileattr" 1239040-1239138 | 33 | 1277856 / 0x137fa0 | 1277856-1277870 (0x137fa0-0x137fae) | 7 (7) | NO | "_dos_setfileattr" (derived from wrapper) |
| "_doscan" 1260816-1260844 | 10 | 1260848 / 0x133d30 | 1260848-1261593 (0x133d30-0x134019) | 301 (292) | NO | "_doscan" (derived from wrapper) |

### 2.50 - shared uncovered helpers (callee called by >1 wrapper range)

| wrapper name(s) and range | wrapper insns | callee address | callee body range | callee insns (norm) | covered by table? | name it would need |
|---|---|---|---|---|---|---|
| "wsetmode" 5712-5744 | 11 | 1208304 / 0x126ff0 | 1208304-1209233 (0x126ff0-0x127391) | 294 (290) | NO | shared helper (called by 3 wrapper ranges) |
| "wgetmode" 5748-5793 | 13 | 1208304 / 0x126ff0 | 1208304-1209233 (0x126ff0-0x127391) | 294 (290) | NO | shared helper (called by 3 wrapper ranges) |
| "wfreesprites" 7228-7325 | 31 | 348908 / 0x552ec | 348908-349105 (0x552ec-0x553b1) | 76 (76) | NO | shared helper (called by 2 wrapper ranges) |
| "wputblock" 7920-8004 | 36 | 384900 / 0x5df84 | 384900-385693 (0x5df84-0x5e29d) | 279 (277) | NO | shared helper (called by 3 wrapper ranges) |
| "wcopyscreen" 11212-11300 | 36 | 384900 / 0x5df84 | 384900-385693 (0x5df84-0x5e29d) | 279 (277) | NO | shared helper (called by 3 wrapper ranges) |
| "fputstring" 15400-15475 | 29 | 1216032 / 0x128e20 | 1216032-1216158 (0x128e20-0x128e9e) | 55 (55) | NO | shared helper (called by 4 wrapper ranges) |
| "fgetstring" 15476-15557 | 33 | 1216480 / 0x128fe0 | 1216480-1216596 (0x128fe0-0x129054) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "INIreadchar" 32132-32161 | 13 | 1216480 / 0x128fe0 | 1216480-1216596 (0x128fe0-0x129054) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "INIreadint" 33324-33409 | 34 | 1217120 / 0x129260 | 1217120-1217136 (0x129260-0x129270) | 8 (8) | NO | shared helper (called by 2 wrapper ranges) |
| "StopAmbientSound" 50716-50810 | 31 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "RestartGame" 51940-52046 | 35 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "RestartGame" 51940-52046 | 35 | 202496 / 0x31700 | 202496-206521 (0x31700-0x326b9) | 1025 (1022) | NO | shared helper (called by 3 wrapper ranges) |
| "UpdatePalette" / "setpal" 52048-52074 | 10 | 398396 / 0x6143c | 398396-398904 (0x6143c-0x61638) | 157 (157) | NO | shared helper (called by 3 wrapper ranges) |
| "GetTranslationName" 54012-54120 | 37 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetTranslationName" 54012-54120 | 37 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "RestoreGameSlot" 55668-55711 | 16 | 202496 / 0x31700 | 202496-206521 (0x31700-0x326b9) | 1025 (1022) | NO | shared helper (called by 3 wrapper ranges) |
| "GetSaveSlotDescription" 55728-55813 | 31 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetSaveSlotDescription" 55728-55813 | 31 | 202496 / 0x31700 | 202496-206521 (0x31700-0x326b9) | 1025 (1022) | NO | shared helper (called by 3 wrapper ranges) |
| "SaveGameDialog" / "save_game_dialog" 55992-56068 | 24 | 55564 / 0xd90c | 55564-55630 (0xd90c-0xd94e) | 19 (19) | NO | shared helper (called by 3 wrapper ranges) |
| "SetAreaLightLevel" 63668-63761 | 26 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "MoveToWalkableArea" 64200-64313 | 40 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "new_room" 78340-78391 | 19 | 64336 / 0xfb50 | 64336-64408 (0xfb50-0xfb98) | 26 (26) | NO | shared helper (called by 2 wrapper ranges) |
| "ChangeCursorGraphic" 82052-82157 | 33 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "ChangeCursorHotspot" 82204-82341 | 38 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetNextCursorMode" 82528-82558 | 13 | 82344 / 0x141a8 | 82344-82525 (0x141a8-0x1425d) | 61 (59) | NO | shared helper (called by 2 wrapper ranges) |
| "SetCursorMode" / "set_cursor_mode" 82560-82687 | 39 | 80968 / 0x13c48 | 80968-81327 (0x13c48-0x13daf) | 96 (96) | NO | shared helper (called by 2 wrapper ranges) |
| "SetCursorMode" / "set_cursor_mode" 82560-82687 | 39 | 82344 / 0x141a8 | 82344-82525 (0x141a8-0x1425d) | 61 (59) | NO | shared helper (called by 2 wrapper ranges) |
| "SetInvItemPic" 82740-82860 | 37 | 80968 / 0x13c48 | 80968-81327 (0x13c48-0x13daf) | 96 (96) | NO | shared helper (called by 2 wrapper ranges) |
| "SetInvItemPic" 82740-82860 | 37 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "IsButtonDown" 84888-84953 | 26 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "FileClose" 121296-121312 | 8 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "RemoveOverlay" 131812-131859 | 18 | 58936 / 0xe638 | 58936-59021 (0xe638-0xe68d) | 30 (29) | NO | shared helper (called by 2 wrapper ranges) |
| "RemoveOverlay" 131812-131859 | 18 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "MoveOverlay" 132620-132747 | 38 | 58936 / 0xe638 | 58936-59021 (0xe638-0xe68d) | 30 (29) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveOverlay" 132620-132747 | 38 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetSpeechVolume" 133912-134013 | 36 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetSpeechFont" 134052-134098 | 16 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetNormalFont" 134136-134182 | 16 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetSpeechStyle" 134244-134286 | 15 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "PlaySpeech" 134320-134337 | 7 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetVoiceMode" 134392-134468 | 26 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetGlobalInt" 140044-140113 | 21 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetGlobalInt" 140144-140217 | 23 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetScreenTransition" 140264-140306 | 15 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetSkipSpeech" 140364-140406 | 15 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "DisplaySpeech" / "__sc_displayspeech" 140796-140905 | 35 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetMessageText" 142028-142072 | 16 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "RawRestoreScreen" 142820-142921 | 34 | 384900 / 0x5df84 | 384900-385693 (0x5df84-0x5e29d) | 279 (277) | NO | shared helper (called by 3 wrapper ranges) |
| "RawClearScreen" 142924-142994 | 21 | 10316 / 0x284c | 10316-10349 (0x284c-0x286d) | 15 (15) | NO | shared helper (called by 2 wrapper ranges) |
| "RawSetColor" 142996-143019 | 10 | 10316 / 0x284c | 10316-10349 (0x284c-0x286d) | 15 (15) | NO | shared helper (called by 2 wrapper ranges) |
| "SetObjectBaseline" 145700-145759 | 21 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetCharacterBaseline" 145816-145887 | 25 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "ObjectOff" 148204-148283 | 27 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "ObjectOn" 148320-148399 | 27 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetObjectGraphic" 148444-148524 | 27 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetObjectGraphic" 148572-148633 | 23 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "StringToInt" 152136-152161 | 12 | 1217120 / 0x129260 | 1217120-1217136 (0x129260-0x129270) | 8 (8) | NO | shared helper (called by 2 wrapper ranges) |
| "RunDialog" 156016-156117 | 32 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "IsGUIOn" 156856-156941 | 28 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetObjectX" 159904-159965 | 23 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetObjectY" 160004-160065 | 23 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "IsObjectAnimating" 160108-160177 | 25 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "IsObjectMoving" 160220-160289 | 25 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "RemoveWalkableArea" 162932-162996 | 20 | 63324 / 0xf75c | 63324-63505 (0xf75c-0xf811) | 63 (63) | NO | shared helper (called by 2 wrapper ranges) |
| "RemoveWalkableArea" 162932-162996 | 20 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "RestoreWalkableArea" 163060-163124 | 20 | 63324 / 0xf75c | 63324-63505 (0xf75c-0xf811) | 63 (63) | NO | shared helper (called by 2 wrapper ranges) |
| "RestoreWalkableArea" 163060-163124 | 20 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "DisableHotspot" 163168-163227 | 19 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "EnableHotspot" 163272-163331 | 19 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetWalkBehindBase" 163388-163459 | 22 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "FlipScreen" 163496-163544 | 17 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetMusicVolume" 164468-164515 | 16 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetMusicVolume" 164468-164515 | 16 | 164176 / 0x28150 | 164176-164403 (0x28150-0x28233) | 69 (68) | NO | shared helper (called by 2 wrapper ranges) |
| "SetMusicMasterVolume" 164576-164636 | 21 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetMusicMasterVolume" 164576-164636 | 21 | 164176 / 0x28150 | 164176-164403 (0x28150-0x28233) | 69 (68) | NO | shared helper (called by 2 wrapper ranges) |
| "SetSoundVolume" 164692-164800 | 39 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "QuitGame" 167024-167078 | 18 | 55564 / 0xd90c | 55564-55630 (0xd90c-0xd94e) | 19 (19) | NO | shared helper (called by 3 wrapper ranges) |
| "QuitGame" 167024-167078 | 18 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "InputBox" 167080-167143 | 21 | 55564 / 0xd90c | 55564-55630 (0xd90c-0xd94e) | 19 (19) | NO | shared helper (called by 3 wrapper ranges) |
| "InputBox" 167080-167143 | 21 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SaidUnknownWord" 167296-167361 | 22 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SaidUnknownWord" 167296-167361 | 22 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "ParseText" 168296-168326 | 12 | 167508 / 0x28e54 | 167508-168294 (0x28e54-0x29166) | 245 (240) | NO | shared helper (called by 2 wrapper ranges) |
| "Said" 168328-168381 | 21 | 167508 / 0x28e54 | 167508-168294 (0x28e54-0x29166) | 245 (240) | NO | shared helper (called by 2 wrapper ranges) |
| "FileClose" 169024-169084 | 20 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "FileWrite" 169096-169183 | 34 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "FileWriteRawLine" 169204-169286 | 32 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "FileWriteRawLine" 169204-169286 | 32 | 1216032 / 0x128e20 | 1216032-1216158 (0x128e20-0x128e9e) | 55 (55) | NO | shared helper (called by 4 wrapper ranges) |
| "FileWriteInt" 169668-169719 | 20 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "FileWriteInt" 169668-169719 | 20 | 1216032 / 0x128e20 | 1216032-1216158 (0x128e20-0x128e9e) | 55 (55) | NO | shared helper (called by 4 wrapper ranges) |
| "FileReadInt" 169776-169877 | 37 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "FileReadInt" 169776-169877 | 37 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "FileReadInt" 169776-169877 | 37 | 1216480 / 0x128fe0 | 1216480-1216596 (0x128fe0-0x129054) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "FileReadRawChar" 169896-169965 | 27 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "FileReadRawChar" 169896-169965 | 27 | 1216480 / 0x128fe0 | 1216480-1216596 (0x128fe0-0x129054) | 50 (50) | NO | shared helper (called by 4 wrapper ranges) |
| "FileReadRawInt" 169984-170053 | 27 | 168436 / 0x291f4 | 168436-168545 (0x291f4-0x29261) | 37 (37) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxClear" 172540-172580 | 17 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxAdd" 172632-172695 | 25 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "ListBoxAdd" 172632-172695 | 25 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxGetSelected" 172696-172785 | 31 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxGetNumItems" 172788-172829 | 17 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxGetItemText" 172876-172994 | 39 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "ListBoxGetItemText" 172876-172994 | 39 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxGetItemText" 172876-172994 | 39 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "ListBoxSetSelected" 172996-173036 | 16 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "ListBoxSetTopItem" 173108-173216 | 35 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "ListBoxSetTopItem" 173108-173216 | 35 | 172292 / 0x2a104 | 172292-172536 (0x2a104-0x2a1f8) | 78 (77) | NO | shared helper (called by 7 wrapper ranges) |
| "SetGUIBackgroundPic" 175816-175906 | 28 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "CallRoomScript" 177540-177601 | 18 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "StopDialog" 177704-177740 | 10 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "CyclePalette" 178672-178724 | 20 | 398396 / 0x6143c | 398396-398904 (0x6143c-0x61638) | 157 (157) | NO | shared helper (called by 3 wrapper ranges) |
| "SetPalRGB" 178728-178784 | 23 | 398396 / 0x6143c | 398396-398904 (0x6143c-0x61638) | 157 (157) | NO | shared helper (called by 3 wrapper ranges) |
| "GiveScore" 178920-178986 | 20 | 64336 / 0xfb50 | 64336-64408 (0xfb50-0xfb98) | 26 (26) | NO | shared helper (called by 2 wrapper ranges) |
| "GetInvName" 180748-180866 | 38 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "GetInvName" 180748-180866 | 38 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "MoveCharacter" 180868-180896 | 14 | 160716 / 0x273cc | 160716-161095 (0x273cc-0x27547) | 125 (125) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveCharacterDirect" 180900-180928 | 14 | 160716 / 0x273cc | 160716-161095 (0x273cc-0x27547) | 125 (125) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveObject" 181856-181886 | 15 | 160384 / 0x27280 | 160384-160645 (0x27280-0x27385) | 86 (86) | NO | shared helper (called by 2 wrapper ranges) |
| "MoveObjectDirect" 181888-181918 | 15 | 160384 / 0x27280 | 160384-160645 (0x27280-0x27385) | 86 (86) | NO | shared helper (called by 2 wrapper ranges) |
| "SetTalkingColor" 182268-182338 | 25 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetBackgroundFrame" 186484-186576 | 26 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "SetTimer" 189724-189785 | 19 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "IsTimerExpired" 189824-189925 | 29 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "StrCat" / "_sc_strcat" 190016-190115 | 37 | 189928 / 0x2e5e8 | 189928-190013 (0x2e5e8-0x2e63d) | 26 (26) | NO | shared helper (called by 4 wrapper ranges) |
| "StrCopy" / "strcpy" 190116-190171 | 22 | 189928 / 0x2e5e8 | 189928-190013 (0x2e5e8-0x2e63d) | 26 (26) | NO | shared helper (called by 4 wrapper ranges) |
| "StrToLowerCase" 190172-190222 | 17 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "StrToLowerCase" 190172-190222 | 17 | 189928 / 0x2e5e8 | 189928-190013 (0x2e5e8-0x2e63d) | 26 (26) | NO | shared helper (called by 4 wrapper ranges) |
| "StrToUpperCase" 190224-190274 | 17 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "StrToUpperCase" 190224-190274 | 17 | 189928 / 0x2e5e8 | 189928-190013 (0x2e5e8-0x2e63d) | 26 (26) | NO | shared helper (called by 4 wrapper ranges) |
| "StartCutscene" 213304-213366 | 20 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "EndCutscene" 213400-213469 | 18 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "InterfaceElement" 251480-251572 | 23 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "quitdialog" 263536-263637 | 37 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "MyLabel" 263756-263851 | 37 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "PushButton" 264016-264119 | 39 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "additem" 266216-266326 | 39 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "additem" 266216-266326 | 39 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |
| "cd_getdriveletters" 276684-276777 | 28 | 1222800 / 0x12a890 (tail-jump thunk -> 0x131f10); via tail-jump thunk 0x12a890->0x131f10 | 1253136-1253167 (0x131f10-0x131f2f) | 13 (13) | NO | shared helper (called by 2 wrapper ranges) |
| "cd_sendrequest" 276780-276914 | 40 | 1222800 / 0x12a890 (tail-jump thunk -> 0x131f10); via tail-jump thunk 0x12a890->0x131f10 | 1253136-1253167 (0x131f10-0x131f2f) | 13 (13) | NO | shared helper (called by 2 wrapper ranges) |
| "myputc" 318196-318285 | 27 | 1216032 / 0x128e20 | 1216032-1216158 (0x128e20-0x128e9e) | 55 (55) | NO | shared helper (called by 4 wrapper ranges) |
| "intr" 318784-318920 | 34 | 1208304 / 0x126ff0 | 1208304-1209233 (0x126ff0-0x127391) | 294 (290) | NO | shared helper (called by 3 wrapper ranges) |
| "mfreemem" 320360-320449 | 28 | 348908 / 0x552ec | 348908-349105 (0x552ec-0x553b1) | 76 (76) | NO | shared helper (called by 2 wrapper ranges) |
| "save_script_configuration" 339500-339517 | 7 | 120536 / 0x1d6d8 | 120536-121293 (0x1d6d8-0x1d9cd) | 200 (196) | NO | shared helper (called by 67 wrapper ranges) |
| "vsprintf" 1211424-1211478 | 20 | 1254696 / 0x132528 | 1254696-1257942 (0x132528-0x1331d6) | 866 (852) | NO | shared helper (called by 3 wrapper ranges) |
| "sprintf" 1216848-1216901 | 19 | 1254696 / 0x132528 | 1254696-1257942 (0x132528-0x1331d6) | 866 (852) | NO | shared helper (called by 3 wrapper ranges) |
| "printf" 1216912-1216951 | 14 | 1254696 / 0x132528 | 1254696-1257942 (0x132528-0x1331d6) | 866 (852) | NO | shared helper (called by 3 wrapper ranges) |
| "tzdir" 1229952-1230082 | 36 | 1211280 / 0x127b90 | 1211280-1211316 (0x127b90-0x127bb4) | 20 (20) | NO | shared helper (called by 10 wrapper ranges) |

### 2.50 - unresolved indirect calls inside wrapper candidates (14 cases)

| wrapper name(s) and range | call site | operand | resolution |
|---|---|---|---|
| "StopAmbientSound" 50716-50810 | 50775 | esi | UNRESOLVED (indirect) |
| "SetSpeechVolume" 133912-134013 | 133994 | esi | UNRESOLVED (indirect) |
| "SetSoundVolume" 164692-164800 | 164784 | esi | UNRESOLVED (indirect) |
| "bmp_read_line" 253528-253566 | 253547 | esi | UNRESOLVED (indirect) |
| "bmp_write_line" 253568-253606 | 253587 | esi | UNRESOLVED (indirect) |
| "drawifneeded" 264120-264182 | 264170 | edi | UNRESOLVED (indirect) |
| "rectfill" 264336-264393 | 264381 | edx | UNRESOLVED (indirect) |
| "drawandmouse" 268412-268469 | 268447 | edi | UNRESOLVED (indirect) |
| "line" 268528-268585 | 268573 | edx | UNRESOLVED (indirect) |
| "getpixel" 338640-338691 | 338673 | ecx | UNRESOLVED (indirect) |
| "__main" 1253024-1253088 | 1253075 | eax | UNRESOLVED (indirect) |
| "_close" 1280288-1280384 | 1280321 | edx | UNRESOLVED (indirect) |
| "_fwalk" 1280928-1280991 | 1280967 | edi | UNRESOLVED (indirect) |
| "__FSEXT_call_open_handlers" 1281364-1281427 | 1281396 | eax | UNRESOLVED (indirect) |

## Notes

- Every range and count above was produced from the disassembled image bytes; no address or name is inferred from another version. Cross-version statements are limited to the 2.07/2.50 DisplaySpeech comparison.
- name it would need is only a naming suggestion derived from the wrapper symbol (__sc_X / X pair -> X); no missing body was renamed. Where multiple unique uncovered callees belong to one wrapper, or a callee is a shared helper, no name is asserted.
- Notable one-to-one hidden bodies besides DisplaySpeech: 2.20 processallevents 41944-42047 -> 0x9ec4 (40644-41943, 374 insns); 2.20 new_room 38940-38975 -> 0x8158 (33112-38893, 1621 insns); 2.50 DisplaySpeech 140796-140905 -> 0x20e0c (134668-139844, 1489 insns); 2.50 GetMessageText 142028-142072 -> 0x229ac (141740-142027, 84 insns); 2.50 new_room 78340-78391 -> 0xfec0 (65216-78218, 2544 insns).

