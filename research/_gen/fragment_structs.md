## 2. Struct layouts verified against the Rob Blanc 1 binary (AGS 2.4b)

**Verified on**: every struct below was checked against the **Rob Blanc 1 2002 binary**, pinned to **AGS 2.4b / ACI 2.40.325** (compiled 20 Jul 2002; see Section 5). No other version is verified in this repo. These layouts are **not** the 2011 AGS 3.2.1.1115 reference-source layout — see the drift column.

**Sources of truth**: `reversing/scripts/apply_structs.py` (the `SAFE_DECLS` block — the only declarations verified safe and applied to the IDB) and the round-by-round evidence in `reversing/notes/struct-layout-drift.md`. A struct absent from `SAFE_DECLS` has NOT been verified against this binary.

**Confidence vocabulary** (as used by the source notes): `high` = direct disassembly evidence (an access site, an allocation constant, a stride); `medium` = positional/arithmetic fit boxed in with zero slack between confirmed fields, or an absence proof with indirect support; `medium-high` = one direct anchor + arithmetic; fields with no stated confidence are padding (`_pad_*`) or have their confidence stated elsewhere in their comment. Anything marked UNCONFIRMED / positional-only is preserved as such below.

**Not to assume from 2011**: `CharacterInfo`/`GameSetupStructBase`/`ExecutingScript`/`SpriteCache`/`ViewStruct272`/`DialogTopic`/`RoomStruct` are substantially different from the 2011 reference; `GUIMain`, `MouseCursor`, `InventoryItemInfo`, `EventBlock`, `EventHappened`, `sprstruc`, `PolyPoints`, `TreeMap` match 2011 with zero drift (the exceptions).

### 2.1 Master table

