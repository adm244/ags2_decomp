import json

S = json.load(open('/workspace/research/_gen/structs_parsed.json'))
BT = chr(96)

META = {
 'GUIMain': ('0x184 (388 B)', BT+'imul reg,184h'+BT+' array-index in remove_popup_interface; matches 2011 declared save-file size', 'ZERO DRIFT on every confirmed field against 2011 CURRENT GUIMain (Common/acgui.h:664-687) — a rare case; remaining fields filled from that declaration at MEDIUM. objs[30]/objrefptr[30] (earlier objs[60] guess corrected). zorder@+0x70 / transparency / guiId are positional-only. 2011 clickEventHandler background-click behaviour confirmed absent.', '2.4b'),
 'CharacterInfo': ('0x140 (320 B)', 'IDB pre-existing size + '+BT+'imul ecx,140h'+BT+' in SetPlayerCharacter', 'Equals 2011 OldCharacterInfo save-compat ancestor (not the modern CharacterInfo). inv[100] (2011 MAX_INV=301); name[30]@+0x110, scrname[16]@+0x12E, on@+0x13E; actx/acty@+0x10C/+0x10E. Offsets +0x00..+0x1C match 2011 positionally and are cross-validated by ags240 TECHINFO.TXT .CHA layout.', '2.4b'),
 'ccInstance': ('0x9A8 (2472 B)', 'malloc(0x9A8) site in ccCreateInstanceEx', 'registers[6] not 2011 eight; exportaddr[600] embedded inline (2400 B) vs 2011 malloced pointer; NO call-stack arrays (2002 uses native C recursion, not PUSH_CALL_STACK). stacksize observed 0x7D0 (2000) vs 2011 CC_STACK_SIZE=4000. SREG_MAR=registers[2]@+0x98C, SREG_AX=registers[3]@+0x990.', '2.4b'),
 'ccScript': ('0x1C50 (7248 B)', 'malloc(0x1C50) site in fread_script', 'Fixed 600-entry imports[]/exports[]/export_addr[] arrays vs 2011 dynamically-sized; no Sections block (fileVer>=83); fixuptypes/fixups/numfixups confirmed @+0x18/+0x1C/+0x20; instances@+0x1C4C.', '2.4b'),
 'GUIButton': ('0x84 (132 B)', 'vtable read at 0x4AD4A0 + sizeof(GUIButton)==0x84 confirmed', 'Flat struct with GUIObject base fields inlined (flags@+0x04, x@+0x08, y@+0x0C, wid@+0x10, hit@+0x14, zorder@+0x18, activated@+0x1C). text[50]@+0x20 then 12-int block +0x54..+0x80 matching 2011 declared order with zero drift.', '2.4b'),
 'GUITextBox': ('0xF4 (minimum)', 'fwrite/fread ElementSize=0xC8(200) + 3-int block', 'Fixed char text[200]@+0x20, font@+0xE8, textcol@+0xEC, exflags@+0xF0; matches 2011 order with zero drift on those fields. 2011 later replaced text[] with a dynamic char* (AGS 3.x).', '2.4b'),
 'GUILabel': ('0xF4 (minimum)', 'same 200-byte text fwrite/fread pattern as GUITextBox', 'Fixed char text[200]@+0x20; 3rd tail int is align@+0xF0. 2011 has dynamic text plus an explicit dead comment of the old 200-byte fwrite (acgui.cpp:276) and a version<113 branch.', '2.4b'),
 'GUIListBox': ('0x1DC (minimum)', '44-byte bulk fwrite at +0x1B0 reproducing an 11-int block; items[] stride', 'items[100] (4-byte stride) spans +0x20..+0x1B0; saveGameIndex[] confirmed absent; 11-int block (numItems..exflags) @+0x1B0..+0x1DC; 2011 selectedbgcol/alignment/reserved1 absent.', '2.4b'),
 'GUIInv': ('0x24 (minimum)', 'vtable at 0x4AD50C; isover@+0x20 reads/writes', 'Only GUIObject base + isover@+0x20; 2011 charId/itemWidth/itemHeight/topIndex absent (predates format version 109).', '2.4b'),
 'GUISlider': ('0x30 (minimum)', 'vtable at 0x4AD530; 16-byte bulk fwrite at +0x20', 'min@+0x20, max@+0x24, value@+0x28, mpressed@+0x2C; 2011 handlepic/handleoffset/bgimage absent from WriteToFile.', '2.4b'),
 'SpriteCache': ('0x10 (16 B)', 'IDB pre-existing size; confirmed via SpriteCache::initFile', 'Only 4 fields (offsets/elements/images/ff); the entire 2011 LRU-eviction bookkeeping (mrulist, liststart/end, sizes, flags, cachesize...) absent.', '2.4b'),
 'TreeMap': ('0x10 (16 B)', 'operator new(0x10) site', '4 pointers, zero drift from 2011 inline TreeMap.', '2.4b'),
 'EventBlock': ('0x94 (148 B)', 'run_event_block loop bounds + 2011 declared EventBlock', 'ZERO DRIFT in type, order and offset vs Common/acroom.h:239-246. Used as __charcond[50]/__invcond[100] in GameSetupStructBase and hscond[20]/objcond[10]/misccond in RoomStruct/RoomStatus.', '2.4b'),
 'MouseCursor': ('stride 0x18 (24 B); 0x15 (21 B) of named fields + 3 pad', 'imul reg,18h indexing; pic/hotx/hoty/view/flags/name', 'ZERO DRIFT vs 2011 declared layout (mcurs[]); name[10]@+0x0A is positional-only (MEDIUM).', '2.4b'),
 'InterfaceElement': ('0x334 (820 B)', BT+'imul reg,334h'+BT+' array stride + popup/on match', 'button[0x2D0] = InterfaceButton[MAXBUTTON=20]; numbuttons@+0x50; matches 2011 total size with zero drift.', '2.4b'),
 'InventoryItemInfo': ('0x44 (68 B)', BT+'imul reg,44h'+BT+' at every access site', 'matches 2011 declared total; cursorPic confirmed absent; reserved fields boxed.', '2.4b'),
 'GameSetupStructBase': ('0xBF84 (49028 B)', 'IDB pre-existing size + fread(&game_gamename, sizeof, 1, file)', 'FULLY MAPPED, byte-for-byte. Its true identity is OriGameSetupStruct (Common/acroom.h:2769) — AGS oldest save-compat ancestor. 2011 GameSetupStructBase is ~3900 B. gamename[30] (2011 50), options[20] char (2011 int32[100]), paluses[256], defpal[256], iface[10], mcurs[10], chars, __charcond[50], __invcond[100], invinfo[100], messages[500], spriteflags[6000]. CONFIRMED ABSENT: numcursors, default_lipsync_frame, invhotdotsprite, default_resolution.', '2.4b'),
 'ExecutingScript': ('0x6C (108 B)', 'rep movsd of 0x1B dwords in post_script_cleanup + imul*0x6C', 'FULLY MAPPED; 2011 ~725 B struct (postScriptActions queue) absent — 2002 gives the 5 post-script actions dedicated fields (inst/forked/newnum/ooo/...).', '2.4b'),
 'DialogTopic': ('0x484 (1156 B)', BT+'imul reg,484h'+BT+' + malloc(numdialog*0x484+5)', 'optionnames[15][0x46] (70 chars — 2011 30x150), optionflags[15], entrypoints[15], codesize, numoptions@+0x480. topicFlags CONFIRMED ABSENT (zero slack at 0x484).', '2.4b'),
 'MoveList': ('0x200 (512 B)', 'shl eax,9 stride + SaveGameSlot fwrite', 'pos[40]@+0x000, numstage@+0x0A0, xpermove[40], ypermove[40], fromx..lasty, doneflag; direct CONFIRMED ABSENT.', '2.4b'),
 'ViewFrame272': ('0x1C (28 B)', 'imul reg,1Ch frame-index sites', 'pic@+0x00, xoffs/yoffs (unconfirmed), speed@+0x08, flags@+0x0C (a real bit is tested but NOT VFLG_FLIPSPRITE), sound/reserved unconfirmed.', '2.4b'),
 'ViewStruct272': ('0x8D4 (2260 B)', 'imul eax,ElementCount(numviews),8D4h + malloc/fread in load_ac2game_dta', 'DRIFT: 8 loops x 10 frames here vs 2011 16 loops x 20 frames; no loopflags[] array; numframes[8]@+0x0A; frames[8][10]@+0x14.', '2.4b'),
 'RoomObject': ('0x20 (32 B)', 'shl reg,5 stride', 'No zoom/tint/last-width fields; matches 2011 leading fields.', '2.4b'),
 'AnimationStruct': ('0x18 (24 B) each (part of FullAnimation)', '10*sizeof(AnimationStruct)+4 == GameAnimation total 0xF4', 'Matches 2011 AnimationStruct (the struct 2011 names GameAnimation); fields x,y,data,object,speed,action,wait.', '2.4b'),
 'FullAnimation': ('0xF4 (244 B)', 'stage[10] + numstages = 10*0x18+4', 'Matches 2011 FullAnimation (the 2002 graphical-script animation resource — still live here, 2.5 removes it).', '2.4b'),
 'RoomStatus': ('0x1390 (5008 B)', 'both array-stride and access-site confirmation', 'beenhere@+0x00, numobj@+0x04, obj[10]@+0x08, flagstates[15]@+0x148, tsdatasize/tsdata@+0x168/+0x16C, hscond[20]@+0x170, objcond[10]@+0xD00, misccond@+0x12C8, hotspot_enabled[20]@+0x135C, walkbehind_base[15]@+0x1370. Predates 2011 NewInteraction fields.', '2.4b'),
 'WordsDictionary': ('0xBB84 (48004 B) heap blob', 'malloc size and (total-0xAFCC)/2 arithmetic', 'Flattened fixed-capacity blob: num_words@+0x00, word[1500][30]@+0x0004, wordnum[1500]@+0xAFCC.', '2.4b'),
 'GameState': ('0x964 (2404 B)', 'SaveGameSlot fwrite(stream, 0x964, 1) / sizeof(GameState) argument', 'FULLY MAPPED (72 fields listed). globalvars[50]@+0x14, globalscriptvars[300]@+0x15C (2011 MAXGSVALUES=500), filenumbers[20]@+0x93C ends exactly at +0x964.', '2.4b'),
 'ScreenOverlay': ('stride 0x14 (20 B)', 'one field per assignment in add_screen_overlay; base dword_4CD220', 'pic@0x00, type@0x04, x@0x08, y@0x0C, timeout@0x10.', '2.4b'),
 'sprstruc': ('0x0A (10 B)', 'load_main_block memset/fread of 100-byte sprs[10]; constructor writes [this+8]=0', 'ZERO DRIFT: short sprnum,x,y,room,on; 5 packed shorts.', '2.4b'),
 'PolyPoints': ('0xF4 (244 B)', 'fread(rst+0x1574, 0F4h, numwalkareas); constructor writes [this+0F0h]=0', 'ZERO DRIFT: int x[30], int y[30], int numpoints@+0xF0.', '2.4b'),
 'RoomStruct': ('no sizeof anchor; used up to +0x3A20', 'load_room / load_main_block / roomstruct::roomstruct access footprints', 'Reachable code touches nothing past +0x3A20. 2011 trailing fields all confirmed absent: bpalettes, localvars/numLocalVars, lastLoadNum*, CustomProperties hsProps, gameId, ebpalShared[MAX_BSCENE]. Contains ebscene[5]@+0x3A0C, compiled_script@+0x39F8, scripts@+0x39F4.', '2.4b'),
 'SOUNDCLIP': ('8 B', 'operator new site + constructor', '2011 ~0x40-byte SOUNDCLIP is much bigger; 2002 has vtbl + done only.', '2.4b'),
 'MYWAVE': ('0x10 (16 B)', 'operator new site', 'matches the operator new site size.', '2.4b'),
 'MYMP3': ('0x18 (24 B)', 'operator new site', 'matches the operator new site size.', '2.4b'),
 'MYSTATICMP3': ('0x18 (24 B)', 'operator new site', 'matches the operator new site size.', '2.4b'),
 'SpriteListEntry': ('0x14 (20 B)', 'stride *0x14', 'new-to-2002 predecessor struct for the sprite list.', '2.4b'),
 'EventHappened': ('0x14 (20 B)', 'stride 0x14', 'process_event switch matches all five EV_* constants; zero drift on fields.', '2.4b'),
 'OnScreenWindow': ('0x10 (16 B)', 'stride 0x10', 'exists verbatim in 2011 at Engine/acdialog.h:187-192 (CSCI built-in dialog widget system).', '2.4b'),
}

