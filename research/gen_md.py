import json, collections
d=json.load(open("/workspace/research/tmp/final.json"))

def base_name(names):
    if len(names)>1:
        non=[n for n in names if not n.startswith("__sc_")]
        if len(non)==1: return non[0]
    return names[0]

def fmt_names(names):
    return " / ".join('"' + n + '"' for n in names)

def name_cell(r, bywrap):
    if r["freq"]>1:
        return "shared helper (called by %d wrapper ranges)" % r["freq"]
    uniq=[x for x in bywrap[(r["wrap_start"],r["wrap_end"])] if x["freq"]==1]
    if len(uniq)==1:
        return '"' + base_name(r["wrap_names"]) + '" (derived from wrapper)'
    return "ambiguous - wrapper has %d unique uncovered callees" % len(uniq)

def callee_cell(r):
    b=r["body"]
    if b["thunk_chain"]:
        return "%d / 0x%x (tail-jump thunk -> 0x%x)" % (r["callee"], r["callee"], b["body_start"])
    return "%d / 0x%x" % (r["callee"], r["callee"])

def range_cell(r):
    b=r["body"]
    return "%d-%d (0x%x-0x%x)" % (b["body_start"], b["end"], b["body_start"], b["end"])

lines=[]
lines.append("# Hidden bodies: uncovered callee bodies of anchored wrapper symbols (2.20, 2.50)")
lines.append("")
lines.append("**The real 2.20 DisplaySpeech body is at 73164 (0x11dcc), range 73164-76461, 942 instructions (941 excluding the single NOP), and it has NO entry of its own in ags220/orig/ac_symbols.txt** - the only entries at 77040-77096 cover the 21-instruction wrapper (DisplaySpeech + __sc_displayspeech).")
lines.append("")
lines.append("The same gap also exists in 2.50: the real DisplaySpeech body is at 134668 (0x20e0c), range 134668-139844, 1489 instructions, and it is not covered by any entry in ags250/orig/ac_symbols.txt (only the 35-instruction wrapper at 140796-140905 is listed, under both names).")
lines.append("")
lines.append("## Method (measured)")
lines.append("")
lines.append("- Images: ags220/orig/ac.coff (2.20, MD5 2c98f7f8cb7458d654b0ffe6c504ad6f, .text 0x10f8-0xa6000) and ags250/orig/ac.coff (2.50, MD5 9b987994d150919990fe022f08ed6f65, .text 0x1120-0x13a200). All addresses are decimal VMAs unless prefixed 0x.")
lines.append("- Disassembly: GNU objdump 2.40 (objdump -d -M intel), re-run from each symbol/callee start with --start-address/--stop-address. A whole-file linear dump is NOT usable: embedded strings/data in .text desynchronise objdump and leave some instruction lines mnemonic-less.")
lines.append("- Anchored tables: ags220/orig/ac_symbols.txt = 660 entries (642 distinct ranges; 18 dual-name pairs), ags250/orig/ac_symbols.txt = 694 entries (675 distinct ranges; 19 dual-name pairs).")
lines.append("- Wrapper test: a table entry whose range is <= 40 linear instructions and whose last instruction is ret/retn or jmp (observed epilogues are add esp,N; leave; ret or leave; ret).")
lines.append("- Coverage test: the callee address is covered iff some table entry of the same version satisfies start <= callee <= end (containment, not just start equality). All direct in-image callees were checked; indirect calls and out-of-image targets are recorded as unresolved below.")
lines.append("- Callee body end: first ret that, after skipping alignment padding (90, 89 f6, 8d 76 00, ...), is NOT followed by a branch target of the same function (so early-return blocks are handled). A 1-instruction jmp thunk is followed to its target and the target body range/count is reported. Validation against all table symbols with byte size <= 600: 2.20 616/625 and 2.50 646/655 matched the table's own end address exactly; the 9 mismatches per version are special functions (exit, _exit, longjmp, setjmp, gppconio_init, __lseek, find_slash, msdos_toupper_fname, pop_dir, setup_screens, __djgpp_hw_exception, StrCaseComp). No hidden-callee end failed to resolve.")
lines.append("- Instruction count = number of objdump instruction lines from body start through the last instruction (the table end convention). norm also drops NOP padding (nop, mov esi,esi, mov edi,edi, lea esi,[esi+0], ...).")
lines.append("")
lines.append("## 1. 2.20 DisplaySpeech body resolution")
lines.append("")
lines.append("| item | value | evidence |")
lines.append("|---|---|---|")
lines.append("| anchored wrapper | DisplaySpeech / __sc_displayspeech, 77040-77096, 21 insns | ac_symbols.txt lines 106-107; ends add esp,0xc; leave; ret |")
lines.append("| wrapper call #1 | 64304 (0xfb30) at site 77069 | shared error helper (170 insns, 64304-64931), called by 40 wrappers; also uncovered |")
lines.append("| wrapper call #2 (real body) | **73164 (0x11dcc)** at site 77087 | push 0x1; push arg; call 0x11dcc; add esp,0xc - exact same shape as the 2.07 wrapper |")
lines.append("| body range | **73164-76461 (0x11dcc-0x12aad)** | starts push ebp; mov ebp,esp; sub esp,0x3c; ends pop ebx; pop esi; pop edi; leave; ret at 76461 |")
lines.append("| instruction count | **942** (941 after dropping 1 NOP) | objdump from 73164 through 76461 inclusive |")
lines.append("| string evidence | 0x11d36 (73014) = !DisplaySpeech: invalid character | pushed by the body error path at 73198 (2.07 has the same string at 0xee9f, immediately before its 61164 body) |")
lines.append("| covered by table? | **NO** | no entry has start <= 73164 <= end; gap between SetVoiceMode (72952-73013) and SetGlobalInt (76492-76558) |")
lines.append("| name it would need | **DisplaySpeech** | the 77040 entry should stay only as __sc_displayspeech (mirrors the 2.07 fix) |")
lines.append("")
lines.append("2.07 cross-check: wrapper 63140-63196 (21 insns) calls 0xeeec = 61164, the real body 61164-62942 (498 linear insns in this measurement); 2.20 wrapper 77040-77096 (21 insns) calls 0x11dcc = 73164. In 2.50, wrapper 140796-140905 (35 insns) calls 0x20e0c = 134668, body 134668-139844 (1489 insns), likewise uncovered.")
lines.append("")
lines.append("## 2. Audit summary")
lines.append("")
lines.append("| version | table entries | wrapper ranges tested (<=40 insns, ends ret/jmp) | direct in-image callee checks | covered | **uncovered checks** | distinct wrapper-range to callee pairs | distinct uncovered callees | indirect/unresolved calls | wrappers ending in tail jmp | out-of-image targets |")
lines.append("|---|---|---|---|---|---|---|---|---|---|---|")
lines.append("| 2.20 | 660 | 390 | 445 | 294 | **151** | 141 | 64 | 17 | 0 | 0 |")
lines.append("| 2.50 | 694 | 402 | 488 | 275 | **213** | 201 | 80 | 14 | 0 | 0 |")
lines.append("")
lines.append("(The uncovered-check count is per anchored symbol; when two names share one range, the pair is listed once in the tables below, hence 151->141 rows for 2.20 and 213->201 rows for 2.50.)")
lines.append("")