| struct | size (2.4b) | size/sizeof basis | drift vs 2011 reference |
|---|---|---|---|
| `GUIMain` | 0x184 (388 B) | `imul reg,184h` array-index in remove_popup_interface; matches 2011 declared save-file size | ZERO DRIFT on every confirmed field against 2011 CURRENT GUIMain (Common/acgui.h:664-687) — a rare case; remaining fields filled from that declaration at MEDIUM. objs[30]/objrefptr[30] (earlier objs[60] guess corrected). zorder@+0x70 / transparency / guiId are positional-only. 2011 clickEventHandler background-click behaviour confirmed absent. |
| `CharacterInfo` | 0x140 (320 B) | IDB pre-existing size + `imul ecx,140h` in SetPlayerCharacter | Equals 2011 OldCharacterInfo save-compat ancestor (not the modern CharacterInfo). inv[100] (2011 MAX_INV=301); name[30]@+0x110, scrname[16]@+0x12E, on@+0x13E; actx/acty@+0x10C/+0x10E. Offsets +0x00..+0x1C match 2011 positionally and are cross-validated by ags240 TECHINFO.TXT .CHA layout. |
| `ccInstance` | 0x9A8 (2472 B) | malloc(0x9A8) site in ccCreateInstanceEx | registers[6] not 2011 eight; exportaddr[600] embedded inline (2400 B) vs 2011 malloced pointer; NO call-stack arrays (2002 uses native C recursion, not PUSH_CALL_STACK). stacksize observed 0x7D0 (2000) vs 2011 CC_STACK_SIZE=4000. SREG_MAR=registers[2]@+0x98C, SREG_AX=registers[3]@+0x990. |
| `ccScript` | 0x1C50 (7248 B) | malloc(0x1C50) site in fread_script | Fixed 600-entry imports[]/exports[]/export_addr[] arrays vs 2011 dynamically-sized; no Sections block (fileVer>=83); fixuptypes/fixups/numfixups confirmed @+0x18/+0x1C/+0x20; instances@+0x1C4C. |
| `GUIButton` | 0x84 (132 B) | vtable read at 0x4AD4A0 + sizeof(GUIButton)==0x84 confirmed | Flat struct with GUIObject base fields inlined (flags@+0x04, x@+0x08, y@+0x0C, wid@+0x10, hit@+0x14, zorder@+0x18, activated@+0x1C). text[50]@+0x20 then 12-int block +0x54..+0x80 matching 2011 declared order with zero drift. |
| `GUITextBox` | 0xF4 (minimum) | fwrite/fread ElementSize=0xC8(200) + 3-int block | Fixed char text[200]@+0x20, font@+0xE8, textcol@+0xEC, exflags@+0xF0; matches 2011 order with zero drift on those fields. 2011 later replaced text[] with a dynamic char* (AGS 3.x). |
| `GUILabel` | 0xF4 (minimum) | same 200-byte text fwrite/fread pattern as GUITextBox | Fixed char text[200]@+0x20; 3rd tail int is align@+0xF0. 2011 has dynamic text plus an explicit dead comment of the old 200-byte fwrite (acgui.cpp:276) and a version<113 branch. |
| `GUIListBox` | 0x1DC (minimum) | 44-byte bulk fwrite at +0x1B0 reproducing an 11-int block; items[] stride | items[100] (4-byte stride) spans +0x20..+0x1B0; saveGameIndex[] confirmed absent; 11-int block (numItems..exflags) @+0x1B0..+0x1DC; 2011 selectedbgcol/alignment/reserved1 absent. |
| `GUIInv` | 0x24 (minimum) | vtable at 0x4AD50C; isover@+0x20 reads/writes | Only GUIObject base + isover@+0x20; 2011 charId/itemWidth/itemHeight/topIndex absent (predates format version 109). |
| `GUISlider` | 0x30 (minimum) | vtable at 0x4AD530; 16-byte bulk fwrite at +0x20 | min@+0x20, max@+0x24, value@+0x28, mpressed@+0x2C; 2011 handlepic/handleoffset/bgimage absent from WriteToFile. |
| `SpriteCache` | 0x10 (16 B) | IDB pre-existing size; confirmed via SpriteCache::initFile | Only 4 fields (offsets/elements/images/ff); the entire 2011 LRU-eviction bookkeeping (mrulist, liststart/end, sizes, flags, cachesize...) absent. |
| `TreeMap` | 0x10 (16 B) | operator new(0x10) site | 4 pointers, zero drift from 2011 inline TreeMap. |
| `EventBlock` | 0x94 (148 B) | run_event_block loop bounds + 2011 declared EventBlock | ZERO DRIFT in type, order and offset vs Common/acroom.h:239-246. Used as __charcond[50]/__invcond[100] in GameSetupStructBase and hscond[20]/objcond[10]/misccond in RoomStruct/RoomStatus. |
| `MouseCursor` | stride 0x18 (24 B); 0x15 (21 B) of named fields + 3 pad | imul reg,18h indexing; pic/hotx/hoty/view/flags/name | ZERO DRIFT vs 2011 declared layout (mcurs[]); name[10]@+0x0A is positional-only (MEDIUM). |
| `InterfaceElement` | 0x334 (820 B) | `imul reg,334h` array stride + popup/on match | button[0x2D0] = InterfaceButton[MAXBUTTON=20]; numbuttons@+0x50; matches 2011 total size with zero drift. |
| `InventoryItemInfo` | 0x44 (68 B) | `imul reg,44h` at every access site | matches 2011 declared total; cursorPic confirmed absent; reserved fields boxed. |
| `GameSetupStructBase` | 0xBF84 (49028 B) | IDB pre-existing size + fread(&game_gamename, sizeof, 1, file) | FULLY MAPPED, byte-for-byte. Its true identity is OriGameSetupStruct (Common/acroom.h:2769) — AGS oldest save-compat ancestor. 2011 GameSetupStructBase is ~3900 B. gamename[30] (2011 50), options[20] char (2011 int32[100]), paluses[256], defpal[256], iface[10], mcurs[10], chars, __charcond[50], __invcond[100], invinfo[100], messages[500], spriteflags[6000]. CONFIRMED ABSENT: numcursors, default_lipsync_frame, invhotdotsprite, default_resolution. |
| `ExecutingScript` | 0x6C (108 B) | rep movsd of 0x1B dwords in post_script_cleanup + imul*0x6C | FULLY MAPPED; 2011 ~725 B struct (postScriptActions queue) absent — 2002 gives the 5 post-script actions dedicated fields (inst/forked/newnum/ooo/...). |
| `DialogTopic` | 0x484 (1156 B) | `imul reg,484h` + malloc(numdialog*0x484+5) | optionnames[15][0x46] (70 chars — 2011 30x150), optionflags[15], entrypoints[15], codesize, numoptions@+0x480. topicFlags CONFIRMED ABSENT (zero slack at 0x484). |
| `MoveList` | 0x200 (512 B) | shl eax,9 stride + SaveGameSlot fwrite | pos[40]@+0x000, numstage@+0x0A0, xpermove[40], ypermove[40], fromx..lasty, doneflag; direct CONFIRMED ABSENT. |
| `ViewFrame272` | 0x1C (28 B) | imul reg,1Ch frame-index sites | pic@+0x00, xoffs/yoffs (unconfirmed), speed@+0x08, flags@+0x0C (a real bit is tested but NOT VFLG_FLIPSPRITE), sound/reserved unconfirmed. |
| `ViewStruct272` | 0x8D4 (2260 B) | imul eax,ElementCount(numviews),8D4h + malloc/fread in load_ac2game_dta | DRIFT: 8 loops x 10 frames here vs 2011 16 loops x 20 frames; no loopflags[] array; numframes[8]@+0x0A; frames[8][10]@+0x14. |
| `RoomObject` | 0x20 (32 B) | shl reg,5 stride | No zoom/tint/last-width fields; matches 2011 leading fields. |
| `AnimationStruct` | 0x18 (24 B) each (part of FullAnimation) | 10*sizeof(AnimationStruct)+4 == GameAnimation total 0xF4 | Matches 2011 AnimationStruct (the struct 2011 names GameAnimation); fields x,y,data,object,speed,action,wait. |
| `FullAnimation` | 0xF4 (244 B) | stage[10] + numstages = 10*0x18+4 | Matches 2011 FullAnimation (the 2002 graphical-script animation resource — still live here, 2.5 removes it). |
| `RoomStatus` | 0x1390 (5008 B) | both array-stride and access-site confirmation | beenhere@+0x00, numobj@+0x04, obj[10]@+0x08, flagstates[15]@+0x148, tsdatasize/tsdata@+0x168/+0x16C, hscond[20]@+0x170, objcond[10]@+0xD00, misccond@+0x12C8, hotspot_enabled[20]@+0x135C, walkbehind_base[15]@+0x1370. Predates 2011 NewInteraction fields. |
| `WordsDictionary` | 0xBB84 (48004 B) heap blob | malloc size and (total-0xAFCC)/2 arithmetic | Flattened fixed-capacity blob: num_words@+0x00, word[1500][30]@+0x0004, wordnum[1500]@+0xAFCC. |
| `GameState` | 0x964 (2404 B) | SaveGameSlot fwrite(stream, 0x964, 1) / sizeof(GameState) argument | FULLY MAPPED (72 fields listed). globalvars[50]@+0x14, globalscriptvars[300]@+0x15C (2011 MAXGSVALUES=500), filenumbers[20]@+0x93C ends exactly at +0x964. |
| `ScreenOverlay` | stride 0x14 (20 B) | one field per assignment in add_screen_overlay; base dword_4CD220 | pic@0x00, type@0x04, x@0x08, y@0x0C, timeout@0x10. |
| `sprstruc` | 0x0A (10 B) | load_main_block memset/fread of 100-byte sprs[10]; constructor writes [this+8]=0 | ZERO DRIFT: short sprnum,x,y,room,on; 5 packed shorts. |
| `PolyPoints` | 0xF4 (244 B) | fread(rst+0x1574, 0F4h, numwalkareas); constructor writes [this+0F0h]=0 | ZERO DRIFT: int x[30], int y[30], int numpoints@+0xF0. |
| `RoomStruct` | no sizeof anchor; used up to +0x3A20 | load_room / load_main_block / roomstruct::roomstruct access footprints | Reachable code touches nothing past +0x3A20. 2011 trailing fields all confirmed absent: bpalettes, localvars/numLocalVars, lastLoadNum*, CustomProperties hsProps, gameId, ebpalShared[MAX_BSCENE]. Contains ebscene[5]@+0x3A0C, compiled_script@+0x39F8, scripts@+0x39F4. |
| `SOUNDCLIP` | 8 B | operator new site + constructor | 2011 ~0x40-byte SOUNDCLIP is much bigger; 2002 has vtbl + done only. |
| `MYWAVE` | 0x10 (16 B) | operator new site | matches the operator new site size. |
| `MYMP3` | 0x18 (24 B) | operator new site | matches the operator new site size. |
| `MYSTATICMP3` | 0x18 (24 B) | operator new site | matches the operator new site size. |
| `SpriteListEntry` | 0x14 (20 B) | stride *0x14 | new-to-2002 predecessor struct for the sprite list. |
| `EventHappened` | 0x14 (20 B) | stride 0x14 | process_event switch matches all five EV_* constants; zero drift on fields. |
| `OnScreenWindow` | 0x10 (16 B) | stride 0x10 | exists verbatim in 2011 at Engine/acdialog.h:187-192 (CSCI built-in dialog widget system). |

