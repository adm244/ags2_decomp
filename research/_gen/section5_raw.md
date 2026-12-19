## 5. Version notes — 2.06, 2.07, 2.20, 2.50 (and the 2.4b ground truth)

### 5.1 What version every claim in this pack is verified against

**Rob Blanc 1 is pinned to AGS 2.4b, July 2002** (<<ags-archives/ags240/docs/CHANGES.TXT:3>>). The pin is a tight inference, not a source diff (no 2.4b source exists anywhere in the repo) (<<CLAUDE.md:54–66>>; <<reversing/notes/ags-archives-cross-reference.md:47–101>>):

- **Lower bound (>= 2.4b)**: the binary exports <<IsMusicVoxAvailable>>, added in 2.4b (<<ags-archives/ags240/docs/CHANGES.TXT:4>>).
- **Upper bound (< 2.5)**: three independent confirmed absences all match features 2.5 (September 2002) introduces — <<MYOGG>>/<<MYSTATICOGG>> absent vs "OGG Vorbis support" (<<ags-archives/ags250/docs/CHANGES.TXT:15>>); dialog option capacity 15 vs "15 to 30" (<<ags-archives/ags250/docs/CHANGES.TXT:29>>); <<DCMD_SETGLOBALINT>> absent vs "set-globalint dialog script command" (<<ags-archives/ags250/docs/CHANGES.TXT:40>>).
- **Direct self-report**: <<script_debug>>'s own format string prints <<ACI version 2.40.325>> and <<Compiled on Jul 20 2002 at 18:56:30>> (<<reversing/notes/ags-archives-cross-reference.md:103–130>>); the PE header link date is 2002-07-21 (<<CLAUDE.md:23–28>>).

### 5.2 The dating tool the repo uses (and that a rebuild should use the same way)

<<ags-archives/>> holds official AGS release archives 2.00 through 3.30+ (one folder per version, e.g. <<ags206>>, <<ags250>>). Through ~2.7x these are **docs-only** — no source. Two files matter (<<reversing/notes/ags-archives-cross-reference.md:5–45>>):

- <<CHANGES.TXT>> (<<DOCS/CHANGES.TXT>> for the old all-caps folders): a CUMULATIVE history, this version's entry at the top plus every earlier one. <<ags240/docs/CHANGES.TXT>> (1107 lines) is the complete history through July 2002.
- <<TECHINFO.TXT>>: exact byte layouts for the <<.CHA>> character file (matching <<CharacterInfo>>; unchanged byte-for-byte from <<ags207>> through <<ags256>>) and from 2.61 the <<.DLG>> dialog file (matching <<DialogTopic>>); also states the script compiler in use (§5.4).

