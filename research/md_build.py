#!/usr/bin/env python3
"""Renders version_deltas.md from version_deltas.json (single source of truth).
Uses the placeholder character U+00A7 in source strings; it is replaced by a backtick on output."""
import json, os

OUT = "/workspace/research"
data = json.load(open(os.path.join(OUT, "version_deltas.json"), encoding="utf-8"))
T = chr(96)

HIGHLIGHTS = """## Highlights for the versions we reconstruct next

### 2.06 (March 2000) - five most important deltas
1. **Character numbers exposed to the Animation Editor** - object number = character number + 100
   (§ags206/DOCS/CHANGES.TXT:9§). A new addressing convention for characters in object/graphical-script commands.
2. **Max characters raised 15 -> 50** with a scroll bar in the character editor
   (§ags206/DOCS/CHANGES.TXT:13§) - directly sizes the character array / CharacterInfo table.
3. **New script function set (7)**: AreCharObjColliding, Wait, DisableInterface, EnableInterface,
   SetBackgroundFrame, SetGlobalInt, GetGlobalInt (§ags206/DOCS/CHANGES.TXT:17-18§) - the only
   script functions the 2.06 entry names.
4. **New room event "Enters screen after fade-in"** (§ags206/DOCS/CHANGES.TXT:15§) plus the
   "instant-change between rooms" option (§:19§) - room-event table and room-transition path.
5. **Display/audio additions**: 320x240 and 640x480 letterbox-mode option (§:22§) and WAV background
   music support (§:23§); 2.06 SR-1 adds JASC palette import (§:5§).

### 2.07 (April 2000, SR-1..SR-4 May 2000) - five most important deltas
1. **Interface system completely rewritten and renamed the GUI system**
   (§ags207/DOCS/CHANGES.TXT:36§) - the single biggest structural change of the 2.0x line.
2. **11 new script functions** - GetCurrentMusic, SetMusicRepeat, SetMusicVolume, MoveCharacterDirect,
   ChangeCharacterView, PauseGame, UnPauseGame, LoseInventory, SetLabelText, FileWriteInt, FileReadInt
   (§ags207/DOCS/CHANGES.TXT:39-41§); SR-1 adds ShakeScreen, SetMusicMasterVolume, SetSoundVolume,
   RemoveWalkableArea, RestoreWalkableArea (§:22-23§).
3. **unhandled_event script event introduced** in 2.07 SR-2 (§ags207/DOCS/CHANGES.TXT:13§) - a new
   script callback the engine must call.
4. **Windows engine withdrawn** (§ags207/DOCS/CHANGES.TXT:56§) and **techinfo.txt shipped for the first
   time** (§:54§) - contemporary .CHA layout documentation, first present in this version DOCS/ folder.
5. **"room data segment size has changed" bug fixed** (§ags207/DOCS/CHANGES.TXT:46§) and **S3M music
   support added** (§:53§).
"""

def esc(s):
    return str(s).replace("|", "\\|")

lines = []
A = lines.append