Also verified safe but not a struct: `block` = `BITMAP *` (pointer typedef, layout-independent, `apply_structs.py`) and `roomstruct` (the 4 block pointers walls/object/lookat/regions, 0x10 B — the IDB already had it complete, `struct-layout-drift.md` section Verified SAFE).

### 2.2 Field tables

Only fields present in `SAFE_DECLS` are listed; `_pad_*` rows are real declared padding kept for layout arithmetic. The conf column is the confidence stated in the field own comment (blank = none stated there).

#### `GUIMain` — size 0x184 (388 B)

Basis: `imul reg,184h` array-index in remove_popup_interface; matches 2011 declared save-file size. Drift: ZERO DRIFT on every confirmed field against 2011 CURRENT GUIMain (Common/acgui.h:664-687) — a rare case; remaining fields filled from that declaration at MEDIUM. objs[30]/objrefptr[30] (earlier objs[60] guess corrected). zorder@+0x70 / transparency / guiId are positional-only. 2011 clickEventHandler background-click behaviour confirmed absent.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | vtext[4] | char | high |
| 0x04 | name[16] | char | medium |
| 0x14 | clickEventHandler[20] | char | medium |
| 0x28 | x | int |  |
| 0x2C | y | int |  |
| 0x30 | wid | int | high |
| 0x34 | hit | int | high |
| 0x38 | focus | int | high |
| 0x3C | numobjs | int | high |
| 0x40 | popup | int | high |
| 0x44 | popupyp | int | high |
| 0x48 | bgcol | int | high |
| 0x4C | bgpic | int | high |
| 0x50 | fgcol | int | high |
| 0x54 | mouseover | int |  |
| 0x58 | mousewasx | int | high |
| 0x5C | mousewasy | int | high |
| 0x60 | mousedownon | int |  |
| 0x64 | highlightobj | int | high |
| 0x68 | flags | int | high |
| 0x6C | transparency | int | medium |
| 0x70 | zorder | int | medium |
| 0x74 | guiId | int | medium |
| 0x78 | reserved[6] | int | medium |
| 0x90 | on | int |  |
| 0x94 | *objs[30] | void | high |
| 0x10C | objrefptr[30] | int | high |

#### `CharacterInfo` — size 0x140 (320 B)

Basis: IDB pre-existing size + `imul ecx,140h` in SetPlayerCharacter. Drift: Equals 2011 OldCharacterInfo save-compat ancestor (not the modern CharacterInfo). inv[100] (2011 MAX_INV=301); name[30]@+0x110, scrname[16]@+0x12E, on@+0x13E; actx/acty@+0x10C/+0x10E. Offsets +0x00..+0x1C match 2011 positionally and are cross-validated by ags240 TECHINFO.TXT .CHA layout.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | defview | int | high |
| 0x04 | talkview | int | high |
| 0x08 | view | int | high |
| 0x0C | room | int | high |
| 0x10 | prevroom | int | high |
| 0x14 | x | int | high |
| 0x18 | y | int |  |
| 0x1C | wait | int | high |
| 0x20 | flags | int | high |
| 0x24 | following | short | high |
| 0x26 | followinfo | short | high |
| 0x28 | idleview | int | high |
| 0x2C | idletime | short | high |
| 0x2E | idleleft | short | high |
| 0x30 | transparency | short | high |
| 0x32 | baseline | short | high |
| 0x34 | activeinv | int | high |
| 0x38 | loop | short | high |
| 0x3A | frame | short | high |
| 0x3C | walking | short |  |
| 0x3E | animating | short | high |
| 0x40 | walkspeed | short | high |
| 0x42 | animspeed | short | high |
| 0x44 | inv[100] | short | high |
| 0x10C | actx | short | high |
| 0x10E | acty | short | high |
| 0x110 | name[30] | char | high |
| 0x12E | scrname[16] | char | high |
| 0x13E | on | char | high |
| 0x13F | _pad_align[1] | char |  |

#### `ccInstance` — size 0x9A8 (2472 B)

Basis: malloc(0x9A8) site in ccCreateInstanceEx. Drift: registers[6] not 2011 eight; exportaddr[600] embedded inline (2400 B) vs 2011 malloced pointer; NO call-stack arrays (2002 uses native C recursion, not PUSH_CALL_STACK). stacksize observed 0x7D0 (2000) vs 2011 CC_STACK_SIZE=4000. SREG_MAR=registers[2]@+0x98C, SREG_AX=registers[3]@+0x990.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | flags | int | high |
| 0x04 | *globaldata | void | high |
| 0x08 | globaldatasize | int | high |
| 0x0C | *code | unsigned long | high |
| 0x10 | codesize | int | high |
| 0x14 | *strings | char | high |
| 0x18 | stringssize | int | high |
| 0x1C | *exportaddr[600] | void | high |
| 0x97C | *stack | char | high |
| 0x980 | stacksize | int | high |
| 0x984 | registers[6] | int | high |
| 0x99C | pc | int | high |
| 0x9A0 | line_number | int | high |
| 0x9A4 | *instanceof_ | struct ccScript | high |

#### `ccScript` — size 0x1C50 (7248 B)