Rule of thumb from the notes: before assuming a "confirmed absent" fact needs new disassembly work, grep <<ags-archives/*/docs/CHANGES.TXT>> — the changelog usually says which version added/removed it (<<CLAUDE.md:47–52>>, <<reversing/notes/ags-archives-cross-reference.md:37–45>>).

### 5.3 The four target versions in their own changelogs

All entries below are quoted from the cumulative <<CHANGES.TXT>> of the earliest archive that contains them; line numbers are in that file.

#### 2.06 (March 2000) — <<ags-archives/ags206/DOCS/CHANGES.TXT:7>>
- Text script functions added: <<AreCharObjColliding>>, <<Wait>>, <<DisableInterface>>, <<EnableInterface>>, <<SetBackgroundFrame>>, <<SetGlobalInt>>, <<GetGlobalInt>> (lines 17–19).
- Character editor capacity raised "up to 50 instead of 15 characters" (line 13) — note 2.4b still caps characters at 50; 2.5 raised it to 150.
- New "Enters screen after fade-in" event (line 15); WAV background music (line 23); option for instant room change (line 19); 320x240 / 640x480 letterbox option (line 22).
- 2.06 SR-1 (line 3): JASC (Paint Shop Pro) palette import; roomedit crash over 80 files fixed.
- **Script engine**: still the **SeeR** compiler (<<ags206/DOCS/ags.txt>> — same SeeR 0.92a text as ags200–2.03; later 2.04–2.15 docs say SeeR 0.94a, <<ags-archives/ags207/DOCS/techinfo.txt:49–50>>). 2.06's script bytecode is NOT the SCOM/SCMD VM of §3.

#### 2.07 (April 2000) — <<ags-archives/ags207/DOCS/CHANGES.TXT:35>>
- **"Completely re-written interface system — now called the GUI system instead"** (line 36): the GUI system is born here. Anything before 2.07 has the old icon-bar interface (the 2.4b binary still carries the old <<InterfaceElement>> / <<iface[10]>> data but its GUI code runs the newer system — see §2).
- Text script functions added: <<GetCurrentMusic>>, <<SetMusicRepeat>>, <<SetMusicVolume>>, <<MoveCharacterDirect>>, <<ChangeCharacterView>>, <<PauseGame>>, <<UnPauseGame>>, <<LoseInventory>>, <<SetLabelText>>, <<FileWriteInt>>, <<FileReadInt>> (lines 39–41); S3M music support (line 53); <<techinfo.txt>> first appears (line 56).
- 2.07 SR-1 (line 21): <<ShakeScreen>>, <<SetMusicMasterVolume>>, <<SetSoundVolume>>, <<RemoveWalkableArea>>, <<RestoreWalkableArea>> (lines 22–23). SR-2 (line 12): <<unhandled_event>> text script event (line 13). SR-3/SR-4 (lines 3–10): bug fixes.
- **The .CHA format document** in <<ags207/DOCS/techinfo.txt>> (dated 13 April 2000, section 1.2) is the same <<CharacterInfo>> block that 2.4b's own <<TECHINFO.TXT>> documents — it pre-dates the 2011 source by a decade and cross-validates the 2.4b <<CharacterInfo>> offsets (<<reversing/notes/ags-archives-cross-reference.md:132–186>>).
- **Script engine**: SeeR 0.94a (<<ags-archives/ags207/DOCS/techinfo.txt:49>>). Do not apply §3's SCMD/SCOM evidence to 2.07.

#### 2.20 (April 2001) — <<ags-archives/ags220/DOCS/CHANGES.TXT:3>>
(Changelog entry says "VERSION 2.2".)
- **"Completely re-written text script compiler and interpreter"** (lines 7–8) — this is the SCOM/CSCOMP rewrite. <<ags220/DOCS/TECHINFO.TXT:49>>: "the compiler used is CSCOMP v0.73, which I wrote myself". 2.20 is the **earliest version** the SCOM container and SCMD_* VM of §3 can plausibly describe; the binary's own compiled-script version bound is 81 and its docs say CSCOMP v0.79, so a 2.20 rebuild must not assume identical constants (v0.73, and likely a lower SCOM version).
- "Major under-the-hood changes... upgrade all your room files" (lines 5–6) — the 2.2 room format break. Room formats before 2.20 are a different family; 2.20–2.4b are adjacent.
- Script functions added: <<DisplaySpeechBackground>>, <<IsMusicPlaying>>, <<IsObjectAnimating>>, <<MergeObject>>, <<SetCharacterTransparency>>, <<SetInvItemPic>>, <<SetScreenTransition>>, <<UpdatePalette>>; removed <<SetPalette>>/<<GetPalette>> (lines 10–12).
- Sprite limit 1900 → 5000 (line 17); "Dissolve" screen transition (line 13); overlays restored on loading a save (line 18); GUI non-clickable option for transparent overlay GUIs (line 19); <<unhandled_event>> type 4 (line 20); GUI button limit raised to 80 (line 27); split resource files (line 9); <<GetObjectAt>> hit-testing correction (lines 14–16).
- Still missing everything 2.3–2.5 added (see §5.5).

#### 2.50 (September 2002) — <<ags-archives/ags250/docs/CHANGES.TXT:3>>
- **"Graphical scripts and Animations have been removed completely from this version — the engine can no longer run old rooms that used them"** (lines 4–6). This is the large structural break: everything the 2.4b binary still has for <<EventBlock>>-driven <<whataction[]>>/<<AnimationStruct>>/<<FullAnimation>>, <<run_animation>>, and the whole graph-script VM (§3.6) is **gone** at 2.50. (The editor dropped graphical scripts at 2.4 — <<ags-archives/ags240/docs/CHANGES.TXT:26>> — while the 2.4b runtime kept them; the 2.5 changelog wording at 2.4 says "Rooms with graphical scripts will continue to work until you modify the room".)
- Added OGG Vorbis (line 15), plus <<DisplayMessageAtY>>, <<FileIsEOF>>, <<GetMessageText>>, <<GetTranslationName>>, <<GetWalkableAreaAt>>, <<ListBoxSetTopItem>>, <<PlayMP3File>>, <<RawPrintMessageWrapped>>, <<RunInventoryInteraction>>, <<SetFrameSound>> (lines 16–19); view-frame sound option (line 24) — the <<MYOGG>>/<<MYSTATICOGG>> types are 2.5+; 2.4b has MYMIDI/MYWAVE/MYMP3/MYSTATICMP3 only (<<reversing/notes/struct-layout-drift.md:7244–7368>>).
- Limits raised: characters 50 → 150 (line 27); frames per loop → 20 and loops per view → 16 (line 28); dialog options 15 → 30 (line 29); inventory items 99 → 300 (line 30); GUI button/label limit 80 → 150 (line 31).
- <<set-globalint>> dialog script command (line 40) — DCMD_SETGLOBALINT(13) is absent in 2.4b (§3.5).
- <<IsVoxAvailable>> renamed <<IsSpeechVoxAvailable>> (line 45); "player" alias in dialog scripts; animating backgrounds each get their own palette (line 34); mouse wheel/middle button; and more.
- **So 2.50 shares the SCOM/SCMD VM and the modern .CHA/.DLG shapes with 2.4b, but none of the legacy graphical-script data structures.**

### 5.4 Feature/limit anchors confirmed in the 2.4b binary and dated by the changelogs

| item | 2.4b value (verified in binary) | 2011 reference | changelog date of the change | source |
|---|---|---|---|---|
| dialog options per topic | 15 x 70 chars (<<DialogTopic.optionnames[15][0x46]>>, <<optionflags[15]>>) | 30 x 150 | 2.5 raised 15→30 | <<struct-layout-drift.md:1325–1456>>; <<ags-archives/ags250/docs/CHANGES.TXT:29>> |
| global ints | <<globalscriptvars[300]>> | <<MAXGSVALUES=500>> | 2.22 "Upped GlobalInts to 300" | <<ags-archives/ags222/DOCS/CHANGES.TXT:25>>; <<reversing/notes/ags-archives-cross-reference.md:235–242>> |
| characters | 50-capacity (<<numcharacters>>, chars array) | — | 2.06 "up to 50", 2.5 →150 | <<ags-archives/ags206/DOCS/CHANGES.TXT:13>>; <<ags-archives/ags250/docs/CHANGES.TXT:27>> |
| hotspots | 20 (hotspot 0 reserved) | — | 2.3 "Upped limit to 19 hotspots" | <<ags-archives/ags230/DOCS/CHANGES.TXT:51>>; <<reversing/notes/ags-archives-cross-reference.md:243–252>> |
| views / frames | <<ViewStruct272>>: 8 loops x 10 frames (stride 0x8D4) | 16 loops x 20 frames | 2.5 "to 20 ... to 16" (before: 10 / 8) | §2; <<ags-archives/ags250/docs/CHANGES.TXT:28>> |
| sprite slots | <<spriteflags[6000]>> | 30000 | 2.4 "Increase limit to 6000 sprite slots, 300 views" | <<ags-archives/ags240/docs/CHANGES.TXT:45>>; <<reversing/notes/ags-archives-cross-reference.md:80–83>> |
| views | 300 | — | 2.4 same line | <<ags-archives/ags240/docs/CHANGES.TXT:45>> |
| inventory items | 99/100 (<<inv[100]>>, <<numinvitems>>) | <<MAX_INV=301>> | 2.5 99→300 | <<ags-archives/ags250/docs/CHANGES.TXT:30>>; <<reversing/notes/struct-layout-drift.md:12–15>> |
| GUI buttons / labels | fixed arrays (matches evidence: 81-element <<guibuts>>/<<guilabels>> pools) | dynamic arrays | 2.2→80, 2.5→150 | <<ags-archives/ags220/DOCS/CHANGES.TXT:27>>; <<ags-archives/ags250/docs/CHANGES.TXT:31>>; matches.json <<guibuts>>/<<guilabels>> entries |
| global script vars | 300 | 500 | 2.22 | as above |
| text script functions | 2.4b set: includes <<IsMusicVoxAvailable>> (2.4b), <<GetTranslation>> etc. (2.4) | 3.2.1 set | see §5.3 | <<ags-archives/ags240/docs/CHANGES.TXT:3–4, 39–45>> |
| script file format | SCOM, version <= 0x51 (81) | <<SCOM_VERSION 89>> | 2011 only | §3.2 |
| script compiler | CSCOMP v0.79 (docs) | CSCOMP v0.89-era | 2.3–2.62 = v0.79; 2.2–2.22 = v0.73 | <<ags-archives/ags240/docs/TECHINFO.TXT:49>>; <<ags-archives/ags220/DOCS/TECHINFO.TXT:49>> |
| rooms: regions | absent (walkable-area light arrays instead) | regions present | 2.55 "Added 'regions'..." | <<reversing/notes/struct-layout-drift.md:15999–16030>>; <<ags-archives/ags255/docs/CHANGES.TXT>> |
| rooms: v15+ format | engine never compiled room-format v15+ | — | — | <<reversing/notes/struct-layout-drift.md:6153>> (section heading "this build's engine never compiled room-format v15+ at all") |

Points marked in the table as from a section heading are the notes-own claims; the <<RoomStruct>> field table in §2.2 is the detailed record.

### 5.5 What a 2.06 / 2.07 / 2.20 / 2.50 reconstruction would inherit or lose

- **2.06 and 2.07**: pre-GUI (2.06) and earliest-GUI (2.07) eras, and pre-CSCOMP. The script VM evidence in §3 does NOT apply. The 2.06 doc set still carries the 2.00-era SeeR 0.92a compiler line; 2.04+ says SeeR 0.94a. The 2.07 GUI-system rewrite means any GUI reconstruction for 2.06 must use the old interface model, while 2.07 already has <<GUIMain>>/<<GUIObject>>/<<GUIButton>> etc. in a very early form (the 2.4b structs in §2 are the earliest verified concrete layouts; treating them as 2.07 layouts is a hypothesis, not a verified fact).
- **2.20**: the first CSCOMP/SCOM release (v0.73), with the 2.2 room-format break. The SCOM container, SCMD_* opcodes 1–38, and <<ccScript>>/<<ccInstance>> shapes are likely close to 2.4b but the script file version and many limits (sprite limit 5000, no 2.3/2.4 script functions, 15 dialog options, 8x10 views, 99 inventory) follow the pre-2.3 baseline, not the 2.4b table in §5.4.
- **2.50**: same SCOM/CSMD VM generation as 2.4b (the 2.5 changelog modifies behaviour/limits, not the opcode set), but **graphical scripts and animations are removed**, OGG types exist, and all the raised limits in §5.3 apply. The 2.4b <<EventBlock>>/<<AnimationStruct>>/<<FullAnimation>>/<<run_animation>>/graph-script evidence in §2–§3 is of no use for 2.50 (or for 2011).

### 5.6 Uncertainty preserved

- The 2.4b pin is "an extremely tightly-bounded inference", in the notes' own words — not a certainty; no 2.4b source exists in the repo to diff against (<<reversing/notes/ags-archives-cross-reference.md:93–101>>). The self-reported ACI string (2.40.325) is printed by the engine itself, which upgrades it but does not prove the source tree used for the reference.
- 2.4 vs 2.4a vs 2.4b: only <<IsMusicVoxAvailable>> is specifically dated to 2.4b; the 2.4 entry's other additions (GetTranslation, PlayAmbientSound, StopAmbientSound, SetMouseBounds, StartCutscene/EndCutscene, 6000 sprites/300 views) are consistent with, not specific to, 2.4b (<<reversing/notes/ags-archives-cross-reference.md:73–91>>).
- The upper bound rests on three absences, each independently exhaustive (see §5.1); the notes call it established, but it is a negative proof.
- "<<2.5" pin was used to reject 2.51 features (e.g. sprite mirroring) — quoted as a dating argument in <<reversing/notes/struct-layout-drift.md:15963–15970>>.
- The 2.06/2.07/2.20/2.50 entries in §5.3 are the changelog's wording; the release *dates* are from the version headers themselves. Fractions like "SR-1"/"SR-2" are the changelog's own sub-release labels.