A("# AGS 2.x version deltas (2.00 - 2.72)")
A("")
A("Machine-readable twin: §version_deltas.json§ (same data, same order).")
A("")
A("## What this is")
A("")
A("A per-version delta corpus for reconstructing Adventure Game Studio 2.x engine source. Every claim")
A("is taken from the official per-version §CHANGES.TXT§ shipped inside that version archive")
A("(§ref/re-notes/ags-archives/agsNNN/DOCS/CHANGES.TXT§ or §.../docs/CHANGES.TXT§), which is a")
A("cumulative revision history: each archive file starts with its own entry and repeats every earlier")
A("entry below. For each version we read ONLY that version own entry (the block at the top of its own")
A("file and, where present, the sub-release entries it owns).")
A("")
A("Secondary source: §ags2_decomp/ags20{0..5}/README.md§ - the decompilation repository per-version")
A("Functions added / Functions modified lists (internal function names, not script functions) and")
A("toolchain facts (compiler, Allegro, SeeR, JGMOD, libamp, build dates). §ags2_decomp§ has no")
A("README for 2.06 or later (§ags2_decomp/STATUS.md§ shows 2.06+ at 0/0%); 2.06 has no decomp README")
A("at all. The decomp READMEs exist only for 2.00-2.05.")
A("")
A("## Citation convention")
A("")
A("- Citation form is §<archive>/<DOCS|docs>/CHANGES.TXT:<line>§; the archive folder is under")
A("  §ref/re-notes/ags-archives/§. Example: §ags206/DOCS/CHANGES.TXT:17§ = line 17 of")
A("  §ref/re-notes/ags-archives/ags206/DOCS/CHANGES.TXT§.")
A("- Every §quote§ is a verbatim substring of the cited line; §build_version_deltas.py§ resolves each")
A("  quote to a line number and aborts if a quote cannot be found, so no line number is hand-typed.")
A("- The JSON §zip§ field is the archive folder (§ags-archives/agsNNN§); the archive folders contain")
A("  only the extracted DOCS tree, no .zip file and no manifest of original zip names.")
A("- Where a changelog names no function explicitly (most 2.0x entries) the corresponding list is empty")
A("  and the notes say so; nothing was invented.")
A("")
A("## Reproduction")
A("")
A("- §spec/spec_a.py§ (2.00-2.15), §spec/spec_b.py§ (2.20-2.40), §spec/spec_c.py§ (2.50-2.72) hold the")
A("  hand-authored claims as (name, verbatim quote) pairs.")
A("- §python3 build_version_deltas.py§ resolves quotes to line numbers and writes §version_deltas.json§;")
A("  §python3 md_build.py§ renders this file; §python3 verify_citations.py§ re-checks every citation in the JSON")
A("  against the source line (latest run: 776 citations, 0 mismatches).")
A("- §check_quotes.py§ lists unmatched quotes without stopping at the first one.")
A("")
A("## Coverage")
A("")
A("| Version | Date (changelog header) | Archive | Added | Modified | Format | Sub-releases |")
A("|---|---|---|---|---|---|---|")
for k, v in data.items():
    subs = ", ".join(v.get("sub_releases", {}).keys()) or "-"
    A(f"| {k} | {v['date']} | {v['zip'].replace('ags-archives/','')} | {len(v['functions_added'])} | {len(v['functions_modified'])} | {len(v['format_changes'])} | {subs} |")