Basis: malloc(0x1C50) site in fread_script. Drift: Fixed 600-entry imports[]/exports[]/export_addr[] arrays vs 2011 dynamically-sized; no Sections block (fileVer>=83); fixuptypes/fixups/numfixups confirmed @+0x18/+0x1C/+0x20; instances@+0x1C4C.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *globaldata | char | high |
| 0x04 | globaldatasize | int | high |
| 0x08 | *code | unsigned long | high |
| 0x0C | codesize | int | high |
| 0x10 | *strings | char | high |
| 0x14 | stringssize | int | high |
| 0x18 | *fixuptypes | char | high |
| 0x1C | *fixups | long | high |
| 0x20 | numfixups | int | high |
| 0x24 | *imports[600] | void | high |
| 0x984 | numimports | int | high |
| 0x988 | *exports[600] | char | high |
| 0x12E8 | export_addr[600] | long | high |
| 0x1C48 | numexports | int | high |
| 0x1C4C | instances | int | high |

#### `GUIButton` — size 0x84 (132 B)

Basis: vtable read at 0x4AD4A0 + sizeof(GUIButton)==0x84 confirmed. Drift: Flat struct with GUIObject base fields inlined (flags@+0x04, x@+0x08, y@+0x0C, wid@+0x10, hit@+0x14, zorder@+0x18, activated@+0x1C). text[50]@+0x20 then 12-int block +0x54..+0x80 matching 2011 declared order with zero drift.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | flags | unsigned int | high |
| 0x08 | x | int | high |
| 0x0C | y | int | high |
| 0x10 | wid | int | high |
| 0x14 | hit | int | high |
| 0x18 | zorder | int | high |
| 0x1C | activated | int | high |
| 0x20 | text[50] | char | high |
| 0x52 | _pad_align[2] | char |  |
| 0x54 | pic | int | high |
| 0x58 | overpic | int | high |
| 0x5C | pushedpic | int | high |
| 0x60 | usepic | int | high |
| 0x64 | ispushed | int | high |
| 0x68 | isover | int | high |
| 0x6C | font | int | high |
| 0x70 | textcol | int | high |
| 0x74 | leftclick | int | high |
| 0x78 | rightclick | int | high |
| 0x7C | lclickdata | int | high |
| 0x80 | rclickdata | int | high |

#### `GUITextBox` — size 0xF4 (minimum)

Basis: fwrite/fread ElementSize=0xC8(200) + 3-int block. Drift: Fixed char text[200]@+0x20, font@+0xE8, textcol@+0xEC, exflags@+0xF0; matches 2011 order with zero drift on those fields. 2011 later replaced text[] with a dynamic char* (AGS 3.x).

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | flags | unsigned int |  |
| 0x08 | x | int | high |
| 0x0C | y | int | high |
| 0x10 | wid | int | high |
| 0x14 | hit | int | high |
| 0x18 | zorder | int | high |
| 0x1C | activated | int | high |
| 0x20 | text[200] | char | high |
| 0xE8 | font | int | high |
| 0xEC | textcol | int | high |
| 0xF0 | exflags | int | high |

#### `GUILabel` — size 0xF4 (minimum)

Basis: same 200-byte text fwrite/fread pattern as GUITextBox. Drift: Fixed char text[200]@+0x20; 3rd tail int is align@+0xF0. 2011 has dynamic text plus an explicit dead comment of the old 200-byte fwrite (acgui.cpp:276) and a version<113 branch.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | flags | unsigned int |  |
| 0x08 | x | int |  |
| 0x0C | y | int |  |
| 0x10 | wid | int |  |
| 0x14 | hit | int |  |
| 0x18 | zorder | int | high |
| 0x1C | activated | int |  |
| 0x20 | text[200] | char | high |
| 0xE8 | font | int | high |
| 0xEC | textcol | int | high |
| 0xF0 | align | int | high |

#### `GUIListBox` — size 0x1DC (minimum)

Basis: 44-byte bulk fwrite at +0x1B0 reproducing an 11-int block; items[] stride. Drift: items[100] (4-byte stride) spans +0x20..+0x1B0; saveGameIndex[] confirmed absent; 11-int block (numItems..exflags) @+0x1B0..+0x1DC; 2011 selectedbgcol/alignment/reserved1 absent.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | flags | unsigned int |  |
| 0x08 | x | int |  |
| 0x0C | y | int |  |
| 0x10 | wid | int |  |
| 0x14 | hit | int |  |
| 0x18 | zorder | int | high |
| 0x1C | activated | int |  |
| 0x20 | *items[100] | char | high |
| 0x1B0 | numItems | int | high |
| 0x1B4 | selected | int | high |
| 0x1B8 | topItem | int | high |
| 0x1BC | mousexp | int | high |
| 0x1C0 | mouseyp | int | high |
| 0x1C4 | rowheight | int | high |
| 0x1C8 | num_items_fit | int | high |
| 0x1CC | font | int | high |
| 0x1D0 | textcol | int | high |
| 0x1D4 | backcol | int | high |
| 0x1D8 | exflags | int | high |

#### `GUIInv` — size 0x24 (minimum)

Basis: vtable at 0x4AD50C; isover@+0x20 reads/writes. Drift: Only GUIObject base + isover@+0x20; 2011 charId/itemWidth/itemHeight/topIndex absent (predates format version 109).

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | flags | unsigned int |  |
| 0x08 | x | int |  |
| 0x0C | y | int |  |
| 0x10 | wid | int |  |
| 0x14 | hit | int |  |
| 0x18 | zorder | int | high |
| 0x1C | activated | int | high |
| 0x20 | isover | int | high |

#### `GUISlider` — size 0x30 (minimum)

Basis: vtable at 0x4AD530; 16-byte bulk fwrite at +0x20. Drift: min@+0x20, max@+0x24, value@+0x28, mpressed@+0x2C; 2011 handlepic/handleoffset/bgimage absent from WriteToFile.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | flags | unsigned int |  |
| 0x08 | x | int |  |
| 0x0C | y | int |  |
| 0x10 | wid | int |  |
| 0x14 | hit | int |  |
| 0x18 | zorder | int | high |
| 0x1C | activated | int |  |
| 0x20 | min | int | high |
| 0x24 | max | int | high |
| 0x28 | value | int | high |
| 0x2C | mpressed | int | high |

#### `SpriteCache` — size 0x10 (16 B)

