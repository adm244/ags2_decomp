## 3. Script VM — SCOM bytecode, SCMD_* opcodes, interpreter structure, and the SeeR-era difference

**Terminology note**: this repo never uses the string "SCOM3". What the disassembly shows is a compiled-script container whose 4-byte signature is literally <<"SCOM">> followed by a 4-byte format version (<<rob_blanc_1.asm:84459>>, string at <<rob_blanc_1.asm:349561>>), read by <<fread_script>>. "SCOM3" in this pack means that SCOM container + the CSCOMP/CSRUN VM (as distinct from the earlier SeeR compiler's format) — see §3.7.

### 3.1 Sources for this section

- <<reversing/notes/csrun-interpreter-evolution.md>> (whole file) — the interpreter's 2002-vs-2011 call structure and the ccInstance discoveries.
- <<reversing/notes/struct-layout-drift.md>> lines 15655–15861 (complete SCMD_* survey, FIXUP_* enum, INSTF_* enum, registers follow-up), lines 7487–7538 (DCMD_* table), lines 8067–8198 (graph-script VM), lines 3605–3790 (ccInstance rounds).
- <<reversing/analysis/matches.json>> (Common/CSRUN.CPP and Common/cscommon.cpp entries — §1.2 lists them; each carries its own evidence text).
- Reference enum: <<Common/CSCOMP.H:268–339>> (SCMD_*), <<Common/CSCOMP.H:18>> (SCOM_VERSION 89), <<Common/CSCOMP.H:165–170>> (FIXUP_*), <<Common/CSCOMP.H:126–133>> (SCOPT_*), <<Common/CSCOMP.H:235–238>> (INSTF_*).

### 3.2 The SCOM container and <<fread_script>>

- Signature: a 4-byte read compared with <<strcmp(gotsig, "SCOM")>>; then a 4-byte little-endian version via <<fget_long>> is read and rejected if it exceeds **0x51 (81)** (<<rob_blanc_1.asm:84459>> for the string push; <<rob_blanc_1.asm:84476>> <<cmp eax, 51h; jle>>; error text <<"file was not written by fwrite_script or seek position is incorrect">> at <<rob_blanc_1.asm:84480>> / string at 349736). In the 2011 reference the same check is `fileVer > SCOM_VERSION` with <<SCOM_VERSION 89>> (<<Common/CSCOMP.H:18>>, <<Common/CSRUN.CPP:2042>>). **So this binary's compiled-script format version is ≤ 81, nine below 2011's 89.**
- <<fread_script>> performs **exactly 8 <<fget_long()>> calls** (fileVer, globaldatasize, codesize, stringssize, numfixups, numimports, numexports, trailing ENDFILESIG) — no 9th, therefore no <<Sections>> block (2011's fileVer>=83 feature) this build. (<<reversing/scripts/apply_structs.py>> <<ccScript>> note; also the <<fget_long>> entry in matches.json.)
- Trailing sentinel <<0xBEEFCAFE>> (<<ENDFILESIG>>): used by <<reversing/scripts/dump_characters_from_data.py>> as a self-check after replaying the loader; it passed against the real shipped data (<<CLAUDE.md:359>>, <<reversing/notes/struct-layout-drift.md:15097>>).
- The script object is <<ccScript>>, size **0x1C50 (7248 B)** — see §2.2. Two instances of it are what <<load_game_file>>/room-file loading reads: the global game script and per-room <<RoomStruct.compiled_script>> (<<apply_structs.py>>; room struct in §2).

### 3.3 SCMD_* opcode set of this build (1–38, zero drift from 2011's numbering)

The interpreter's dispatch range guard is <<sub eax,1; cmp eax,0x25(37); ja default>> — **38 valid opcodes, 1..38 inclusive** (IDA annotates the jump table "switch 38 cases"). All 38 match 2011's declared SCMD_* semantics with zero drift (<<reversing/notes/struct-layout-drift.md:15667–15680>>; names and comments from <<Common/CSCOMP.H:268–305>>).

| opcode | SCMD_* | 2011 comment (CSCOMP.H) |
|---:|---|---|
| 1 | ADD | reg1 += arg2 |
| 2 | SUB | reg1 -= arg2 |
| 3 | REGTOREG | reg2 = reg1 |
| 4 | WRITELIT | m[MAR] = arg2 (copy arg1 bytes) |
| 5 | RET | return from subroutine |
| 6 | LITTOREG | set reg1 to literal value arg2 |
| 7 | MEMREAD | reg1 = m[MAR] |
| 8 | MEMWRITE | m[MAR] = reg1 |
| 9 | MULREG | reg1 *= reg2 |
| 10 | DIVREG | reg1 /= reg2 |
| 11 | ADDREG | reg1 += reg2 |
| 12 | SUBREG | reg1 -= reg2 |
| 13 | BITAND | bitwise reg1 & reg2 |
| 14 | BITOR | bitwise reg1 \| reg2 |
| 15 | ISEQUAL | reg1 == reg2 |
| 16 | NOTEQUAL | reg1 != reg2 |
| 17 | GREATER | reg1 > reg2 |
| 18 | LESSTHAN | reg1 < reg2 |
| 19 | GTE | reg1 >= reg2 |
| 20 | LTE | reg1 <= reg2 |
| 21 | AND | (reg1!=0) && (reg2!=0) -> reg1 |
| 22 | OR | (reg1!=0) \|\| (reg2!=0) -> reg1 |
| 23 | CALL | jump to subroutine at reg1 (same instance; see 3.4) |
| 24 | MEMREADB | reg1 = m[MAR] (1 byte) |
| 25 | MEMREADW | reg1 = m[MAR] (2 bytes) |
| 26 | MEMWRITEB | m[MAR] = reg1 (1 byte) |
| 27 | MEMWRITEW | m[MAR] = reg1 (2 bytes) |
| 28 | JZ | jump if AX==0 to arg1 |
| 29 | PUSHREG | m[SP]=reg1; SP++ |
| 30 | POPREG | SP--; reg1=m[SP] |
| 31 | JMP | jump to arg1 |
| 32 | MUL | reg1 *= arg2 |
| 33 | CALLEXT | call external (imported) function reg1 |
| 34 | PUSHREAL | push reg1 onto real stack |
| 35 | SUBREALSTACK | (real stack adjust) |
| 36 | LINENUM | debug info — source code line number |
| 37 | CALLAS | call external script function |
| 38 | THISBASE | current relative address |

**CONFIRMED ABSENT at the opcode level (39–72)** — the bounds check makes them structurally unreachable, not merely unfound (<<reversing/notes/struct-layout-drift.md:15682–15704>>): 39 NUMFUNCARGS, 40 MODREG, 41 XORREG, 42 NOTREG, 43 SHIFTLEFT, 44 SHIFTRIGHT, 45 CALLOBJ, 46 CHECKBOUNDS, 47–50 MEMWRITEPTR/MEMREADPTR/MEMZEROPTR/MEMINITPTR, 51 LOADSPOFFS, 52 CHECKNULL, 53–62 the float block (FADD..FLTE), 63 ZEROMEMORY, 64 CREATESTRING, 65 STRINGSEQUAL, 66 STRINGSNOTEQ, 67 CHECKNULLREG, 68 LOOPCHECKOFF, 69 MEMZEROPTRND, 70 JNZ, 71 DYNAMICBOUNDS, 72 NEWARRAY. Corroborated by the changelogs: "Added float data type..." first appears in <<ags-archives/ags270/docs/CHANGES.TXT>> and pointer-in-struct support in <<ags-archives/ags271/docs/CHANGES.TXT>> (≈2005–06, years after this binary).

Related enums resolved in the same survey (<<reversing/notes/struct-layout-drift.md:15682–15850>>):
- **FIXUP_* — 6 values (1..6), all present**, matching <<Common/CSCOMP.H:165–170>> and <<Common/CSRUN.CPP:877–923>>: the switch bounds check is <<sub eax,1; cmp eax,5; ja default>>. FIXUP_FUNCTION(2) is a no-op in both (source's line is commented out); FIXUP_IMPORT(4)'s two literal comparisons are the raw opcode values 0x21/0x25 = SCMD_CALLEXT/SCMD_CALLAS. **Drift**: this build does not OR <<INSTANCE_ID_SHIFT>> bits into the rewritten opcode — structurally impossible because <<SystemImports::is_script_import>> returns a plain boolean flag byte rather than 2011's <<ccInstance*>> (<<reversing/notes/struct-layout-drift.md:15772–15783>>).
- **INSTF_* — SHAREDATA(1), ABORTED(2), FREE(4) present; RUNNING(8) ABSENT** — 2011 uses INSTF_RUNNING in SCMD_JMP for the hung-script detector; this build's case 31 is a bare <<pc += arg1; continue;>> with no loop counter. Dated by <<ags-archives/ags256/docs/CHANGES.TXT>> "Added feature to detect hung scripts and abort the game" (<<reversing/notes/struct-layout-drift.md:15826–15850>>).
- **SCOPT_* (8 bits)**: only AUTOIMPORT(8) and DEBUGRUN(0x10) are ever referenced by a shipped engine; the other six are compiler-only (<<reversing/notes/struct-layout-drift.md:15852–15861>>).

### 3.4 Interpreter structure in 2.4b

**The loop function is <<sub_42B394>>** — deliberately left unnamed (<<new_name: null>>, confidence medium in matches.json; write-up <<reversing/notes/csrun-interpreter-evolution.md>>). It is the 2002 predecessor of 2011's <<cc_run_code>> (<<Common/CSRUN.CPP:1287>>) but **not** a 1:1 match:

1. **Native recursion instead of a software call stack.** 2011's non-recursive <<cc_run_code>> + <<call_function()>> trampoline (<<Common/CSRUN.CPP:1217>>) is split out from the 2002 single self-recursive function. In 2002, SCMD_CALLAS (37) pushes the arguments onto the VM data stack (<<registers[SP]>>, i.e. <<ccInstance+0x988>>), saves <<pc>> (<<ccInstance+0x99C>>) in a *plain C local*, recurses into <<sub_42B394>> itself, and on return restores <<pc>> from that local and checks the data-stack pointer for corruption (<<reversing/notes/csrun-interpreter-evolution.md:49–78>>; corrected call-site count: **exactly one** recursive call, in case 37, <<reversing/notes/struct-layout-drift.md:15706–15719>>).
2. **No software call-stack arrays exist in <<ccInstance>>** (2011's <<callStackLineNumber[100]>>/<<callStackAddr[100]>>/<<callStackCodeInst[100]>>/<<callStackSize>>, <<Common/CSCOMP.H:259–262>>, and the <<PUSH_CALL_STACK>>/<<POP_CALL_STACK>> macros, are absent). This is a disproved earlier guess, not an unverified one (<<reversing/notes/csrun-interpreter-evolution.md:65–89>>).
3. The plain <<"stack overflow">> strings (found 4×) guard the **data/operand stack** (<<registers[SP]>> minus <<stack>> against <<stacksize>>), not a call stack. 2011's "Call stack overflow..."/"Call stack underflow..." strings are absent from this binary.
4. **SCMD_CALL (23)** is a same-function jump: it computes the return address via <<word_4BB3B4[opcode*2]>> (a per-opcode operand-size lookup table, the same one the normal post-switch pc-advance uses), pushes it on the VM data stack, and jumps directly inside <<sub_42B394>>.
5. **SCMD_THISBASE (38) + SCMD_CALL (23) replace 2011's SCMD_CALLOBJ (45)**: THISBASE writes <<var_FC[current_depth] = arg1>> (a per-call-frame base offset); CALL branches on whether the current frame's <<var_FC>> entry is non-zero and rebases the jump target by <<target - var_FC[depth] + var_78[depth]>>. CALLOBJ is absent from the dispatch table (<<reversing/notes/struct-layout-drift.md:15721–15735>>).

**Registers (<<ccInstance>>)**: <<registers[6]>> at +0x984 (not 2011's 8 — <<Common/CSCOMP.H>> <<CC_NUM_REGISTERS>> = 8). Individually confirmed: <<registers[1]>> = +0x988 = **SP** (via <<ccCallInstance>>), <<registers[2]>> = +0x98C = **MAR** (dereferenced by WRITELIT/MEMREAD/MEMWRITE, opcodes 4/7/8), <<registers[3]>> = +0x990 = **AX** (tested by JZ opcode 28, written by CALLEXT opcode 33's return value). <<registers[4]/[5]>> (BX/CX) remain positional-only; **SREG_OP / SREG_DX are absent** (struct size + the absence of CALLOBJ, the opcode that would consume SREG_OP) (<<reversing/notes/struct-layout-drift.md:15791–15824>>).

**Globals in .data identified**: <<currentline>> = <<dword_5347F4>>, <<ccError>> = <<dword_5347F8>>, <<ccErrorLine>> = <<dword_5347FC>>, <<current_instance>> = <<dword_534800>> (four consecutive dwords; <<ccGetCurrentInstance()>> = <<sub_42AAA1>>); <<ccCompOptions>> = <<dword_5347F0>> (<<reversing/notes/csrun-interpreter-evolution.md:94–110>>; <<reversing/notes/struct-layout-drift.md:3673–3734>>; matches.json <<cc_error>>/<<ccGetOption>> entries).

**SCMD_LINENUM (36 = 0x24)** handler: <<[ecx+9A0h] = edx; dword_5347F4 = edx>> — matches 2011's `inst->line_number = arg1; currentline = arg1;` (<<Common/CSRUN.CPP:1334–1336>>); confirms <<ccInstance.line_number>>@+0x9A0 and the <<currentline>> global (<<reversing/notes/csrun-interpreter-evolution.md:94–110>>).

**Instance lifecycle functions** (all in <<Common/CSRUN.CPP>>, <<reversing/analysis/matches.json>>): <<ccCreateInstanceEx>> (sub_42AAAB), <<ccCreateInstance>> (sub_42B026), <<ccForkInstance>> (sub_42B039), <<ccFreeInstance>> (sub_42B054, refcount decrement), <<ccCallInstance>> (sub_42BF84, the public re-entry used by CALLAS), <<ccAbortInstance>> (sub_42C24C), <<ccAbortAndDestroyInstance>> (sub_42C270), <<ccGetCurrentInstance>> (sub_42AAA1), <<ccGetSymbolAddr>> (sub_42B11D), <<fread_script>> (sub_42C337), <<fget_long>> (sub_42C318), <<freadstring>> (sub_42C294), <<dump_instruction>> (sub_42A620), <<call_function>> (sub_42B17F), <<SystemImports::add/get_addr_of/get_index_of/is_script_import/remove_range>>, and the global <<simp>> object (<<unk_534930>>).

**<<ccInstance>> stack size observed**: malloc size passed to <<stacksize>> is **0x7D0 (2000)** — differs from 2011's <<CC_STACK_SIZE=4000>> (<<Common/CSCOMP.H:239>>); not resolved whether the constant shrank or the units differ (<<reversing/notes/struct-layout-drift.md:2200>>, §2 field table).

### 3.5 Dialog-script mini-VM (<<DCMD_*>>) — separate from SCMD

<<run_dialog_script>> (matched; renamed from an earlier <<run_dialog_request>> misidentification — <<reversing/notes/struct-layout-drift.md:7430–7486>>) is a second, much smaller interpreter using 2011's <<DCMD_*>> enum (<<Common/acroom.h:2653–2669>>, still declared in 2011 but dead there). Every opcode handled matches its DCMD_ name exactly (<<reversing/notes/struct-layout-drift.md:7487–7538>>):

| opcode | DCMD_* | behaviour in 2.4b |
|---:|---|---|
| 1 | SAY | charID + msgID (2 bytes each); charID==999 -> <<Display()>> (narrator); else GetTranslation + _displayspeech |
| 2 | OPTOFF | optionflags[idx] &= ~1 |
| 3 | OPTON | optionflags[idx] \|= 1 unless DFLG_OFFPERM(2) |
| 4 | RETURN | return -1 |
| 5 | STOPDIALOG | return -2 (RUN_DIALOG_STOP_DIALOG) |
| 6 | OPTOFFFOREVER | optionflags[idx] = (optionflags[idx]&~1)\|2 |
| 7 | RUNTEXTSCRIPT | run_dialog_request-fused branch |
| 8 | GOTODIALOG | 2-byte dialog number, returned |
| 9 | PLAYSOUND | 2-byte sound number -> PlaySound |
| 10 | ADDINV | 2-byte item number -> add_inventory |
| 11 | SETSPCHVIEW | 2-byte view -> view-1 -> game_chars[charID*0x140+4] (CharacterInfo.talkview@+0x04) |
| 12 | NEWROOM | 2-byte room -> NewRoom; return -2 |
| 0xFF | ENDSCRIPT | return -1 |

Any other byte hits an explicit <<"unknown dialog command">> <<quit()>> — so **DCMD_SETGLOBALINT(13), GIVESCORE(14), GOTOPREVIOUS(15), LOSEINV(16) are confirmed absent** (the switch is exhaustive; 2.5's changelog names set-globalint as new — §5).

### 3.6 Legacy graph-script VM (pre-text-script "Graphical Script" feature, still live here)

<<run_graph_script>> (<<sub_41D342>>, renamed from its own error strings) and its 26-case interpreter (<<sub_41CDC3>>, left unnamed) implement AGS's original graphical-script system — removed from the editor in 2.4 and **removed completely in 2.5** (<<ags-archives/ags250/docs/CHANGES.TXT:4>>), with no trace in the 2011 source except one <<whataction[]>> comment. Loader: temp file <<"~acsc%d.tmp">>, script version must be 2, block/element size must be 0xFE (254), a 254-element table of 254-byte records (4-byte command count + up to ten 25-byte command records); runs slot 0; brackets with global <<in_graph_script>>; frees the table (<<reversing/notes/struct-layout-drift.md:8067–8138>>).

Interpreter opcodes (1-based, 26 slots; slot 4 unhandled) (<<reversing/notes/struct-layout-drift.md:8139–8160>>):

<<<text
 1  NewRoom(param)                      14  IF_NOT_FLAG(flag)
 2  GiveScore(param)                    15  IF_FLAG(flag)
 3  StopMoving(playerchar)              16  PlaySound(param)
 4  -- unhandled --                     17  PlayFlic(param2, param)
 5  run_animation(anim, 0)              18  ObjectOn(param)
 6  DisplayMessage(param)               19  IF_INVENTORY_ITEM_HELD(item)
 7  ObjectOff(param)                    20  LoseInventory(item)
 8  RunDialog(param)                    21  IF_ONCE_EVERY_N_LOOPS(n)
 9  add_inventory(param)                22  IF_RANDOM_1_IN_N(n)
10  RUN_SCRIPT -> gscript_request(p)    23  SET_TIMER(n)
11  SET_FLAG(flag)                      24  IF_TIMER_EXPIRED
12  CLEAR_FLAG(flag)                    25  MoveCharacterToObject(obj)
13  STOP (return 0 immediately)         26  IF_USED_INVENTORY_ITEM(item)
>>>

Flags 0–14 map to <<RoomStatus.flagstates[flagnum]>>; flags >= 100 map to a standalone global array (<<dword_4EE89C[]>>); [15,100) is a reserved dead zone (<<reversing/notes/struct-layout-drift.md:8162–8181>>).

### 3.7 How this differs from the SeeR-era engine (2.00–2.15)

- AGS 2.00–2.07 documentation names its script compiler **SeeR 0.92a / 0.94a by Przemyslaw Podsiadly** (<<ags-archives/ags200/DOCS/ags.txt:2223–2224>>, <<ags-archives/ags207/DOCS/ags.txt:2680–2681>>, <<ags-archives/ags207/DOCS/techinfo.txt:49–50>>). The SeeR name appears in 2.00 through 2.15 docs and in **no** version from 2.20 onward (grep across <<ags-archives>>).
- **AGS 2.2 (April 2001) "Completely re-written text script compiler and interpreter"** (<<ags-archives/ags220/DOCS/CHANGES.TXT:7–8>>), and 2.2's TECHINFO switches the answer to "the compiler used is **CSCOMP v0.73**, which I wrote myself" (<<ags-archives/ags220/DOCS/TECHINFO.TXT:49>>); 2.3 onward and 2.4b's own docs say **CSCOMP v0.79** (<<ags-archives/ags230/DOCS/TECHINFO.TXT:49>>, <<ags-archives/ags240/docs/TECHINFO.TXT:49>>).
- Therefore: everything in §3.2–§3.6 (SCOM container, SCMD_* opcodes, <<ccScript>>/<<ccInstance>>, the DCMD dialog VM and the graph-script VM) is **post-2.2** and is not evidence about the SeeR-era (2.06/2.07) script engine. The repo contains **no disassembly of any SeeR-based binary** and no SeeR bytecode spec — a reconstruction of 2.06/2.07 script execution would need the SeeR format from elsewhere. 2.20 is the earliest version the SCOM/SCMD evidence can plausibly generalize back to, and even that has CSCOMP v0.73 vs the binary's v0.79/v81.
- Same 2.2 release also warns: "major under-the-hood changes to AGS this version, so unfortunately you'll need to upgrade all your room files" (<<ags-archives/ags220/DOCS/CHANGES.TXT:5–6>>) — room file format breaks at 2.2, so 2.20's room format is closer to 2.4b's than 2.07's.
- Within the SCOM era the VM stayed stable: 2.5's changes to the script VM are behavioural/limits (e.g. "Stack pointer not 0" fix; removed graphical scripts), not an opcode rewrite; the float/dynamic-pointer opcode families only arrive in 2.70/2.71 (see §3.3).