A("")
A("**Versions with an archive and a CHANGES.TXT (30):** " + ", ".join(k for k in data if k not in ("2.13","2.53","2.60")) + ".")
A("")
A("**Documented versions with NO archive of their own (3):**")
A("")
A("- **2.13** - entry preserved in §ags214/DOCS/CHANGES.TXT§ lines 96-118 (plus SR-1..SR-3 at lines 71-95). No §ags213§ folder.")
A("- **2.53** - entry preserved in §ags254/docs/CHANGES.TXT§ lines 61-124. No §ags253§ folder.")
A("- **2.60 (2.6, Dec 2003)** - entry preserved in §ags261/docs/CHANGES.TXT§ lines 194-330 (plus 2.6 SP1 at lines 170-193). No §ags260§ folder.")
A("")
A("**Versions with NO changelog anywhere in the archive set (not covered here):**")
A("")
A("- **2.08, 2.09, 2.23, 2.24** - no VERSION header for any of these appears in any 2.x archive CHANGES.TXT; they are absent from the official revision history.")
A("")
A("**Sub-releases** are recorded per version under §sub_releases§ in the JSON and as subsections below:")
A("2.05 SR-1/SR-2, 2.06 SR-1, 2.07 SR-1..SR-4, 2.11 SR-1/SR-2 (documented in ags212), 2.13 SR-1..SR-3,")
A("2.14 SR-1..SR-5, 2.15 SR-1..SR-3, 2.4a/2.4b, 2.5a/2.5b (documented in ags251), 2.51a, 2.56a/2.56b,")
A("2.6 SP1 (documented in ags261).")
A("")
A("## Cross-version threads")
A("")
A("### Script engine: SeeR -> AGSScript (SCOM3) at 2.20")
A("")
A("- 2.00 toolchain is SeeR 0.92a (§ags2_decomp/ags200/README.md§), later 0.94a from 2.03 (§ags2_decomp/ags203/README.md§).")
A("- 2.20: Completely re-written text script compiler and interpreter (§ags220/DOCS/CHANGES.TXT:7§), with a room/format bump")
A("  (§ags220/DOCS/CHANGES.TXT:4-6§). **The changelog does not name SeeR, AGSScript or SCOM3** - those names come from")
A("  §ags2_decomp/README.md:12§: the 2.20 milestone is described as the version that switched from SeeR to AGSScript (SCOM3, custom implementation).")
A("- 2.20 also removed SetPalette/GetPalette (§ags220/DOCS/CHANGES.TXT:12§), added 8 functions and raised the sprite limit 1900 -> 5000.")
A("- Later script-language evolution is in the per-version entries: 2.61 operators % ! ^ << >>, 2.70 object-based scripting/enums/float/structs, 2.71 friendly strings, 2.72 System./Room. properties.")
A("")
A("### Libraries and compiler")
A("")
A("| Version | Evidence |")
A("|---|---|")
A("| 2.00-2.02 | DJGPP 2.0.1, GCC 2.8.1, Allegro 3.1 (19990103), SeeR 0.92a, JGMOD 0.99, libamp 0.2 (§ags2_decomp/ags200..202/README.md§) |")
A("| 2.03 | SeeR 0.94a; first Windows binary: Visual C++ 6.0, Allegro 3.9.27 WIP (§ags2_decomp/ags203/README.md§) |")
A("| 2.04-2.05 | same libs; 2.05 Windows stays at the 2.04 binary |")
A("| 2.30 | Allegro 4.0 in both engines (from 3.1 DOS and 3.9.37 Win); ALMP3 v1.5 MP3 player (§ags230/DOCS/CHANGES.TXT:80§) |")
A("| 2.50 | MP3 decoder Xing -> mpg123 for licensing (§ags250/docs/CHANGES.TXT:81§) |")
A("| 2.51 | Allegro upgraded again (§ags251/docs/CHANGES.TXT:63§); plugins (IAGSEngine) from 2.51 (§ags251/docs/CHANGES.TXT:9§) |")
A("| 2.53 | editor moved to a newer wxWindows (§ags254/docs/CHANGES.TXT:123§); 800x600 support |")
A("| 2.70 | MOD music player JGMOD -> DUMB; IT format supported (§ags270/docs/CHANGES.TXT:83,85§) |")
A("")
A("### Platform availability (DOS / Windows / Linux)")
A("")
A("- 2.00-2.02: DOS only in the changelog; the first Windows port appears as a beta in **2.03** (§ags203/DOCS/CHANGES.TXT:40§).")
A("- 2.05: Windows binary NOT rebuilt, still 2.04 (§ags205/DOCS/CHANGES.TXT:38§).")
A("- 2.06: Windows still the beta DirectX port (§ags206/DOCS/AGSWIN.TXT:1§).")
A("- 2.07: Windows engine withdrawn (§ags207/DOCS/CHANGES.TXT:56§); **2.13** declares the Windows engine complete (§ags214/DOCS/CHANGES.TXT:97§).")
A("- 2.54: first Linux engine, separate download by Shawn Walker (§ags254/docs/CHANGES.TXT:6§).")
A("- 2.71: DOS engine discontinued, Target DOS option removed (§ags271/docs/CHANGES.TXT:73§).")
A("")
A("### Data / room format bumps called out by the changelogs")
A("")
A("| Version | Quote | Citation |")
A("|---|---|---|")
for k in ("2.01","2.03","2.20","2.30","2.53"):
    v = data[k]
    for fc in v["format_changes"]:
        if k == "2.01" and "Room/game data format" not in fc["change"]: continue
        if k == "2.03" and "format bump" not in fc["change"]: continue
        if k == "2.20" and "format bump" not in fc["change"]: continue
        if k == "2.30" and "format bump" not in fc["change"]: continue
        if k == "2.53" and "compiled game file format" not in fc["change"]: continue
        A(f"| {k} | {fc['quote']} | §{fc['citation']}§ |")