Basis: IDB pre-existing size; confirmed via SpriteCache::initFile. Drift: Only 4 fields (offsets/elements/images/ff); the entire 2011 LRU-eviction bookkeeping (mrulist, liststart/end, sizes, flags, cachesize...) absent.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *offsets | long | high |
| 0x04 | elements | long | high |
| 0x08 | **images | void | high |
| 0x0C | *ff | void | high |
| 0x10 | cachesize | long | high |
| 0x14 | *mrulist | int | high |
| 0x18 | *mrubacklink | int | high |
| 0x1C | liststart | int | high |
| 0x20 | listend | int | medium |
| 0x24 | lastLoad | int | high |
| 0x28 | maxCacheSize | long | high |
| 0x2C | lockedSize | long | medium |

#### `TreeMap` — size 0x10 (16 B)

Basis: operator new(0x10) site. Drift: 4 pointers, zero drift from 2011 inline TreeMap.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *left | struct TreeMap | high |
| 0x04 | *right | struct TreeMap | high |
| 0x08 | *text | char | high |
| 0x0C | *translation | char | high |

#### `EventBlock` — size 0x94 (148 B)

Basis: run_event_block loop bounds + 2011 declared EventBlock. Drift: ZERO DRIFT in type, order and offset vs Common/acroom.h:239-246. Used as __charcond[50]/__invcond[100] in GameSetupStructBase and hscond[20]/objcond[10]/misccond in RoomStruct/RoomStatus.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | list[8] | int | high |
| 0x20 | respond[8] | int | high |
| 0x40 | respondval[8] | int | high |
| 0x60 | data[8] | int | high |
| 0x80 | numcmd | int | high |
| 0x84 | score[8] | short | high |

#### `MouseCursor` — size stride 0x18 (24 B); 0x15 (21 B) of named fields + 3 pad

Basis: imul reg,18h indexing; pic/hotx/hoty/view/flags/name. Drift: ZERO DRIFT vs 2011 declared layout (mcurs[]); name[10]@+0x0A is positional-only (MEDIUM).

| off | field | type | conf |
|---|---|---|---|
| 0x00 | pic | int | high |
| 0x04 | hotx | short | high |
| 0x06 | hoty | short | high |
| 0x08 | view | short | high |
| 0x0A | name[10] | char | medium |
| 0x14 | flags | char | high |
| 0x15 | _pad_align[3] | char |  |

#### `InterfaceElement` — size 0x334 (820 B)

Basis: `imul reg,334h` array stride + popup/on match. Drift: button[0x2D0] = InterfaceButton[MAXBUTTON=20]; numbuttons@+0x50; matches 2011 total size with zero drift.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | y2 | int x, y, x2, |  |
| 0x10 | bgcol | int | high |
| 0x14 | fgcol | int | high |
| 0x18 | bordercol | int | high |
| 0x1C | vtextxp | int | high |
| 0x20 | vtextyp | int | high |
| 0x24 | vtextalign | int |  |
| 0x28 | vtext[40] | char | high |
| 0x50 | numbuttons | int | high |
| 0x54 | button[0x2D0] | char | medium |
| 0x324 | flags | int | high |
| 0x328 | reserved_for_future | int | medium |
| 0x32C | popupyp | int | medium |
| 0x330 | popup | char | high |
| 0x331 | on | char | high |
| 0x332 | _pad_align[2] | char |  |

#### `InventoryItemInfo` — size 0x44 (68 B)

Basis: `imul reg,44h` at every access site. Drift: matches 2011 declared total; cursorPic confirmed absent; reserved fields boxed.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | name[25] | char | high |
| 0x19 | _pad_align1[3] | char |  |
| 0x1C | pic | int | high |
| 0x20 | _unconfirmed2[4] | char |  |
| 0x24 | hotx | int | high |
| 0x28 | hoty | int | high |
| 0x2C | _unconfirmed3[0x14] | char |  |
| 0x40 | flags | char | high |
| 0x41 | _pad_align4[3] | char |  |

#### `GameSetupStructBase` — size 0xBF84 (49028 B)

Basis: IDB pre-existing size + fread(&game_gamename, sizeof, 1, file). Drift: FULLY MAPPED, byte-for-byte. Its true identity is OriGameSetupStruct (Common/acroom.h:2769) — AGS oldest save-compat ancestor. 2011 GameSetupStructBase is ~3900 B. gamename[30] (2011 50), options[20] char (2011 int32[100]), paluses[256], defpal[256], iface[10], mcurs[10], chars, __charcond[50], __invcond[100], invinfo[100], messages[500], spriteflags[6000]. CONFIRMED ABSENT: numcursors, default_lipsync_frame, invhotdotsprite, default_resolution.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | gamename[30] | char | high |
| 0x1E | options[20] | unsigned char | high |
| 0x32 | paluses[256] | unsigned char | high |
| 0x132 | defpal[256] | int | high |
| 0x532 | _pad_align2[2] | char |  |
| 0x534 | iface[10] | InterfaceElement | high |
| 0x253C | numiface | int | high |
| 0x2540 | numviews | int | high |
| 0x2544 | mcurs[10] | MouseCursor | high |
| 0x2634 | *globalscript | char | medium-high |
| 0x2638 | numcharacters | int | high |
| 0x263C | *chars | void | high |
| 0x2640 | __charcond[50] | EventBlock | high |
| 0x4328 | __invcond[100] | EventBlock | high |
| 0x7CF8 | *compiled_script | void | high |
| 0x7CFC | playercharacter | int | high |
| 0x7D00 | _pad_unknown3[0x834] | unsigned char |  |
| 0x8534 | totalscore | int | high |
| 0x8538 | numinvitems | short | high |
| 0x853A | _pad_align5[2] | char |  |
| 0x853C | invinfo[100] | InventoryItemInfo | high |
| 0x9FCC | numdialog | int | high |
| 0x9FD0 | numdlgmessage | int | high |
| 0x9FD4 | numfonts | int | high |
| 0x9FD8 | color_depth | int | high |
| 0x9FDC | target_win | int | medium |
| 0x9FE0 | dialog_bullet | int | high |
| 0x9FE4 | hotdot | short | high |
| 0x9FE6 | hotdotouter | short | high |
| 0x9FE8 | uniqueid | int | high |
| 0x9FEC | reserved[2] | int | medium |
| 0x9FF4 | numlang | short | medium |
| 0x9FF6 | langcodes[5][3] | char | medium |
| 0xA005 | _pad_align3[3] | char |  |
| 0xA008 | *messages[500] | void | high |
| 0xA7D8 | fontflags[10] | unsigned char | medium |
| 0xA7E2 | fontoutline[10] | char |  |
| 0xA7EC | numgui | int | high |
| 0xA7F0 | *dict | void | high |
| 0xA7F4 | reserved2[8] | int | high |
| 0xA814 | spriteflags[6000] | unsigned char | high |