out = []
out.append('## 2. Struct layouts verified against the Rob Blanc 1 binary (AGS 2.4b)')
out.append('')
out.append('**Verified on**: every struct below was checked against the **Rob Blanc 1 2002 binary**, pinned to **AGS 2.4b / ACI 2.40.325** (compiled 20 Jul 2002; see Section 5). No other version is verified in this repo. These layouts are **not** the 2011 AGS 3.2.1.1115 reference-source layout — see the drift column.')
out.append('')
out.append('**Sources of truth**: '+BT+'reversing/scripts/apply_structs.py'+BT+' (the '+BT+'SAFE_DECLS'+BT+' block — the only declarations verified safe and applied to the IDB) and the round-by-round evidence in '+BT+'reversing/notes/struct-layout-drift.md'+BT+'. A struct absent from '+BT+'SAFE_DECLS'+BT+' has NOT been verified against this binary.')
out.append('')
out.append('**Confidence vocabulary** (as used by the source notes): '+BT+'high'+BT+' = direct disassembly evidence (an access site, an allocation constant, a stride); '+BT+'medium'+BT+' = positional/arithmetic fit boxed in with zero slack between confirmed fields, or an absence proof with indirect support; '+BT+'medium-high'+BT+' = one direct anchor + arithmetic; fields with no stated confidence are padding ('+BT+'_pad_*'+BT+') or have their confidence stated elsewhere in their comment. Anything marked UNCONFIRMED / positional-only is preserved as such below.')
out.append('')
out.append('**Not to assume from 2011**: '+BT+'CharacterInfo'+BT+'/'+BT+'GameSetupStructBase'+BT+'/'+BT+'ExecutingScript'+BT+'/'+BT+'SpriteCache'+BT+'/'+BT+'ViewStruct272'+BT+'/'+BT+'DialogTopic'+BT+'/'+BT+'RoomStruct'+BT+' are substantially different from the 2011 reference; '+BT+'GUIMain'+BT+', '+BT+'MouseCursor'+BT+', '+BT+'InventoryItemInfo'+BT+', '+BT+'EventBlock'+BT+', '+BT+'EventHappened'+BT+', '+BT+'sprstruc'+BT+', '+BT+'PolyPoints'+BT+', '+BT+'TreeMap'+BT+' match 2011 with zero drift (the exceptions).')
out.append('')
out.append('### 2.1 Master table')
out.append('')
out.append('| struct | size (2.4b) | size/sizeof basis | drift vs 2011 reference |')
out.append('|---|---|---|---|')
order = [s['name'] for s in S]
for nm in order:
    m = META.get(nm)
    if not m:
        m = ('?', '', '', '2.4b')
    out.append('| '+BT+nm+BT+' | %s | %s | %s |' % (m[0], m[1], m[2]))