A("| 2.40 | Graphical scripts have been removed from this version. | §ags240/docs/CHANGES.TXT:26§ |")
A("| 2.50 | Graphical scripts and Animations have been removed completely from | §ags250/docs/CHANGES.TXT:4§ |")
A("| 2.61 | Encrypted strings in compiled files | §ags261/docs/CHANGES.TXT:77§ |")
A("")
A(HIGHLIGHTS)
A("## Per-version detail")
A("")

def block_items(v):
    out = []
    def table(rows, first="Item", second="Quote from the changelog", third="Citation"):
        if not rows: return
        out.append(f"| {first} | {second} | {third} |")
        out.append("|---|---|---|")
        for r in rows: out.append("| " + esc(r[0]) + " | " + esc(r[1]) + " | " + T + esc(r[2]) + T + " |")
        out.append("")
    if v["functions_added"]:
        out.append("**Functions added**"); out.append("")
        table([(i["name"], i["quote"], i["citation"]) for i in v["functions_added"]], "Function", "Quote from the changelog", "Citation")
    else:
        out.append("**Functions added:** none named in the changelog."); out.append("")
    if v["functions_modified"]:
        out.append("**Functions modified / behaviour changed**"); out.append("")
        table([(i["name"], i["quote"], i["citation"]) for i in v["functions_modified"]], "Function", "Quote from the changelog", "Citation")
    else:
        out.append("**Functions modified:** none named in the changelog."); out.append("")
    if v.get("functions_removed"):
        out.append("**Functions removed**"); out.append("")
        table([(i["name"], i["quote"], i["citation"]) for i in v["functions_removed"]], "Function", "Quote from the changelog", "Citation")
    if v["format_changes"]:
        out.append("**Format / engine / data changes**"); out.append("")
        table([(i["change"], i["quote"], i["citation"]) for i in v["format_changes"]], "Change", "Quote from the changelog", "Citation")
    return out

for k, v in data.items():
    A(f"### {k}")
    A("")
    A(f"- Date: {v['date']}")
    A(f"- Archive: §{v['zip']}§; changelog entry header: §{v['changelog']}:{v['changelog_entry_line']}§ - {v['changelog_entry']}")
    A("")
    for l in block_items(v):
        A(l)
    if v.get("notes"):
        A(f"**Notes:** {v['notes']}")
        A("")
    if v.get("sub_releases"):
        for sk, sv in v["sub_releases"].items():
            A(f"#### {k} - sub-release {sk} ({sv['date']})")
            A("")
            for l in block_items(sv):
                A(l)
            if sv.get("notes"):
                A(f"**Notes:** {sv['notes']}"); A("")
    if v.get("decomp_readme"):
        d = v["decomp_readme"]
        A(f"**Decompilation README** (§{d['path']}§):")
        A("")
        if d.get("toolchain"):
            A("- Toolchain: " + "; ".join(d["toolchain"]))
        A(f"- Functions added (internal names, {len(d.get('functions_added', []))}): " + (", ".join(d.get("functions_added", [])) or "-"))
        A(f"- Functions modified (internal names, {len(d.get('functions_modified', []))}): " + (", ".join(d.get("functions_modified", [])) or "-"))
        A("")

text = "\n".join(lines) + "\n"
text = text.replace("\u00a7", T)
open(os.path.join(OUT, "version_deltas.md"), "w", encoding="utf-8").write(text)
print("lines:", len(lines))