#### `ExecutingScript` — size 0x6C (108 B)

Basis: rep movsd of 0x1B dwords in post_script_cleanup + imul*0x6C. Drift: FULLY MAPPED; 2011 ~725 B struct (postScriptActions queue) absent — 2002 gives the 5 post-script actions dedicated fields (inst/forked/newnum/ooo/...).

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *inst | void | high |
| 0x04 | newnum | int | high |
| 0x08 | invscreen | int | high |
| 0x0C | ooo | int | high |
| 0x10 | dlgnum | int | high |
| 0x14 | script_run_another[2][30] | char | high |
| 0x50 | run_another_p1[2] | int | high |
| 0x58 | run_another_p2[2] | int | high |
| 0x60 | numanother | int | high |
| 0x64 | restartgame | int | high |
| 0x68 | forked | char | high |
| 0x69 | _pad_align2[3] | char |  |

#### `DialogTopic` — size 0x484 (1156 B)

Basis: `imul reg,484h` + malloc(numdialog*0x484+5). Drift: optionnames[15][0x46] (70 chars — 2011 30x150), optionflags[15], entrypoints[15], codesize, numoptions@+0x480. topicFlags CONFIRMED ABSENT (zero slack at 0x484).

| off | field | type | conf |
|---|---|---|---|
| 0x000 | optionnames[15][0x46] | char | high |
| 0x41A | _pad_align2[2] | char |  |
| 0x41C | optionflags[15] | int | high |
| 0x458 | *optionscripts | void | high |
| 0x45C | entrypoints[15] | short | high |
| 0x47A | startupentrypoint | short | high |
| 0x47C | codesize | short | high |
| 0x47E | _pad_align[2] | char |  |
| 0x480 | numoptions | int | high |

#### `MoveList` — size 0x200 (512 B)

Basis: shl eax,9 stride + SaveGameSlot fwrite. Drift: pos[40]@+0x000, numstage@+0x0A0, xpermove[40], ypermove[40], fromx..lasty, doneflag; direct CONFIRMED ABSENT.

| off | field | type | conf |
|---|---|---|---|
| 0x000 | pos[40] | int | high |
| 0x0A0 | numstage | int | high |
| 0x0A4 | xpermove[40] | int | high |
| 0x144 | ypermove[40] | int | high |
| 0x1E4 | fromx | int | high |
| 0x1E8 | fromy | int | high |
| 0x1EC | onstage | int | high |
| 0x1F0 | onpart | int | high |
| 0x1F4 | lastx | int | high |
| 0x1F8 | lasty | int | high |
| 0x1FC | doneflag | char | high |
| 0x1FD | direct | char |  |
| 0x1FE | _pad_align[2] | char |  |

#### `ViewFrame272` — size 0x1C (28 B)

Basis: imul reg,1Ch frame-index sites. Drift: pic@+0x00, xoffs/yoffs (unconfirmed), speed@+0x08, flags@+0x0C (a real bit is tested but NOT VFLG_FLIPSPRITE), sound/reserved unconfirmed.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | pic | int | high |
| 0x04 | xoffs | short |  |
| 0x06 | yoffs | short |  |
| 0x08 | speed | short | high |
| 0x0A | _pad_align[2] | char |  |
| 0x0C | flags | int | medium |
| 0x10 | sound | int |  |
| 0x14 | reserved_for_future[2] | int |  |

#### `ViewStruct272` — size 0x8D4 (2260 B)

Basis: imul eax,ElementCount(numviews),8D4h + malloc/fread in load_ac2game_dta. Drift: DRIFT: 8 loops x 10 frames here vs 2011 16 loops x 20 frames; no loopflags[] array; numframes[8]@+0x0A; frames[8][10]@+0x14.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | numloops | short | high |
| 0x02 | numframes[8] | short | high |
| 0x12 | _pad_align[2] | char |  |
| 0x14 | frames[8][10] | ViewFrame272 | high |

#### `RoomObject` — size 0x20 (32 B)

Basis: shl reg,5 stride. Drift: No zoom/tint/last-width fields; matches 2011 leading fields.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | x | int | high |
| 0x04 | y | int | high |
| 0x08 | transparent | int | high |
| 0x0C | num | short | high |
| 0x0E | baseline | short | high |
| 0x10 | view | short | high |
| 0x12 | loop | short | high |
| 0x14 | frame | short | high |
| 0x16 | wait | short | high |
| 0x18 | moving | short | high |
| 0x1A | cycling | char | high |
| 0x1B | overall_speed | char | high |
| 0x1C | on | char | high |
| 0x1D | flags | char | high |
| 0x1E | _pad_align[2] | char |  |

#### `AnimationStruct` — size 0x18 (24 B) each (part of FullAnimation)

Basis: 10*sizeof(AnimationStruct)+4 == GameAnimation total 0xF4. Drift: Matches 2011 AnimationStruct (the struct 2011 names GameAnimation); fields x,y,data,object,speed,action,wait.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | x | int | high |
| 0x04 | y | int | high |
| 0x08 | data | int | high |
| 0x0C | object | int | high |
| 0x10 | speed | int | high |
| 0x14 | action | char | high |
| 0x15 | wait | char | high |
| 0x16 | _pad_align[2] | char |  |

#### `FullAnimation` — size 0xF4 (244 B)

Basis: stage[10] + numstages = 10*0x18+4. Drift: Matches 2011 FullAnimation (the 2002 graphical-script animation resource — still live here, 2.5 removes it).

| off | field | type | conf |
|---|---|---|---|
| 0x000 | stage[10] | AnimationStruct | high |
| 0xF0 | numstages | int | high |