out.append('')
out.append('Also verified safe but not a struct: '+BT+'block'+BT+' = '+BT+'BITMAP *'+BT+' (pointer typedef, layout-independent, '+BT+'apply_structs.py'+BT+') and '+BT+'roomstruct'+BT+' (the 4 block pointers walls/object/lookat/regions, 0x10 B — the IDB already had it complete, '+BT+'struct-layout-drift.md'+BT+' section Verified SAFE).')
out.append('')
out.append('### 2.2 Field tables')
out.append('')
out.append('Only fields present in '+BT+'SAFE_DECLS'+BT+' are listed; '+BT+'_pad_*'+BT+' rows are real declared padding kept for layout arithmetic. The conf column is the confidence stated in the field own comment (blank = none stated there).')

for nm in order:
    m = META.get(nm, ('?', '', '', '2.4b'))
    st = [x for x in S if x['name'] == nm][0]
    out.append('')
    out.append('#### '+BT+nm+BT+' — size '+m[0])
    out.append('')
    if m[1]:
        out.append('Basis: '+m[1]+'. Drift: '+m[2])
        out.append('')
    out.append('| off | field | type | conf |')
    out.append('|---|---|---|---|')
    for f in st['fields']:
        off = f['offset'] or '?'
        conf = f['conf'] or ''
        out.append('| %s | %s | %s | %s |' % (off, f['name'], f['type'], conf))

open('/workspace/research/_gen/fragment_structs.md', 'w').write('\n'.join(out))
print('wrote', len(out), 'lines')