for ver in ("2.20","2.50"):
    rows=d[ver]["rows"]
    bywrap=collections.defaultdict(list)
    for r in rows: bywrap[(r["wrap_start"],r["wrap_end"])].append(r)
    unique=[r for r in rows if r["freq"]==1]
    shared=[r for r in rows if r["freq"]>1]
    n_unamb=0; n_amb=0
    for r in unique:
        uniq=[x for x in bywrap[(r["wrap_start"],r["wrap_end"])] if x["freq"]==1]
        if len(uniq)==1: n_unamb+=1
        else: n_amb+=1
    lines.append("## 2.%s %s - hidden bodies" % ("1" if ver=="2.20" else "2", ver))
    lines.append("")
    lines.append("Total hidden pairs: %d; one-to-one hidden bodies (callee called by exactly one wrapper range): %d rows, of which %d have an unambiguous proposed name and %d belong to wrappers with multiple unique uncovered callees; shared uncovered helpers (callee called by >1 wrapper range): %d rows." % (len(rows), len(unique), n_unamb, n_amb, len(shared)))
    lines.append("")
    lines.append("### %s - one-to-one hidden bodies (callee used by exactly one wrapper range)" % ver)
    lines.append("")
    lines.append("| wrapper name(s) and range | wrapper insns | callee address | callee body range | callee insns (norm) | covered by table? | name it would need |")
    lines.append("|---|---|---|---|---|---|---|")
    for r in sorted(unique,key=lambda x:(x["wrap_start"],x["callee"])):
        b=r["body"]
        cal=callee_cell(r)
        if b["thunk_chain"]:
            cal += "; " + b["note"]
        lines.append("| %s %d-%d | %d | %s | %s | %d (%d) | NO | %s |" % (fmt_names(r["wrap_names"]), r["wrap_start"], r["wrap_end"], r["wrap_n"], cal, range_cell(r), b["n"], b["norm"], name_cell(r,bywrap)))
    lines.append("")
    lines.append("### %s - shared uncovered helpers (callee called by >1 wrapper range)" % ver)
    lines.append("")
    lines.append("| wrapper name(s) and range | wrapper insns | callee address | callee body range | callee insns (norm) | covered by table? | name it would need |")
    lines.append("|---|---|---|---|---|---|---|")
    for r in sorted(shared,key=lambda x:(x["wrap_start"],x["callee"])):
        b=r["body"]
        cal=callee_cell(r)
        if b["thunk_chain"]:
            cal += "; " + b["note"]
        lines.append("| %s %d-%d | %d | %s | %s | %d (%d) | NO | %s |" % (fmt_names(r["wrap_names"]), r["wrap_start"], r["wrap_end"], r["wrap_n"], cal, range_cell(r), b["n"], b["norm"], name_cell(r,bywrap)))
    lines.append("")
    un=d[ver]["unresolved"]
    lines.append("### %s - unresolved indirect calls inside wrapper candidates (%d cases)" % (ver, len(un)))
    lines.append("")
    lines.append("| wrapper name(s) and range | call site | operand | resolution |")
    lines.append("|---|---|---|---|")
    for u in sorted(un,key=lambda x:(x["start"],x["site"])):
        lines.append("| %s %d-%d | %d | %s | UNRESOLVED (indirect) |" % (fmt_names(u["wrapper_names"]), u["start"], u["end"], u["site"], u["ops"]))
    lines.append("")

lines.append("## Notes")
lines.append("")
lines.append("- Every range and count above was produced from the disassembled image bytes; no address or name is inferred from another version. Cross-version statements are limited to the 2.07/2.50 DisplaySpeech comparison.")
lines.append("- name it would need is only a naming suggestion derived from the wrapper symbol (__sc_X / X pair -> X); no missing body was renamed. Where multiple unique uncovered callees belong to one wrapper, or a callee is a shared helper, no name is asserted.")
lines.append("- Notable one-to-one hidden bodies besides DisplaySpeech: 2.20 processallevents 41944-42047 -> 0x9ec4 (40644-41943, 374 insns); 2.20 new_room 38940-38975 -> 0x8158 (33112-38893, 1621 insns); 2.50 DisplaySpeech 140796-140905 -> 0x20e0c (134668-139844, 1489 insns); 2.50 GetMessageText 142028-142072 -> 0x229ac (141740-142027, 84 insns); 2.50 new_room 78340-78391 -> 0xfec0 (65216-78218, 2544 insns).")
lines.append("")

open("/workspace/research/hidden_bodies.md","w").write(chr(10).join(lines)+chr(10))
print("wrote", len(lines), "lines")