#### `RoomStatus` — size 0x1390 (5008 B)

Basis: both array-stride and access-site confirmation. Drift: beenhere@+0x00, numobj@+0x04, obj[10]@+0x08, flagstates[15]@+0x148, tsdatasize/tsdata@+0x168/+0x16C, hscond[20]@+0x170, objcond[10]@+0xD00, misccond@+0x12C8, hotspot_enabled[20]@+0x135C, walkbehind_base[15]@+0x1370. Predates 2011 NewInteraction fields.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | beenhere | int | high |
| 0x04 | numobj | int | high |
| 0x08 | obj[10] | RoomObject | high |
| 0x148 | flagstates[15] | short | high |
| 0x166 | _pad_align[2] | char |  |
| 0x168 | tsdatasize | int | high |
| 0x16C | *tsdata | char | high |
| 0x170 | hscond[20] | EventBlock | high |
| 0xD00 | objcond[10] | EventBlock | high |
| 0x12C8 | misccond | EventBlock | high |
| 0x135C | hotspot_enabled[20] | char | high |
| 0x1370 | walkbehind_base[15] | short | high |
| 0x138E | _pad_align6[2] | char |  |

#### `WordsDictionary` — size 0xBB84 (48004 B) heap blob

Basis: malloc size and (total-0xAFCC)/2 arithmetic. Drift: Flattened fixed-capacity blob: num_words@+0x00, word[1500][30]@+0x0004, wordnum[1500]@+0xAFCC.

| off | field | type | conf |
|---|---|---|---|
| 0x0000 | num_words | int | high |
| 0x0004 | word[1500][30] | char | high |
| 0xAFCC | wordnum[1500] | short | high |

#### `GameState` — size 0x964 (2404 B)

Basis: SaveGameSlot fwrite(stream, 0x964, 1) / sizeof(GameState) argument. Drift: FULLY MAPPED (72 fields listed). globalvars[50]@+0x14, globalscriptvars[300]@+0x15C (2011 MAXGSVALUES=500), filenumbers[20]@+0x93C ends exactly at +0x964.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | score | int | high |
| 0x04 | usedmode | int | medium-high |
| 0x08 | disabled_user_interface | int | high |
| 0x0C | gscript_timer | int | high |
| 0x10 | debug_mode | int | medium-high |
| 0x14 | globalvars[50] | int | high |
| 0xDC | messagetime | int | medium-high |
| 0xE0 | usedinv | int | high |
| 0xE4 | inv_top | int | high |
| 0xE8 | inv_numdisp | int | high |
| 0xEC | inv_numorder | int | high |
| 0xF0 | inv_numinline | int | high |
| 0xF4 | text_speed | int | high |
| 0xF8 | sierra_inv_color | int | high |
| 0xFC | talkanim_speed | int | high |
| 0x100 | inv_item_wid | int | high |
| 0x104 | inv_item_hit | int | high |
| 0x108 | speech_text_shadow | int | high |
| 0x10C | swap_portrait_side | int | high |
| 0x110 | speech_textwindow_gui | int | high |
| 0x114 | follow_change_room_timer | int | high |
| 0x118 | totalscore | int | high |
| 0x11C | skip_display | int | high |
| 0x120 | no_multiloop_repeat | int | high |
| 0x124 | roomscript_finished | int | high |
| 0x128 | used_inv_on | int | high |
| 0x12C | no_textbg_when_voice | int | high |
| 0x130 | max_dialogoption_width | int | high |
| 0x134 | no_hicolor_fadein | int | medium-high |
| 0x138 | in_cutscene | int | high |
| 0x13C | fast_forward | int | high |
| 0x140 | bg_frame | int | high |
| 0x144 | bg_anim_delay | int | high |
| 0x148 | wait_counter | short | high |
| 0x14A | mboundx1 | short | high |
| 0x14C | mboundx2 | short | high |
| 0x14E | mboundy1 | short | high |
| 0x150 | mboundy2 | short | high |
| 0x154 | fade_effect | int | high |
| 0x158 | bg_frame_locked | int | high |
| 0x15C | globalscriptvars[300] | int | high |
| 0x60C | cur_music_number | int | high |
| 0x610 | music_repeat | int | high |
| 0x614 | play_invorder[100] | short |  |
| 0x6DC | char_width[50] | short | high |
| 0x740 | char_height[50] | short | high |
| 0x7A4 | char_zoom[50] | short | high |
| 0x808 | music_master_volume | int | high |
| 0x80C | walkable_areas_on[16] | char | high |
| 0x81C | screen_flipped | short | high |
| 0x81E | offsets_locked | short | high |
| 0x820 | _pad_unknown5[0x08] | char |  |
| 0x828 | entered_edge | int | high |
| 0x82C | want_speech | int | high |
| 0x830 | cant_skip_speech | int | high |
| 0x834 | stop_dialog_at_end | int | high |
| 0x838 | script_timers[21] | int | high |
| 0x88C | sound_volume | int | high |
| 0x890 | speech_volume | int | high |
| 0x894 | normal_font | int | high |
| 0x898 | speech_font | int | high |
| 0x89C | key_skip_wait | char | high |
| 0x89D | _pad_align7[0x03] | char |  |
| 0x8A0 | swap_portrait_lastchar | int | high |
| 0x8A4 | seperate_music_lib | int | high |
| 0x8A8 | in_conversation | int | high |
| 0x8AC | screen_tint | int | high |
| 0x8B0 | _pad_unexplored7[0x22] | char |  |
| 0x8D2 | bad_parsed_word[100] | char | high |
| 0x936 | _pad_align8[0x02] | char |  |
| 0x938 | raw_color | int | high |
| 0x93C | filenumbers[20] | short | high |

#### `ScreenOverlay` — size stride 0x14 (20 B)

Basis: one field per assignment in add_screen_overlay; base dword_4CD220. Drift: pic@0x00, type@0x04, x@0x08, y@0x0C, timeout@0x10.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | pic | block | high |
| 0x04 | type | int | high |
| 0x08 | x | int | high |
| 0x0C | y | int | high |
| 0x10 | timeout | int | high |

#### `sprstruc` — size 0x0A (10 B)

Basis: load_main_block memset/fread of 100-byte sprs[10]; constructor writes [this+8]=0. Drift: ZERO DRIFT: short sprnum,x,y,room,on; 5 packed shorts.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | sprnum | short | medium-high |
| 0x02 | x | short | medium-high |
| 0x04 | y | short | medium-high |
| 0x06 | room | short | medium-high |
| 0x08 | on | short | high |

#### `PolyPoints` — size 0xF4 (244 B)

Basis: fread(rst+0x1574, 0F4h, numwalkareas); constructor writes [this+0F0h]=0. Drift: ZERO DRIFT: int x[30], int y[30], int numpoints@+0xF0.

| off | field | type | conf |
|---|---|---|---|
| 0x000 | x[30] | int | medium-high |
| 0x078 | y[30] | int | medium-high |
| 0xF0 | numpoints | int | high |

#### `RoomStruct` — size no sizeof anchor; used up to +0x3A20

Basis: load_room / load_main_block / roomstruct::roomstruct access footprints. Drift: Reachable code touches nothing past +0x3A20. 2011 trailing fields all confirmed absent: bpalettes, localvars/numLocalVars, lastLoadNum*, CustomProperties hsProps, gameId, ebpalShared[MAX_BSCENE]. Contains ebscene[5]@+0x3A0C, compiled_script@+0x39F8, scripts@+0x39F4.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | _pad_unknown_0[4] | char |  |
| 0x04 | walls | block | high |
| 0x08 | object | block | high |
| 0x0C | lookat | block | high |
| 0x10 | regions | block | high |
| 0x14 | pal[256][4] | char |  |
| 0x414 | numobj | short | high |
| 0x416 | objyval[15] | short | high |
| 0x434 | whataction[130] | short | high |
| 0x538 | val1[130] | short | high |
| 0x63C | val2[130] | short | high |
| 0x740 | otcond[130] | short | high |
| 0x844 | points[130] | char | high |
| 0x8C6 | left | short | high |
| 0x8C8 | right | short | high |
| 0x8CA | top | short | high |
| 0x8CC | bottom | short | high |
| 0x8CE | numsprs | short | high |
| 0x8D0 | nummes | short | high |
| 0x8D2 | sprs[10] | sprstruc | high |
| 0x936 | password[11] | char | high |
| 0x941 | options[10] | char | high |
| 0x94B | _pad_align_message[1] | char |  |
| 0x94C | *message[100] | char |  |
| 0xADC | msgi[100][2] | char | high |
| 0xBA4 | wasversion | short | high |
| 0xBA6 | flagstates[15] | short | medium |
| 0xBC4 | anims[10] | FullAnimation | high |
| 0x154C | numanims | short | high |
| 0x154E | shadinginfo[16] | short | high |
| 0x156E | _pad_align_walkareas[2] | char |  |
| 0x1570 | numwalkareas | int | high |
| 0x1574 | wallpoints[15] | PolyPoints |  |
| 0x23C0 | numhotspots | int | high |
| 0x23C4 | hswalkto[20][2] | short | high |
| 0x2414 | hotspotnames[20][30] | char | high |
| 0x266C | hscond[20] | EventBlock | high |
| 0x31FC | objcond[10] | EventBlock | high |
| 0x37C4 | misccond | EventBlock | high |
| 0x3858 | objbaseline[10] | int | high |
| 0x3880 | width | short | high |
| 0x3882 | height | short | high |
| 0x3884 | resolution | short | high |
| 0x3886 | walk_area_zoom[16] | short | high |
| 0x38A6 | walk_area_light[16] | short | high |
| 0x38C6 | objectnames[10][30] | char | high |
| 0x39F2 | _pad_align_scripts[2] | char |  |
| 0x39F4 | *scripts | char | high |
| 0x39F8 | *compiled_script | ccScript | high |
| 0x39FC | cscriptsize | int |  |
| 0x3A00 | num_bscenes | int | high |
| 0x3A04 | bscene_anim_speed | int | high |
| 0x3A08 | bytes_per_pixel | int |  |
| 0x3A0C | *ebscene[5] | void | high |

#### `SOUNDCLIP` — size 8 B

Basis: operator new site + constructor. Drift: 2011 ~0x40-byte SOUNDCLIP is much bigger; 2002 has vtbl + done only.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void | high |
| 0x04 | done | int | high |

#### `MYWAVE` — size 0x10 (16 B)

Basis: operator new site. Drift: matches the operator new site size.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | done | int |  |
| 0x08 | *wave | void | high |
| 0x0C | voice | int | high |

#### `MYMP3` — size 0x18 (24 B)

Basis: operator new site. Drift: matches the operator new site size.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | done | int |  |
| 0x08 | *stream | void | high |
| 0x0C | *in | void | high |
| 0x10 | *buffer | void | high |
| 0x14 | chunksize | int | high |

#### `MYSTATICMP3` — size 0x18 (24 B)

Basis: operator new site. Drift: matches the operator new site size.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *vtbl | void |  |
| 0x04 | done | int |  |
| 0x08 | *tune | void | high |
| 0x0C | vol | int | high |
| 0x10 | *mp3buffer | void | high |
| 0x14 | repeat | char | high |

#### `SpriteListEntry` — size 0x14 (20 B)

Basis: stride *0x14. Drift: new-to-2002 predecessor struct for the sprite list.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *bmp | void | high |
| 0x04 | baseline | int | high |
| 0x08 | x | int | high |
| 0x0C | y | int | high |
| 0x10 | transparent | int | high |

#### `EventHappened` — size 0x14 (20 B)

Basis: stride 0x14. Drift: process_event switch matches all five EV_* constants; zero drift on fields.

| off | field | type | conf |
|---|---|---|---|
| 0x00 | type | int | high |
| 0x04 | data1 | int | high |
| 0x08 | data2 | int | high |
| 0x0C | data3 | int | high |
| 0x10 | player | int | high |

#### `OnScreenWindow` — size 0x10 (16 B)

Basis: stride 0x10. Drift: exists verbatim in 2011 at Engine/acdialog.h:187-192 (CSCI built-in dialog widget system).

| off | field | type | conf |
|---|---|---|---|
| 0x00 | *buffer | void | high |
| 0x04 | x | int | high |
| 0x08 | y | int | high |
| 0x0C | oldtop | int | high |