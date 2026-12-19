# AGS 2.50 (DOS COFF) — source delta from 2.06

Target image: /workspace/unpacked/ags-25/acdos.coff
  md5 9b987994d150919990fe022f08ed6f65 (identical to /workspace/ags2_decomp/ags250/orig/ac.coff)
  sections: .text vma 0x1120 size 1282272; .data vma 0x13A200 size 762368; .bss vma 0x1F4400
Baseline image: /workspace/unpacked/ags-206/ac.coff
References used for NAMES and semantics only (offsets always from the 2.50 binary):
  2.4b port   /workspace/ref/re-notes/src/engine/include/ags/{gamestate,gamesetup}.h  (sizeof GameState 0x964, GameSetupStructBase 0xBF84)
  3.2.1 src   /workspace/ref/ags-legacy/Engine/ac.cpp
  changelog   /workspace/ref/re-notes/ags-archives/ags250/docs/CHANGES.TXT
Companion artefacts in this directory:
  dis25.txt              full objdump -d of 2.50 (404647 lines)
  new_exports_disasm.txt annotated CFG disassembly of ALL 172 new exports (this file's section 3.4 is a priority subset of it)
  offset_sites.txt       all 451 absolute play-offset access sites found by linear scan (74 distinct offsets)
  exp250_scan.txt / exp206_scan.txt   export registration clusters, decoded
  new_exports.tsv        the 249 registrations in order, with NEW/same status
  annotate.py, dumpfn2.py, batch2.py, show.py  scanners used to produce the above

Conventions: "play" = the GameState global; "game" = the GameSetupStruct global.
Every address is a COFF virtual address. Annotations in the disassembly blocks are
   ; play+0xNNNN   = absolute operand resolves inside GameState
   ; game+0xNNNN   = resolves inside GameSetupStruct (game.options[N] when in the options block)
   ; str='...'     = the pushed operand is a NUL-terminated ASCII literal (verbatim)
"quit(...)" below always means call 0x1d6d8 (the engine's fatal-error/quit helper); the string
argument is read verbatim from the image.

---

## 1. play base address and sizeof(GameState)

### 1.1 play = 0x18D820  (PROVEN)

Method as prescribed: find the string "gs_globals" in .data, find the code that pushes the
string's address together with the global's address as the two arguments of
scAdd_External_Symbol (2.50 scAdd_External_Symbol = 0x45180).

The 2.50 export registration cluster (0x34FC7..0x36137, 249 calls, entry shape
"push fn ; push name ; call 0x45180 ; add esp,8") ends with:

    0x360dd  push fn=0x18d820 ; str=0x34f90 "game"        ; call 0x45180
    0x360ef  push fn=0x18d834 ; str=0x34f95 "gs_globals"  ; call 0x45180
    0x36101  push fn=0x18ea10 ; str=0x34fa0 "mouse"
    0x36113  push fn=0x18e5a4 ; str=0x34fa6 "palette"
    0x36125  push fn=0x19ea18 ; str=0x34fae "system"
    0x36137  push fn=0x18e55c ; str=0x34fb5 "savegameindex"

In the 2.06 baseline the same two entries exist (0x18723 "game" -> 0xc24e8, 0x18735
"gs_globals" -> 0xc24fc), i.e. the s_name "gs_globals" is exported as the *address* of
GameState.globalvars[0] and "game" as the *address of the struct itself*.

    0x18d834 - 0x14 = 0x18D820        (globalvars[50] starts at GameState+0x14)

Independent cross-checks (all inside the 2.50 GameState initialiser at 0x3b5xx, which writes
the literals; each one lands on the field 2.06 has at the same offset):

    0x3b551  mov ds:0x18d820,0            -> score                        (+0x00)
    0x3b55b  mov ds:0x18d918,7            -> sierra_inv_color             (+0xF8)
    0x3b565  mov ds:0x18d91c,5            -> talkanim_speed               (+0xFC)
    0x3b56f  mov ds:0x18d920,0x28         -> inv_item_wid                 (+0x100)
    0x3b579  mov ds:0x18d924,0x16         -> inv_item_hit                 (+0x104)
    0x3b583  mov ds:0x18d8fc,-1           -> swap_portrait_lastchar       (+0xC9C)
    0x3b58d  mov ds:0x18d828,0            -> disabled_user_interface      (+0x08)
    0x3b597  mov ds:0x18d82c,-1           -> gscript_timer                (+0x0C)
    0x3b5a1  mov ebx,ds:0x1765cc          -> game.options[0] (OPT_DEBUGMODE)
    0x3b5b3  mov ds:0x18d830,eax          -> debug_mode                   (+0x10)
    0x3b5d6  mov ds:0x18d914,0xf          -> text_speed                   (+0xF4)
    0x3b6df  mov eax,ds:0x176c68          -> game.totalscore, then -> play+0x118 (totalscore)

Also, SetSkipSpeech (0x2244c) writes 0x18e44c = play+0xC2C, and play+0xC2C is compared
against 1/2/3 by the speech-skip code at 0x15ac1/0x15c0d/0x19173, which fixes the base
a third time.

### 1.2 sizeof(GameState) = 0xD84  (PROVEN)

The save/restore pair, in its stable AGS idiom:

  save (inside the function containing 0x311b0):
    0x311ae  push 0x1
    0x311b0  push 0xd84           ; size  (literal)
    0x311b5  push 0x18d820        ; &play
    0x311ba  call 0x127680        ; fwrite
  restore:
    0x31f0b  (same 3 pushes: 0xd84 / 0x18d820)
    0x31f15  call 0x1273a0        ; fread

Only those two functions in the whole image push 0x18d820 (0x311b5, 0x31f10, plus the export
registration 0x360dd). 2.06's analogue writes only 0x364 bytes
(0x15d12 / 0x165c2: push 0x364 ; push 0xc24e8) — i.e. 2.06 persisted play only through
inv_order[100]; 2.50 persists the whole 0xD84.

Sum check: the field map in section 2 adds up to 0xD84 exactly, ending with
playmp3file_name[25] at 0xD68 (+0x19 = 0xD81, 3 bytes pad).

---

## 2. GameState (play) — 2.50 offset map and diff vs 2.06

Names: 2.4b names (gamestate.h) where the field exists there; the 2.50 binary supplies the
offsets. "ev." = the evidence site/idiom that fixes the offset. Every field marked (inf.)
is an inference: the offset is proven, the *name/semantics* is carried over from the 2.4b or
3.2.1 reference. Sizes follow from the next field's offset; where two neighbours are both
ints the size is 4 by construction of the surrounding code.

    off    size  name                             ev.
    0x000  4     score                            init 0 @0x3b551; export "game" points here
    0x004  4     usedmode                         cursor-mode store (inf.)
    0x008  4     disabled_user_interface          init 0 @0x3b58d; ++/-- nesting counter
    0x00C  4     gscript_timer                    init -1 @0x3b597
    0x010  4     debug_mode                       = game.options[0] @0x3b5a1..0x3b5b3; forced 1 by @0x3b547
    0x014  200   globalvars[50]                   export "gs_globals" = 0x18d834
    0x0DC  4     messagetime                      (inf.)
    0x0E0  4     usedinv                          (inf.)
    0x0E4  4     inv_top                          (inf.)
    0x0E8  4     inv_numdisp                      SetInvDimensions 0x340d3 writes 0
    0x0EC  4     inv_numorder                     (inf.)
    0x0F0  4     inv_numinline                    (inf.)
    0x0F4  4     text_speed                       init 15 @0x3b5d6
    0x0F8  4     sierra_inv_color                 init 7 @0x3b55b
    0x0FC  4     talkanim_speed                   init 5 @0x3b565; used as (cx<<8)|3 colour
    0x100  4     inv_item_wid                     init 0x28 @0x3b56f; SetInvDimensions 0x340c6
    0x104  4     inv_item_hit                     init 0x16 @0x3b579; SetInvDimensions 0x340ce
    0x108  4     speech_text_shadow               init 16
    0x10C  4     swap_portrait_side               (0 -> 2 swap) (inf.)
    0x110  4     speech_textwindow_gui            from game.options[5]; -1 when 0
    0x114  4     follow_change_room_timer         init 150
    0x118  4     totalscore                       copy of game.totalscore 0x176c68 @0x3b6df
    0x11C  4     skip_display                     init 3
    0x120  4     no_multiloop_repeat              (inf.)
    0x124  4     roomscript_finished              (inf.)
    0x128  4     used_inv_on                      (inf.)
    0x12C  4     no_textbg_when_voice             (inf.)
    0x130  4     max_dialogoption_width           init 0xB4
    0x134  4     no_hicolor_fadein                (inf.)
    0x138  4     bgspeech_game_speed              (inf., NEW vs 2.06)
    0x13C  4     bgspeech_stay_on_display         (inf., NEW vs 2.06)
    0x140  4     unfactor_speech_from_textlength  read by GetTranslation 0xd20b ('&' prefix path)
    0x144  4     mp3_loop_before_end              init 0x46 (70)
    0x148  4     in_cutscene                      StartCutscene 0x34170 stores the 1..5 argument
    0x14C  4     fast_forward                     EndCutscene 0x341b4 returns+clears it; ShakeScreen 0x2b91e aborts if set
    0x150  4     bg_frame                         (inf. from 2.4b +0x140 + the +0x10 shift)
    0x154  4     bg_anim_delay                    (inf.)
    0x158  2     wait_counter                     (inf.)
    0x15A  2     mboundx1                         SetMouseBounds 0xfbe4 writes the 4 shorts
    0x15C  2     mboundx2                         "
    0x15E  2     mboundy1                         "
    0x160  2     mboundy2                         "
    0x162  2     (alignment pad)
    0x164  4     fade_effect                      SetScreenTransition 0x2240c (0..2); init from game.options[19]
    0x168  4     bg_frame_locked                  SetBackgroundFrame 0x2d874 writes
    0x16C  1200  globalscriptvars[300]           SetGlobalInt 0x22315 / GetGlobalInt 0x22379 bound the
                                             index to 0x12B (299) and address play+0x16C+i*4
    0x61C  4     cur_music_number                 GetCurrentMusic 0x283c7; PlayMP3File writes 1000
    0x620  4     music_repeat                     SetMusicRepeat 0x283de
    0x624  600   play_invorder[300] (shorts)      update_invorder 0x199e0 family; 300 shorts (MAX_INV=300)
    0x87C  2     (alignment pad)
    0x87E  300   char_width[150] (shorts)         written by the dense char loop at 0x1b3c4+
    0x9AA  300   char_height[150] (shorts)        "
    0xAD6  300   char_zoom[150] (shorts)          "
    0xC02  2     (alignment pad)
    0xC04  4     music_master_volume              SetMusicMasterVolume 0x2830d = newvol+60; init 0xA0
    0xC08  16    walkable_areas_on[16] (chars)    memset 0x10 at 0x18e... ; Remove/ RestoreWalkableArea
    0xC18  2     screen_flipped                   (inf.)
    0xC1A  2     offsets_locked                   (inf.)
    0xC1C  4     entered_at_x                     0x12bc2: copy of chars[i]+0x14
    0xC20  4     entered_at_y                     0x12be6: copy of chars[i]+0x18
    0xC24  4     entered_edge                     (inf.)
    0xC28  4     want_speech                      SetVoiceMode 0x20d1f/0x20d30 (negative = unavailable)
    0xC2C  4     cant_skip_speech                 SetSkipSpeech 0x22470; compared to 1/2/3 @0x15ac1,0x15c0d,0x19173
    0xC30  4     stop_dialog_at_end               (inf.)
    0xC34  84    script_timers[21] (ints)         SetTimer 0x2e551 / IsTimerExpired 0x2e5b2 (index 1..20)
    0xC88  4     sound_volume                     SetSoundVolume 0x28382; init 255
    0xC8C  4     speech_volume                    SetSpeechVolume 0x20b72; init 255
    0xC90  4     normal_font                      SetNormalFont 0x20c20; init 0
    0xC94  4     speech_font                      SetSpeechFont 0x20bcc; init 1
    0xC98  1     key_skip_wait                    Wait/WaitKey/WaitMouseKey set 1/3
    0xC99  3     (alignment pad)
    0xC9C  4     swap_portrait_lastchar           init -1 @0x3b583
    0xCA0  4     seperate_music_lib               (inf.)
    0xCA4  4     in_conversation                  (inf.)
    0xCA8  4     screen_tint                      TintScreen 0xd75f (-1 = none)
    0xCAC  4     num_parsed_words                 ParseText 0x29174 (arg to parse_sentence)
    0xCB0  30    parsed_words[15] (shorts)        ParseText 0x2916f
    0xCCE  100   bad_parsed_word[100]             SaidUnknownWord 0x28d99 copies here (strcpy)
    0xD32  2     (alignment pad)
    0xD34  4     raw_color                        RawSetColor
    0xD38  4     raw_modified                     save code 0x3148c: if nonzero, the raw screen is written
    0xD3C  40    filenumbers[20] (shorts)         export "savegameindex" = 0x18e55c = play+0xD3C
    0xD64  4     room_changes                     incremented per room change @0xfed6
    0xD68  25    playmp3file_name[25]             PlayMP3File 0x28495 strcpy; bounds-checked <= 0x18 + NUL
    0xD81  3     (alignment pad)
    -----  total 0xD84  (matches the fwrite/fread literal) -----

### 2.1 Field-by-field diff 2.06 -> 2.50

Identical (offset, size, meaning), 0x00..0xF4:
  score, usedmode, disabled_user_interface, gscript_timer, debug_mode, globalvars[50],
  messagetime, usedinv, inv_top, inv_numdisp, inv_numorder, inv_numinline, text_speed.

NEW fields inserted between text_speed and what 2.06 called bg_frame (17 ints = 0x44 bytes):
  0x0F8 sierra_inv_color 0x0FC talkanim_speed 0x100 inv_item_wid 0x104 inv_item_hit
  0x108 speech_text_shadow 0x10C swap_portrait_side 0x110 speech_textwindow_gui
  0x114 follow_change_room_timer 0x118 totalscore 0x11C skip_display 0x120 no_multiloop_repeat
  0x124 roomscript_finished 0x128 used_inv_on 0x12C no_textbg_when_voice
  0x130 max_dialogoption_width 0x134 no_hicolor_fadein
  0x138 bgspeech_game_speed 0x13C bgspeech_stay_on_display
  0x140 unfactor_speech_from_textlength 0x144 mp3_loop_before_end 0x148 in_cutscene 0x14C fast_forward
  (0x138..0x14C = 21 ints, and 0x0F8..0x134 = 16 ints: 37 ints = 0x94 bytes in total)

MOVED (2.06 -> 2.50):
  bg_frame           0x0F8 -> 0x150
  bg_anim_delay      0x0FC -> 0x154
  wait_counter       0x100 -> 0x158  (still a short; 2.06 had it as a dword in the saved block)
  no_fade            0x104 -> became play.fade_effect 0x164 (same role, renamed, range 0..2)
  bg_frame_locked    0x108 -> 0x168
  globalscriptvars   0x10C -> 0x16C AND grew 100 -> 300 ints (0x190 -> 0x4B0). PROVEN both ways:
                     2.06 GetGlobalInt 0x13e01 bounds the index with cmp [ebp+8],0x63 (99) and reads
                     play+0x10C; 2.50 GetGlobalInt 0x22379 bounds it with 0x12B (299) and reads
                     play+0x16C. CHANGES.TXT: Upped GlobalInts to 300.
  inv_order[100]     0x29C -> became play.play_invorder[300] at 0x624 AND grew to MAX_INV=300

GROWN capacities:
  MAX_INV             100 -> 300     play_invorder[300] (0x624..0x87C); CHANGES.TXT: Increased
                                     maximum inventory items from 99 to 300.
  MAX_CHARACTERS      50  -> 150     char_width/char_height/char_zoom[150] each 0x12C = 300 bytes
                                     (0x87E/0x9AA/0xAD6, adjacent, exact); CHANGES.TXT: Increased
                                     maximum characters in a game from 50 to 150.
  globalscriptvars    100 -> 300

NEW in the tail (after 3.2.1's layout the 2.4b notes left "unexplored": 0x8B0..0x8D2):
  num_parsed_words + parsed_words[15]  (2.50 packs the parser state into that hole)
  raw_modified (int, new: "save games now save Raw functions")
  room_changes (int)
  playmp3file_name[25]

sizeof: 2.06 persists 0x364 bytes of play; 2.50 persists 0xD84. Because 2.06's own struct
tail is not exercised by its save code, the 2.06 sizeof is UNRESOLVED here (2.4b's proven
value is 0x964; 2.50's is 0xD84).
---

## 3. Script export table: 2.50 registration order, diff vs 2.06, new exports

### 3.0 How the table was derived

scAdd_External_Symbol in 2.50 is 0x45180. Every export registration compiles to the same
5-instruction shape:

    push <fn_addr>
    push <name_string_addr>
    call 0x45180
    add  esp,8

so a byte-pattern scan ("68 fn 68 name e8 rel32" where rel32 targets 0x45180) over .text
recovers the registration order exactly (script order does not matter for binding, but the
*order of calls* is the order in the source's scAdd_External_Symbol block, which is what the
2.06 solver used). The main 2.50 cluster is 0x34FC7..0x36137 with 249 entries; the pattern
also hits later, unrelated scAdd clusters (the QuestGen built-ins at 0x42103/0x42115/
0x42127/0x42139 and 2.06's own editor-side sc* registrations at 0x6e31f..) which are NOT part
of the script export list and are excluded.

  2.06: 84 entries, 0x18183..0x18759   (scAdd 0x6f4e4)
  2.50: 249 entries, 0x34FC7..0x36137  (scAdd 0x45180)

### 3.1 The 249 registrations in order

Legend: NEW = not present in the 2.06 export table; same = present in 2.06 (the 2.50
address is the new implementation); * = also a data symbol, not code.

    #    name                          fn        status
    0    AddInventory                  0x25e90    same
    1    AnimateCharacter              0x23bd0    NEW
    2    AnimateObject                 0x23ee0    same
    3    AreCharactersColliding        0x24eb8    NEW
    4    AreCharObjColliding           0x24820    same
    5    AreObjectsColliding           0x244cc    same
    6    CallRoomScript                0x2b584    NEW
    7    CDAudio                       0x2e354    same
    8    ChangeCharacterView           0x2cc90    NEW
    9    ChangeCursorGraphic           0x14084    NEW
    10   ChangeCursorHotspot           0x1411c    NEW
    11   CreateGraphicOverlay          0x20314    NEW
    12   CreateTextOverlay             0x20408    NEW
    13   CyclePalette                  0x2b9f0    same
    14   Debug                         0x2da24    same
    15   DisableCursorMode             0x14514    same
    16   DisableHotspot                0x27d60    NEW
    17   DisableInterface              0x2b15c    same
    18   Display                       0x22584    same
    19   DisplayAt                     0x20738    same
    20   DisplayAtY                    0x224d4    NEW
    21   DisplayMessage                0x22cfc    same
    22   DisplayMessageAtY             0x22b84    NEW
    23   DisplaySpeech                 0x225fc    same
    24   DisplaySpeechAt               0x22270    NEW
    25   DisplaySpeechBackground       0x2068c    NEW
    26   EnableCursorMode              0x143b0    same
    27   EnableHotspot                 0x27dc8    NEW
    28   EnableInterface               0x2b17c    same
    29   EndCutscene                   0x34198    NEW
    30   FaceCharacter                 0x2d464    same
    31   FaceLocation                  0x2d130    same
    32   FadeIn                        0x2ba64    same
    33   FadeOut                       0xea9c     same
    34   FileClose                     0x29440    same
    35   FileIsEOF                     0x29628    NEW
    36   FileOpen                      0x292ec    same
    37   FileRead                      0x29580    same
    38   FileReadInt                   0x29730    NEW
    39   FileReadRawChar               0x297a8    NEW
    40   FileReadRawInt                0x29800    NEW
    41   FileWrite                     0x29488    same
    42   FileWriteInt                  0x296c4    NEW
    43   FileWriteRawLine              0x294f4    NEW
    44   FlipScreen                    0x27ea8    NEW
    45   FollowCharacter               0x28a10    NEW
    46   FollowCharacterEx             0x2896c    NEW
    47   GetBackgroundFrame            0x2d8d4    NEW
    48   GetCharacterAt                0x26ea4    NEW
    49   GetCurrentMusic               0x283c4    NEW
    50   GetCursorMode                 0x2bad4    same
    51   GetGameSpeed                  0x2b5f0    NEW
    52   GetGlobalInt                  0x22370    same
    53   GetGUIAt                      0x261d8    NEW
    54   GetGUIObjectAt                0x26394    NEW
    55   GetHotspotAt                  0x2bb2c    NEW
    56   GetInvName                    0x2c20c    same
    57   GetLocationName               0x2bd44    same
    58   GetLocationType               0x2bc44    NEW
    59   GetMessageText                0x22acc    NEW
    60   GetMIDIPosition               0x2811c    NEW
    61   GetMP3PosMillis               0x280a8    NEW
    62   GetObjectAt                   0x2668c    NEW
    63   GetObjectGraphic              0x2445c    NEW
    64   GetObjectX                    0x270a0    NEW
    65   GetObjectY                    0x27104    NEW
    66   GetPlayerCharacter            0x2c6a0    same
    67   GetSaveSlotDescription        0xd9b0     NEW
    68   GetSliderValue                0x2ade8    NEW
    69   GetTextBoxText                0x29db8    NEW
    70   GetTime                       0x252c0    NEW
    71   GetTranslation                0xd1ec     NEW
    72   GetTranslationName            0xd2fc     NEW
    73   GetViewportX                  0x2d7b8    NEW
    74   GetViewportY                  0x2d7dc    NEW
    75   GetWalkableAreaAt             0x2bbac    NEW
    76   GiveScore                     0x2bae8    same
    77   InputBox                      0x28ca8    NEW
    78   InterfaceOff                  0x29998    same
    79   InterfaceOn                   0x2986c    same
    80   InventoryScreen               0x340ac    same
    81   IsButtonDown                  0x14b98    NEW
    82   IsGamePaused                  0x14b4c    same
    83   IsGUIOn                       0x264b8    NEW
    84   IsInterfaceEnabled            0x2b1ac    NEW
    85   IsKeyPressed                  0x14de0    NEW
    86   IsMusicPlaying                0x27fa0    NEW
    87   IsMusicVoxAvailable           0x20d64    NEW
    88   IsObjectAnimating             0x2716c    NEW
    89   IsObjectMoving                0x271dc    NEW
    90   IsSoundPlaying                0x16a40    NEW
    91   IsTimerExpired                0x2e580    NEW
    92   IsTranslationAvailable        0xd28c     NEW
    93   IsVoxAvailable                0x20d48    NEW
    94   ListBoxAdd                    0x2a258    NEW
    95   ListBoxClear                  0x2a1fc    NEW
    96   ListBoxDirList                0x2a824    NEW
    97   ListBoxGetItemText            0x2a34c    NEW
    98   ListBoxGetNumItems            0x2a2f4    NEW
    99   ListBoxGetSelected            0x2a298    NEW
    100  ListBoxSaveGameList           0x2a4b0    NEW
    101  ListBoxSetSelected            0x2a3c4    NEW
    102  ListBoxSetTopItem             0x2a434    NEW
    103  LoseInventory                 0x25f78    NEW
    104  MergeObject                   0x2418c    NEW
    105  MoveCharacter                 0x2c284    same
    106  MoveCharacterBlocking         0x2d6a4    NEW
    107  MoveCharacterDirect           0x2c2a4    NEW
    108  MoveCharacterPath             0x2c4e8    NEW
    109  MoveCharacterStraight         0x2c338    NEW
    110  MoveCharacterToHotspot        0x2d5c4    same
    111  MoveCharacterToObject         0x2d528    same
    112  MoveObject                    0x2c660    same
    113  MoveObjectDirect              0x2c680    NEW
    114  MoveOverlay                   0x2060c    NEW
    115  MoveToWalkableArea            0xfac8     NEW
    116  NewRoom                       0x2b230    same
    117  NewRoomEx                     0x2b304    same
    118  ObjectOff                     0x242ec    same
    119  ObjectOn                      0x24360    same
    120  ParseText                     0x29168    NEW
    121  PauseGame                     0x29d18    NEW
    122  PlayAmbientSound              0xc710     NEW
    123  PlayFlic                      0x25694    same
    124  PlayMP3File                   0x28438    NEW
    125  PlayMusic                     0x285b0    same
    126  PlaySound                     0x25c90    same
    127  PlaySpeech                    0x20cb0    NEW
    128  PlayVideo                     0x25b18    NEW
    129  ProcessClick                  0x276c0    same
    130  QuitGame                      0x28c70    same
    131  Random                        0x2ba7c    same
    132  RawClearScreen                0x22e4c    NEW
    133  RawDrawImage                  0x23124    NEW
    134  RawDrawLine                   0x231d0    NEW
    135  RawDrawTriangle               0x2329c    NEW
    136  RawPrint                      0x22eac    NEW
    137  RawPrintMessageWrapped        0x22f94    NEW
    138  RawRestoreScreen              0x22de4    NEW
    139  RawSaveScreen                 0x22d10    NEW
    140  RawSetColor                   0x22e94    NEW
    141  RefreshMouse                  0x2baa0    same
    142  ReleaseCharacterView          0x2c9e8    same
    143  ReleaseViewport               0x2d7a8    NEW
    144  RemoveOverlay                 0x202e4    NEW
    145  RemoveWalkableArea            0x27c74    NEW
    146  ResetRoom                     0x2b37c    NEW
    147  RestartGame                   0xcae4     same
    148  RestoreGameDialog             0xda28     same
    149  RestoreGameSlot               0xd974     NEW
    150  RestoreWalkableArea           0x27cf4    NEW
    151  RunCharacterInteraction       0x26f20    NEW
    152  RunDialog                     0x26170    same
    153  RunHotspotInteraction         0x27548    NEW
    154  RunInventoryInteraction       0x15108    NEW
    155  RunObjectInteraction          0x2685c    NEW
    156  Said                          0x29188    NEW
    157  SaidUnknownWord               0x28d80    NEW
    158  SaveGameDialog                0xdab8     same
    159  SaveGameSlot                  0x30ea4    NEW
    160  SaveScreenShot                0x23340    same
    161  SeekMIDIPosition              0x28100    NEW
    162  SeekMODPattern                0x28040    NEW
    163  SeekMP3PosMillis              0x28068    NEW
    164  SetActiveInventory            0x14aa0    NEW
    165  SetAreaLightLevel             0xf8b4     NEW
    166  SetBackgroundFrame            0x2d874    same
    167  SetButtonPic                  0x2afbc    NEW
    168  SetCharacterBaseline          0x23998    NEW
    169  SetCharacterClickable         0x2cdb0    NEW
    170  SetCharacterIdle              0x14ca4    NEW
    171  SetCharacterIgnoreLight       0x28a60    NEW
    172  SetCharacterIgnoreWalkbehinds 0x2cea8    NEW
    173  SetCharacterProperty          0x28b80    NEW
    174  SetCharacterSpeed             0x2c738    NEW
    175  SetCharacterTransparency      0x23a58    NEW
    176  SetCharacterView              0x2c89c    same
    177  SetCursorMode                 0x14280    same
    178  SetDefaultCursor              0x14044    same
    179  SetDialogOption               0x2b6b0    same
    180  SetFrameSound                 0x16ad4    NEW
    181  SetGameSpeed                  0x2b5c4    same
    182  SetGlobalInt                  0x2230c    same
    183  SetGUIBackgroundPic           0x2aec8    NEW
    184  SetGUIPosition                0x29c48    NEW
    185  SetInvItemPic                 0x14334    NEW
    186  SetInvDimensions              0x340c0    NEW
    187  SetLabelFont                  0x2ab30    NEW
    188  SetLabelText                  0x2a940    NEW
    189  SetMouseBounds                0xfbe4     NEW
    190  SetMouseCursor                0x13dec    same
    191  SetMusicMasterVolume          0x282e0    NEW
    192  SetMusicRepeat                0x283d8    NEW
    193  SetMusicVolume                0x28274    NEW
    194  SetNextCursorMode             0x14260    NEW
    195  SetNormalFont                 0x20bf8    NEW
    196  SetObjectBaseline             0x23924    NEW
    197  SetObjectClickable            0x2cf98    NEW
    198  SetObjectFrame                0x235a8    same
    199  SetObjectGraphic              0x243dc    same
    200  SetObjectIgnoreWalkbehinds    0x2d068    NEW
    201  SetObjectTransparency         0x237bc    NEW
    202  SetObjectView                 0x233f0    same
    203  SetPalRGB                     0x2ba28    same
    204  SetPlayerCharacter            0x288bc    same
    205  SetRestartPoint               0x2b53c    NEW
    206  SetScreenTransition           0x223e8    NEW
    207  SetSkipSpeech                 0x2244c    NEW
    208  SetSliderValue                0x2acac    NEW
    209  SetSoundVolume                0x28354    NEW
    210  SetSpeechFont                 0x20ba4    NEW
    211  SetSpeechStyle                0x20c64    NEW
    212  SetSpeechVolume               0x20b18    NEW
    213  SetTalkingColor               0x2c7fc    NEW
    214  SetTextBoxText                0x29f6c    NEW
    215  SetTextOverlay                0x2055c    NEW
    216  SetTimer                      0x2e51c    NEW
    217  SetViewport                   0x2d774    NEW
    218  SetVoiceMode                  0x20cf8    NEW
    219  SetWalkBehindBase             0x27e3c    NEW
    220  ShakeScreen                   0x2b918    NEW
    221  StartCutscene                 0x34138    NEW
    222  StopAmbientSound              0xc61c     NEW
    223  StopDialog                    0x2b628    NEW
    224  StopMoving                    0x2d728    same
    225  StopMusic                     0x27edc    NEW
    226  StrCat                        0x2e640    same
    227  StrCaseComp                   0x129070   NEW
    228  StrComp                       0x127bc0   same
    229  StrCopy                       0x2e6a4    same
    230  StrFormat                     0x2e744    NEW
    231  StrGetCharAt                  0x25264    NEW
    232  StringToInt                   0x25248    NEW
    233  StrLen                        0x127bf0   same
    234  StrToLowerCase                0x2e6dc    NEW
    235  StrToUpperCase                0x2e710    NEW
    236  TintScreen                    0xd714     NEW
    237  UnPauseGame                   0x29d24    NEW
    238  UpdateInventory               0x199e0    NEW
    239  UpdatePalette                 0xcb50     NEW
    240  Wait                          0x251ac    same
    241  WaitKey                       0x251d0    NEW
    242  WaitMouseKey                  0x2520c    NEW
    243  game                          0x18d820   same*
    244  gs_globals                    0x18d834   same*
    245  mouse                         0x18ea10   same*
    246  palette                       0x18e5a4   NEW*
    247  system                        0x19ea18   same*
    248  savegameindex                 0x18e55c   NEW*

Note the six trailing data exports: play itself ("game" -> 0x18d820), globalvars
("gs_globals" -> 0x18d834), "mouse" -> 0x18ea10, "palette" -> 0x18e5a4,
"system" -> 0x19ea18, "savegameindex" -> 0x18e55c (= play.filenumbers at play+0xD3C).
"interface" (2.06: 0xb69d0) is GONE in 2.50 - the icon-bar interface became script-driven
GUIs (see SetGUIPosition / SetButtonPic / IsGUIOn / GetGUIAt in the new list).

### 3.2 Exports REMOVED since 2.06 (7)

    2.06 name             2.06 fn
    CapturedPrint          0xf720
    CaptureScreen          0xf634
    EndCapture             0xf6c4
    GetLanguageString      0x13d28
    GetPalette             0x132f8
    SetPalette             0x132dc
    interface              0xb69d0

### 3.3 Exports NEW since 2.06 (172)

    #     name                          fn        insns  quit-strings  C transcribed
    1     AnimateCharacter              0x23bd0    15     0             no
    3     AreCharactersColliding        0x24eb8    229    2             no
    6     CallRoomScript                0x2b584    18     1             no
    8     ChangeCharacterView           0x2cc90    74     2             no
    9     ChangeCursorGraphic           0x14084    32     1             no
    10    ChangeCursorHotspot           0x1411c    37     1             no
    11    CreateGraphicOverlay          0x20314    80     0             no
    12    CreateTextOverlay             0x20408    93     0             no
    16    DisableHotspot                0x27d60    19     1             no
    20    DisplayAtY                    0x224d4    60     1             no
    22    DisplayMessageAtY             0x22b84    94     1             no
    24    DisplaySpeechAt               0x22270    42     1             no
    25    DisplaySpeechBackground       0x2068c    64     0             no
    27    EnableHotspot                 0x27dc8    19     1             no
    29    EndCutscene                   0x34198    18     1             yes
    35    FileIsEOF                     0x29628    51     0             no
    38    FileReadInt                   0x29730    35     1             no
    39    FileReadRawChar               0x297a8    25     0             no
    40    FileReadRawInt                0x29800    25     0             no
    42    FileWriteInt                  0x296c4    20     0             no
    43    FileWriteRawLine              0x294f4    32     0             no
    44    FlipScreen                    0x27ea8    17     1             no
    45    FollowCharacter               0x28a10    12     0             no
    46    FollowCharacterEx             0x2896c    55     1             no
    47    GetBackgroundFrame            0x2d8d4    7      0             no
    48    GetCharacterAt                0x26ea4    23     0             no
    49    GetCurrentMusic               0x283c4    7      0             yes
    51    GetGameSpeed                  0x2b5f0    7      0             no
    53    GetGUIAt                      0x261d8    140    0             no
    54    GetGUIObjectAt                0x26394    79     0             no
    55    GetHotspotAt                  0x2bb2c    42     0             no
    58    GetLocationType               0x2bc44    82     0             no
    59    GetMessageText                0x22acc    16     1             yes
    60    GetMIDIPosition               0x2811c    15     0             no
    61    GetMP3PosMillis               0x280a8    28     0             no
    62    GetObjectAt                   0x2668c    121    0             no
    63    GetObjectGraphic              0x2445c    22     1             no
    64    GetObjectX                    0x270a0    22     1             no
    65    GetObjectY                    0x27104    22     1             no
    67    GetSaveSlotDescription        0xd9b0     29     1             yes
    68    GetSliderValue                0x2ade8    59     2             no
    69    GetTextBoxText                0x29db8    88     4             no
    70    GetTime                       0x252c0    43     1             yes
    71    GetTranslation                0xd1ec     51     0             yes
    72    GetTranslationName            0xd2fc     36     1             yes
    73    GetViewportX                  0x2d7b8    13     0             no
    74    GetViewportY                  0x2d7dc    13     0             no
    75    GetWalkableAreaAt             0x2bbac    51     0             yes
    77    InputBox                      0x28ca8    21     1             yes
    81    IsButtonDown                  0x14b98    24     1             yes
    83    IsGUIOn                       0x264b8    27     1             no
    84    IsInterfaceEnabled            0x2b1ac    9      0             no
    85    IsKeyPressed                  0x14de0    161    0             no
    86    IsMusicPlaying                0x27fa0    45     0             no
    87    IsMusicVoxAvailable           0x20d64    7      0             no
    88    IsObjectAnimating             0x2716c    24     1             no
    89    IsObjectMoving                0x271dc    24     1             no
    90    IsSoundPlaying                0x16a40    13     0             no
    91    IsTimerExpired                0x2e580    27     1             yes
    92    IsTranslationAvailable        0xd28c     10     0             yes
    93    IsVoxAvailable                0x20d48    10     0             no
    94    ListBoxAdd                    0x2a258    25     1             yes
    95    ListBoxClear                  0x2a1fc    17     0             no
    96    ListBoxDirList                0x2a824    43     0             no
    97    ListBoxGetItemText            0x2a34c    38     2             no
    98    ListBoxGetNumItems            0x2a2f4    17     0             no
    99    ListBoxGetSelected            0x2a298    28     0             no
    100   ListBoxSaveGameList           0x2a4b0    208    0             no
    101   ListBoxSetSelected            0x2a3c4    16     0             no
    102   ListBoxSetTopItem             0x2a434    33     1             no
    103   LoseInventory                 0x25f78    99     1             no
    104   MergeObject                   0x2418c    91     2             no
    106   MoveCharacterBlocking         0x2d6a4    48     1             no
    107   MoveCharacterDirect           0x2c2a4    14     0             no
    108   MoveCharacterPath             0x2c4e8    118    3             no
    109   MoveCharacterStraight         0x2c338    85     2             no
    113   MoveObjectDirect              0x2c680    15     0             no
    114   MoveOverlay                   0x2060c    38     1             no
    115   MoveToWalkableArea            0xfac8     40     1             yes
    120   ParseText                     0x29168    12     0             yes
    121   PauseGame                     0x29d18    5      0             no
    122   PlayAmbientSound              0xc710     112    2             yes
    124   PlayMP3File                   0x28438    58     1             yes
    127   PlaySpeech                    0x20cb0    7      1             no
    128   PlayVideo                     0x25b18    7      0             no
    132   RawClearScreen                0x22e4c    21     0             no
    133   RawDrawImage                  0x23124    47     1             no
    134   RawDrawLine                   0x231d0    58     0             no
    135   RawDrawTriangle               0x2329c    45     0             no
    136   RawPrint                      0x22eac    49     0             no
    137   RawPrintMessageWrapped        0x22f94    89     1             no
    138   RawRestoreScreen              0x22de4    33     0             no
    139   RawSaveScreen                 0x22d10    43     0             no
    140   RawSetColor                   0x22e94    10     0             no
    143   ReleaseViewport               0x2d7a8    5      0             no
    144   RemoveOverlay                 0x202e4    18     1             no
    145   RemoveWalkableArea            0x27c74    20     1             no
    146   ResetRoom                     0x2b37c    104    2             no
    149   RestoreGameSlot               0xd974     15     0             no
    150   RestoreWalkableArea           0x27cf4    20     1             no
    151   RunCharacterInteraction       0x26f20    75     1             no
    153   RunHotspotInteraction         0x27548    105    0             no
    154   RunInventoryInteraction       0x15108    86     1             no
    155   RunObjectInteraction          0x2685c    93     1             no
    156   Said                          0x29188    20     0             yes
    157   SaidUnknownWord               0x28d80    20     1             yes
    159   SaveGameSlot                  0x30ea4    484    0             no
    161   SeekMIDIPosition              0x28100    10     0             no
    162   SeekMODPattern                0x28040    14     0             no
    163   SeekMP3PosMillis              0x28068    21     0             no
    164   SetActiveInventory            0x14aa0    48     2             no
    165   SetAreaLightLevel             0xf8b4     25     1             no
    167   SetButtonPic                  0x2afbc    132    4             no
    168   SetCharacterBaseline          0x23998    25     1             no
    169   SetCharacterClickable         0x2cdb0    63     1             no
    170   SetCharacterIdle              0x14ca4    99     2             no
    171   SetCharacterIgnoreLight       0x28a60    63     1             no
    172   SetCharacterIgnoreWalkbehinds 0x2cea8    63     1             no
    173   SetCharacterProperty          0x28b80    75     2             yes
    174   SetCharacterSpeed             0x2c738    51     3             no
    175   SetCharacterTransparency      0x23a58    120    2             no
    180   SetFrameSound                 0x16ad4    90     3             no
    183   SetGUIBackgroundPic           0x2aec8    28     1             no
    184   SetGUIPosition                0x29c48    65     2             no
    185   SetInvItemPic                 0x14334    36     1             no
    186   SetInvDimensions              0x340c0    9      0             yes
    187   SetLabelFont                  0x2ab30    89     4             no
    188   SetLabelText                  0x2a940    110    4             no
    189   SetMouseBounds                0xfbe4     94     1             no
    191   SetMusicMasterVolume          0x282e0    21     1             yes
    192   SetMusicRepeat                0x283d8    6      0             yes
    193   SetMusicVolume                0x28274    15     1             yes
    194   SetNextCursorMode             0x14260    13     0             no
    195   SetNormalFont                 0x20bf8    15     1             yes
    196   SetObjectBaseline             0x23924    21     1             no
    197   SetObjectClickable            0x2cf98    52     1             no
    200   SetObjectIgnoreWalkbehinds    0x2d068    52     1             no
    201   SetObjectTransparency         0x237bc    97     2             no
    205   SetRestartPoint               0x2b53c    8      0             no
    206   SetScreenTransition           0x223e8    14     1             yes
    207   SetSkipSpeech                 0x2244c    14     1             yes
    208   SetSliderValue                0x2acac    73     2             no
    209   SetSoundVolume                0x28354    39     1             yes
    210   SetSpeechFont                 0x20ba4    15     1             yes
    211   SetSpeechStyle                0x20c64    14     1             yes
    212   SetSpeechVolume               0x20b18    36     1             yes
    213   SetTalkingColor               0x2c7fc    25     1             no
    214   SetTextBoxText                0x29f6c    94     4             no
    215   SetTextOverlay                0x2055c    45     1             no
    216   SetTimer                      0x2e51c    18     1             yes
    217   SetViewport                   0x2d774    12     0             no
    218   SetVoiceMode                  0x20cf8    26     1             yes
    219   SetWalkBehindBase             0x27e3c    22     1             no
    220   ShakeScreen                   0x2b918    71     0             yes
    221   StartCutscene                 0x34138    19     2             yes
    222   StopAmbientSound              0xc61c     31     1             no
    223   StopDialog                    0x2b628    10     1             no
    225   StopMusic                     0x27edc    42     0             no
    227   StrCaseComp                   0x129070   1      0             no
    230   StrFormat                     0x2e744    41     1             no
    231   StrGetCharAt                  0x25264    22     0             no
    232   StringToInt                   0x25248    11     0             no
    234   StrToLowerCase                0x2e6dc    17     1             no
    235   StrToUpperCase                0x2e710    17     1             no
    236   TintScreen                    0xd714     94     1             yes
    237   UnPauseGame                   0x29d24    7      0             no
    238   UpdateInventory               0x199e0    27     0             no
    239   UpdatePalette                 0xcb50     10     0             no
    241   WaitKey                       0x251d0    17     0             no
    242   WaitMouseKey                  0x2520c    17     0             no
    246   palette                       0x18e5a4   0      0             no
    248   savegameindex                 0x18e55c   0      0             no

(insn counts are the size of the CFG walk, capped at 800; the two entries with 0 insns are
data symbols, not code.)

### 3.4 New exports: annotated disassembly + C transcription

36 of the 172 are given here with the full annotated listing and a C transcription.
The other 136 have the identical annotated listing in new_exports_disasm.txt (this
directory) - no C transcription, no commentary. Per-function coverage is the "C transcribed"
column in 3.3.

#### EndCutscene  (0x34198)

    29 EndCutscene  fn=0x34198  (18 insns, extent to 0x35198)
      play offs: play+0x0148, play+0x014C
      quit: '!EndCutscene: not in a cutscene'
     34198  push   ebp                                  
     34199  mov    ebp,esp                              
     3419b  sub    esp,0x4                              
     3419e  cmp    DWORD PTR ds:0x18d968,0x0               ; play+0x0148
     341a5  jne    0x341b4                              
     341a7  push   0x34177                                 ; str='!EndCutscene: not in a cutscene'
     341ac  call   0x1d6d8                              
     341b1  add    esp,0x4                              
     341b4  mov    eax,ds:0x18d96c                         ; play+0x014C
     341b9  mov    DWORD PTR [ebp-0x4],eax              
     341bc  mov    DWORD PTR ds:0x18d968,0x0               ; play+0x0148
     341c6  mov    DWORD PTR ds:0x18d96c,0x0               ; play+0x014C
     341d0  call   0xcb50                               
     341d5  mov    edx,DWORD PTR [ebp-0x4]              
     341d8  mov    eax,edx                              
     341da  jmp    0x341dc                              
     341dc  leave                                       
     341dd  ret                                         

C transcription:

    int EndCutscene(void) {
        if (play.in_cutscene == 0)                  /* play+0x148 */
            quit("!EndCutscene: not in a cutscene");
        int retval = play.fast_forward;             /* play+0x14C */
        play.in_cutscene = 0;                       /* play+0x148 */
        play.fast_forward = 0;                      /* play+0x14C */
        UpdatePalette();                            /* call 0xcb50 = the UpdatePalette export */
        return retval;                              /* 1 = the player fast-forwarded it */
    }

#### GetCurrentMusic  (0x283c4)

    49 GetCurrentMusic  fn=0x283c4  (7 insns, extent to 0x283d8)
      play offs: play+0x061C
     283c4  push   ebp                                  
     283c5  mov    ebp,esp                              
     283c7  mov    edx,DWORD PTR ds:0x18de3c               ; play+0x061C
     283cd  mov    eax,edx                              
     283cf  jmp    0x283d4                              
     283d4  leave                                       
     283d5  ret                                         

C transcription:

    int GetCurrentMusic(void) {
        return play.cur_music_number;      /* play+0x61C */
    }

#### GetMessageText  (0x22acc)

    59 GetMessageText  fn=0x22acc  (16 insns, extent to 0x22b84)
      quit: '!String argument was null: make sure you pass a string, not an int, as a buffer'
     22acc  push   ebp                                  
     22acd  mov    ebp,esp                              
     22acf  cmp    DWORD PTR [ebp+0xc],0x1000           
     22ad6  ja     0x22ae5                                 ; str='j'
     22ad8  push   0xd2a6                                  ; str='!String argument was null: make sure you pass a string, not an int, as a buffer'
     22add  call   0x1d6d8                              
     22ae2  add    esp,0x4                              
     22ae5  push   0x0                                  
     22ae7  mov    eax,DWORD PTR [ebp+0xc]              
     22aea  push   eax                                  
     22aeb  mov    eax,DWORD PTR [ebp+0x8]              
     22aee  push   eax                                  
     22aef  call   0x229ac                              
     22af4  add    esp,0xc                              
     22af7  leave                                       
     22af8  ret                                         

C transcription:

    void GetMessageText(int msg, char *buffer) {
        if ((unsigned long)buffer <= 0x1000)        /* NULL / non-pointer guard, [ebp+0xc] */
            quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
        get_message_text(msg, buffer, 0);           /* call 0x229ac(msg, buffer, 0) */
    }

#### GetSaveSlotDescription  (0xd9b0)

    67 GetSaveSlotDescription  fn=0xd9b0  (29 insns, extent to 0xda28)
      quit: '!String argument was null: make sure you pass a string, not an int, as a buffer'
      d9b0  push   ebp                                  
      d9b1  mov    ebp,esp                              
      d9b3  cmp    DWORD PTR [ebp+0xc],0x1000           
      d9ba  ja     0xd9c9                               
      d9bc  push   0xd2a6                                  ; str='!String argument was null: make sure you pass a string, not an int, as a buffer'
      d9c1  call   0x1d6d8                              
      d9c6  add    esp,0x4                              
      d9c9  mov    eax,DWORD PTR [ebp+0xc]              
      d9cc  push   eax                                  
      d9cd  mov    eax,DWORD PTR [ebp+0x8]              
      d9d0  push   eax                                  
      d9d1  call   0x31700                              
      d9d6  add    esp,0x8                              
      d9d9  mov    eax,eax                              
      d9db  test   eax,eax                              
      d9dd  jne    0xd9e8                               
      d9df  mov    eax,0x1                              
      d9e4  jmp    0xda04                               
      d9e8  mov    eax,DWORD PTR [ebp+0x8]              
      d9eb  push   eax                                  
      d9ec  push   0xd9a0                                  ; str='INVALID SLOT %d'
      d9f1  mov    eax,DWORD PTR [ebp+0xc]              
      d9f4  push   eax                                  
      d9f5  call   0x129150                             
      d9fa  add    esp,0xc                              
      d9fd  xor    eax,eax                              
      d9ff  jmp    0xda04                               
      da04  leave                                       
      da05  ret                                         

C transcription:

    void GetSaveSlotDescription(int slnum, char *buffer) {
        if ((unsigned long)buffer <= 0x1000)
            quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
        if (read_savegame_description(slnum, buffer) != 0)   /* call 0x31700(slnum, buffer) */
            return;
        sprintf(buffer, "INVALID SLOT %d", slnum);           /* call 0x129150; string verbatim */
    }

#### GetTime  (0x252c0)

    70 GetTime  fn=0x252c0  (43 insns, extent to 0x25694)
      quit: '!GetTime: invalid parameter passed'
     252c0  push   ebp                                  
     252c1  mov    ebp,esp                              
     252c3  sub    esp,0x8                              
     252c6  lea    eax,[ebp-0x4]                        
     252c9  push   eax                                  
     252ca  call   0x129560                             
     252cf  add    esp,0x4                              
     252d2  lea    eax,[ebp-0x8]                        
     252d5  push   eax                                  
     252d6  call   0x1295a0                             
     252db  add    esp,0x4                              
     252de  cmp    DWORD PTR [ebp+0x8],0x1              
     252e2  jne    0x252ec                              
     252e4  movzx  edx,BYTE PTR [ebp-0x3]               
     252e8  mov    eax,edx                              
     252ea  jmp    0x25340                              
     252ec  cmp    DWORD PTR [ebp+0x8],0x2              
     252f0  jne    0x252fc                              
     252f2  movzx  edx,BYTE PTR [ebp-0x4]               
     252f6  mov    eax,edx                              
     252f8  jmp    0x25340                              
     252fc  cmp    DWORD PTR [ebp+0x8],0x3              
     25300  jne    0x2530c                              
     25302  movzx  edx,BYTE PTR [ebp-0x1]               
     25306  mov    eax,edx                              
     25308  jmp    0x25340                              
     2530c  cmp    DWORD PTR [ebp+0x8],0x4              
     25310  jne    0x2531c                              
     25312  movsx  edx,BYTE PTR [ebp-0x6]               
     25316  mov    eax,edx                              
     25318  jmp    0x25340                              
     2531c  cmp    DWORD PTR [ebp+0x8],0x5              
     25320  jne    0x2532c                              
     25322  movsx  edx,BYTE PTR [ebp-0x5]               
     25326  mov    eax,edx                              
     25328  jmp    0x25340                              
     2532c  push   0x2529a                                 ; str='!GetTime: invalid parameter passed'
     25331  call   0x1d6d8                              
     25336  add    esp,0x4                              
     25339  xor    eax,eax                              
     2533b  jmp    0x25340                              
     25340  leave                                       
     25341  ret                                         

C transcription:

    int GetTime(int param) {
        unsigned char t[4], d[4];
        get_time(t);          /* call 0x129560 -> 4 bytes at [ebp-4]   */
        get_date(d);          /* call 0x1295a0 -> 4 bytes at [ebp-8]   */
        switch (param) {
            case 1: return t[1];          /* movzx byte [ebp-3] */
            case 2: return t[0];          /* movzx byte [ebp-4] */
            case 3: return t[3];          /* movzx byte [ebp-1] */
            case 4: return (signed char)d[2];   /* movsx [ebp-6] */
            case 5: return (signed char)d[3];   /* movsx [ebp-5] */
        }
        quit("!GetTime: invalid parameter passed");
        return 0;
    }
    UNRESOLVED: which component (hour/minute/second/day/month) each byte is. 3.2.1 maps
    1..5 to hour/min/sec/mday/mon+1; the byte order of these DOS time/date blocks cannot be
    settled without tracing 0x12a810's INT 21h/31h wrapper.

#### GetTranslation  (0xd1ec)

    71 GetTranslation  fn=0xd1ec  (51 insns, extent to 0xd28c)
      play offs: play+0x0140
      d1ec  push   ebp                                  
      d1ed  mov    ebp,esp                              
      d1ef  sub    esp,0x4                              
      d1f2  mov    eax,DWORD PTR [ebp+0x8]              
      d1f5  push   eax                                  
      d1f6  call   0x127bf0                             
      d1fb  add    esp,0x4                              
      d1fe  mov    ds:0x13a2e8,eax                      
      d203  mov    eax,DWORD PTR [ebp+0x8]              
      d206  cmp    BYTE PTR [eax],0x26                  
      d209  jne    0xd250                               
      d20b  cmp    DWORD PTR ds:0x18d960,0x0               ; play+0x0140
      d212  je     0xd250                               
      d214  mov    DWORD PTR [ebp-0x4],0x0              
      d21b  mov    eax,DWORD PTR [ebp+0x8]              
      d21e  mov    edx,DWORD PTR [ebp-0x4]              
      d221  add    eax,edx                              
      d223  cmp    BYTE PTR [eax],0x20                  
      d226  je     0xd238                               
      d228  mov    eax,DWORD PTR [ebp+0x8]              
      d22b  mov    edx,DWORD PTR [ebp-0x4]              
      d22e  add    eax,edx                              
      d230  cmp    BYTE PTR [eax],0x0                   
      d233  jne    0xd23c                               
      d235  jmp    0xd238                               
      d238  jmp    0xd244                               
      d23c  inc    DWORD PTR [ebp-0x4]                  
      d23f  jmp    0xd21b                               
      d244  inc    DWORD PTR [ebp-0x4]                  
      d247  mov    eax,DWORD PTR [ebp-0x4]              
      d24a  sub    DWORD PTR ds:0x13a2e8,eax            
      d250  cmp    DWORD PTR ds:0x181878,0x0            
      d257  je     0xd280                               
      d259  mov    eax,DWORD PTR [ebp+0x8]              
      d25c  push   eax                                  
      d25d  mov    eax,ds:0x181878                      
      d262  push   eax                                  
      d263  call   0x3c1b0                              
      d268  add    esp,0x8                              
      d26b  mov    eax,eax                              
      d26d  mov    DWORD PTR [ebp-0x4],eax              
      d270  cmp    DWORD PTR [ebp-0x4],0x0              
      d274  je     0xd280                               
      d276  mov    edx,DWORD PTR [ebp-0x4]              
      d279  mov    eax,edx                              
      d27b  jmp    0xd288                               
      d280  mov    edx,DWORD PTR [ebp+0x8]              
      d283  mov    eax,edx                              
      d285  jmp    0xd288                               
      d288  leave                                       
      d289  ret                                         

C transcription:

    const char *GetTranslation(const char *s) {
        static int translation_len;                 /* ds:0x13a2e8 */
        translation_len = strlen(s);                /* call 0x127bf0 */
        if (s[0] == '&' && play.unfactor_speech_from_textlength != 0) {  /* play+0x140 */
            int i = 0;
            while (s[i] != ' ' && s[i] != 0) i++;
            i++;
            translation_len -= i;
        }
        if (transtree != NULL) {                    /* ds:0x181878 */
            const char *t = (const char*)treemap_find(transtree, s);   /* call 0x3c1b0 */
            if (t != NULL) return t;
        }
        return s;
    }
    The '&'-prefix branch is the 2.50 form of the unfactor_speech_from_textlength feature.

#### GetTranslationName  (0xd2fc)

    72 GetTranslationName  fn=0xd2fc  (36 insns, extent to 0xd36c)
      quit: '!String argument was null: make sure you pass a string, not an int, as a buffer'
      d2fc  push   ebp                                  
      d2fd  mov    ebp,esp                              
      d2ff  push   ebx                                  
      d300  cmp    DWORD PTR [ebp+0x8],0x1000           
      d307  ja     0xd316                               
      d309  push   0xd2a6                                  ; str='!String argument was null: make sure you pass a string, not an int, as a buffer'
      d30e  call   0x1d6d8                              
      d313  add    esp,0x4                              
      d316  push   0x181880                             
      d31b  mov    eax,DWORD PTR [ebp+0x8]              
      d31e  push   eax                                  
      d31f  call   0x127b90                             
      d324  add    esp,0x8                              
      d327  push   0xd2f6                                  ; str='.tra'
      d32c  mov    eax,DWORD PTR [ebp+0x8]              
      d32f  push   eax                                  
      d330  call   0x1278c0                             
      d335  add    esp,0x8                              
      d338  mov    eax,eax                              
      d33a  test   eax,eax                              
      d33c  je     0xd356                               
      d33e  push   0xd2f6                                  ; str='.tra'
      d343  mov    eax,DWORD PTR [ebp+0x8]              
      d346  push   eax                                  
      d347  call   0x1278c0                             
      d34c  add    esp,0x8                              
      d34f  mov    eax,eax                              
      d351  mov    ebx,eax                              
      d353  mov    BYTE PTR [ebx],0x0                   
      d356  call   0xd28c                               
      d35b  mov    edx,eax                              
      d35d  mov    eax,edx                              
      d35f  jmp    0xd364                               
      d364  mov    ebx,DWORD PTR [ebp-0x4]              
      d367  leave                                       
      d368  ret                                         

C transcription:

    int GetTranslationName(char *buffer) {
        if ((unsigned long)buffer <= 0x1000)
            quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
        strcpy(buffer, (const char*)0x181880);      /* transFileName - copied WHOLESALE */
        if (strstr(buffer, ".tra") != NULL)         /* call 0x1278c0 */
            strstr(buffer, ".tra")[0] = 0;
        return IsTranslationAvailable();            /* call 0xd28c */
    }
    2.50 does NOT strip a directory prefix (the 3.2.1 "copyFrom = strchr(copyFrom,'\\')+1"
    loops are absent), and the ".tra" strip only matches the FIRST occurrence.

#### GetWalkableAreaAt  (0x2bbac)

    75 GetWalkableAreaAt  fn=0x2bbac  (51 insns, extent to 0x2bc44)
     2bbac  push   ebp                                  
     2bbad  mov    ebp,esp                              
     2bbaf  sub    esp,0x4                              
     2bbb2  mov    ecx,DWORD PTR ds:0x181260            
     2bbb8  mov    eax,ecx                              
     2bbba  cdq                                         
     2bbbb  idiv   DWORD PTR ds:0x1728e4                
     2bbc1  add    DWORD PTR [ebp+0x8],eax              
     2bbc4  mov    ecx,DWORD PTR ds:0x181264            
     2bbca  mov    eax,ecx                              
     2bbcc  cdq                                         
     2bbcd  idiv   DWORD PTR ds:0x1728e8                
     2bbd3  add    DWORD PTR [ebp+0xc],eax              
     2bbd6  movsx  eax,WORD PTR ds:0x174ff8             
     2bbdd  cmp    DWORD PTR [ebp+0x8],eax              
     2bbe0  setge  dl                                   
     2bbe3  movzx  eax,dl                               
     2bbe6  mov    edx,DWORD PTR [ebp+0x8]              
     2bbe9  shr    edx,0x1f                             
     2bbec  or     eax,edx                              
     2bbee  mov    edx,DWORD PTR [ebp+0xc]              
     2bbf1  shr    edx,0x1f                             
     2bbf4  or     eax,edx                              
     2bbf6  movsx  edx,WORD PTR ds:0x174ffa             
     2bbfd  cmp    DWORD PTR [ebp+0xc],edx              
     2bc00  setge  cl                                   
     2bc03  movzx  edx,cl                               
     2bc06  or     al,dl                                
     2bc08  test   al,al                                
     2bc0a  je     0x2bc10                              
     2bc0c  xor    eax,eax                              
     2bc0e  jmp    0x2bc40                              
     2bc10  mov    eax,DWORD PTR [ebp+0xc]              
     2bc13  push   eax                                  
     2bc14  mov    eax,DWORD PTR [ebp+0x8]              
     2bc17  push   eax                                  
     2bc18  mov    eax,ds:0x1728ec                      
     2bc1d  push   eax                                  
     2bc1e  call   0x3dbd4                              
     2bc23  add    esp,0xc                              
     2bc26  mov    eax,eax                              
     2bc28  mov    DWORD PTR [ebp-0x4],eax              
     2bc2b  cmp    DWORD PTR [ebp-0x4],0x0              
     2bc2f  jg     0x2bc38                              
     2bc31  xor    eax,eax                              
     2bc33  jmp    0x2bc40                              
     2bc38  mov    edx,DWORD PTR [ebp-0x4]              
     2bc3b  mov    eax,edx                              
     2bc3d  jmp    0x2bc40                              
     2bc40  leave                                       
     2bc41  ret                                         

C transcription:

    int GetWalkableAreaAt(int xxx, int yyy) {
        xxx += offsetx / ds:0x1728e4;      /* divide_down_coordinate(offsetx) */
        yyy += offsety / ds:0x1728e8;
        if ((xxx >= thisroom.width) || (xxx < 0) || (yyy < 0) || (yyy >= thisroom.height))
            /* thisroom.width = word 0x174ff8, thisroom.height = word 0x174ffa */
            return 0;
        int result = get_walkable_area_pixel(*(block*)0x1728ec, xxx, yyy);  /* call 0x3dbd4 */
        if (result <= 0) return 0;
        return result;
    }

#### InputBox  (0x28ca8)

    77 InputBox  fn=0x28ca8  (21 insns, extent to 0x28d80)
      quit: '!String argument was null: make sure you pass a string, not an int, as a buffer'
     28ca8  push   ebp                                  
     28ca9  mov    ebp,esp                              
     28cab  cmp    DWORD PTR [ebp+0xc],0x1000           
     28cb2  ja     0x28cc1                              
     28cb4  push   0xd2a6                                  ; str='!String argument was null: make sure you pass a string, not an int, as a buffer'
     28cb9  call   0x1d6d8                              
     28cbe  add    esp,0x4                              
     28cc1  call   0xd90c                               
     28cc6  mov    eax,DWORD PTR [ebp+0xc]              
     28cc9  push   eax                                  
     28cca  mov    eax,DWORD PTR [ebp+0x8]              
     28ccd  push   eax                                  
     28cce  call   0xd1ec                               
     28cd3  add    esp,0x4                              
     28cd6  mov    eax,eax                              
     28cd8  push   eax                                  
     28cd9  call   0x3fba8                              
     28cde  add    esp,0x8                              
     28ce1  call   0xd950                               
     28ce6  leave                                       
     28ce7  ret                                         

C transcription:

    void InputBox(const char *msg, char *buffer) {
        if ((unsigned long)buffer <= 0x1000)
            quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
        enter_gui_mode();                    /* call 0xd90c */
        /* NOTE the odd register use: the translated message goes through call 0xd1ec
           (GetTranslation) and the RESULT is what is passed on */
        run_input_box(GetTranslation(msg), buffer);   /* call 0x3fba8(translated, buffer) */
        leave_gui_mode();                    /* call 0xd950 */
    }
    The call at 0x28cce passes only one argument to 0xd1ec (msg) and then pushes the return
    value plus [ebp+0xc] (buffer) into 0x3fba8.

#### IsButtonDown  (0x14b98)

    81 IsButtonDown  fn=0x14b98  (24 insns, extent to 0x14ca4)
      quit: '!IsButtonDown: requires LEFT or RIGHT as input'
     14b98  push   ebp                                  
     14b99  mov    ebp,esp                              
     14b9b  cmp    DWORD PTR [ebp+0x8],0x0              
     14b9f  jle    0x14bac                              
     14ba1  cmp    DWORD PTR [ebp+0x8],0x2              
     14ba5  jg     0x14bac                              
     14ba7  jmp    0x14bb9                              
     14bac  push   0x14b66                                 ; str='!IsButtonDown: requires LEFT or RIGHT as input'
     14bb1  call   0x1d6d8                              
     14bb6  add    esp,0x4                              
     14bb9  mov    eax,DWORD PTR [ebp+0x8]              
     14bbc  dec    eax                                  
     14bbd  push   eax                                  
     14bbe  call   0x4e588                              
     14bc3  add    esp,0x4                              
     14bc6  mov    eax,eax                              
     14bc8  test   eax,eax                              
     14bca  je     0x14bd4                              
     14bcc  mov    eax,0x1                              
     14bd1  jmp    0x14bd8                              
     14bd4  xor    eax,eax                              
     14bd6  jmp    0x14bd8                              
     14bd8  leave                                       
     14bd9  ret                                         

C transcription:

    int IsButtonDown(int which) {
        if ((which < 1) || (which > 2))
            quit("!IsButtonDown: requires LEFT or RIGHT as input");
        return misbuttondown(which - 1) ? 1 : 0;          /* call 0x4e588 */
    }
    2.50 only accepts 1..2 (LEFT/RIGHT); the middle button arrives elsewhere (2.50's
    "mouse wheel and middle button support", game.options[21]).

#### IsTimerExpired  (0x2e580)

    91 IsTimerExpired  fn=0x2e580  (27 insns, extent to 0x2e640)
      play offs: play+0x0000
      quit: '!IsTimerExpired: invalid timer number'
     2e580  push   ebp                                  
     2e581  mov    ebp,esp                              
     2e583  cmp    DWORD PTR [ebp+0x8],0x0              
     2e587  jle    0x2e594                              
     2e589  cmp    DWORD PTR [ebp+0x8],0x14             
     2e58d  jg     0x2e594                              
     2e58f  jmp    0x2e5a1                              
     2e594  push   0x2e55a                                 ; str='!IsTimerExpired: invalid timer number'
     2e599  call   0x1d6d8                              
     2e59e  add    esp,0x4                              
     2e5a1  mov    eax,DWORD PTR [ebp+0x8]              
     2e5a4  mov    edx,eax                              
     2e5a6  lea    eax,[edx*4+0x0]                      
     2e5ad  mov    edx,0x18d820                            ; play+0x0000
     2e5b2  cmp    DWORD PTR [eax+edx*1+0xc34],0x1      
     2e5ba  jne    0x2e5e0                              
     2e5bc  mov    eax,DWORD PTR [ebp+0x8]              
     2e5bf  mov    edx,eax                              
     2e5c1  lea    eax,[edx*4+0x0]                      
     2e5c8  mov    edx,0x18d820                            ; play+0x0000
     2e5cd  mov    DWORD PTR [eax+edx*1+0xc34],0x0      
     2e5d8  mov    eax,0x1                              
     2e5dd  jmp    0x2e5e4                              
     2e5e0  xor    eax,eax                              
     2e5e2  jmp    0x2e5e4                              
     2e5e4  leave                                       
     2e5e5  ret                                         

C transcription:

    int IsTimerExpired(int timnum) {
        if ((timnum < 1) || (timnum > 20))
            quit("!IsTimerExpired: invalid timer number");
        if (play.script_timers[timnum] == 1) {            /* play+0xC34 + timnum*4 */
            play.script_timers[timnum] = 0;
            return 1;
        }
        return 0;
    }

#### IsTranslationAvailable  (0xd28c)

    92 IsTranslationAvailable  fn=0xd28c  (10 insns, extent to 0xd2fc)
      d28c  push   ebp                                  
      d28d  mov    ebp,esp                              
      d28f  cmp    DWORD PTR ds:0x181878,0x0            
      d296  je     0xd2a0                               
      d298  mov    eax,0x1                              
      d29d  jmp    0xd2a4                               
      d2a0  xor    eax,eax                              
      d2a2  jmp    0xd2a4                               
      d2a4  leave                                       
      d2a5  ret                                         

C transcription:

    int IsTranslationAvailable(void) {
        return (transtree != NULL) ? 1 : 0;         /* ds:0x181878 */
    }

#### ListBoxAdd  (0x2a258)

    94 ListBoxAdd  fn=0x2a258  (25 insns, extent to 0x2a298)
      quit: '!ListBoxAdd: too many items added, list is full.'
     2a258  push   ebp                                  
     2a259  mov    ebp,esp                              
     2a25b  sub    esp,0x4                              
     2a25e  mov    eax,DWORD PTR [ebp+0xc]              
     2a261  push   eax                                  
     2a262  mov    eax,DWORD PTR [ebp+0x8]              
     2a265  push   eax                                  
     2a266  call   0x2a104                              
     2a26b  add    esp,0x8                              
     2a26e  mov    eax,eax                              
     2a270  mov    DWORD PTR [ebp-0x4],eax              
     2a273  mov    eax,DWORD PTR [ebp+0x10]             
     2a276  push   eax                                  
     2a277  mov    eax,DWORD PTR [ebp-0x4]              
     2a27a  push   eax                                  
     2a27b  call   0x9310                               
     2a280  add    esp,0x8                              
     2a283  mov    eax,eax                              
     2a285  test   eax,eax                              
     2a287  jge    0x2a296                              
     2a289  push   0x2a225                                 ; str='!ListBoxAdd: too many items added, list is full.'
     2a28e  call   0x1d6d8                              
     2a293  add    esp,0x4                              
     2a296  leave                                       
     2a297  ret                                         

C transcription:

    void ListBoxAdd(int guin, int objn, const char *newitem) {
        int listid = get_listbox(guin, objn, ...);   /* call 0x2a104(guin, objn) */
        if (listbox_add_item(listid, newitem) < 0)   /* call 0x9310(listid, newitem) */
            quit("!ListBoxAdd: too many items added, list is full.");
    }

#### MoveToWalkableArea  (0xfac8)

    115 MoveToWalkableArea  fn=0xfac8  (40 insns, extent to 0xfbe4)
      game offs: game+0x0F28
      quit: '!MoveToWalkableArea: invalid character specified'
      fac8  push   ebp                                  
      fac9  mov    ebp,esp                              
      facb  mov    eax,DWORD PTR [ebp+0x8]              
      face  push   eax                                  
      facf  call   0x3bec8                              
      fad4  add    esp,0x4                              
      fad7  mov    eax,eax                              
      fad9  test   eax,eax                              
      fadb  jne    0xfaea                               
      fadd  push   0xfa94                                  ; str='!MoveToWalkableArea: invalid character specified'
      fae2  call   0x1d6d8                              
      fae7  add    esp,0x4                              
      faea  mov    edx,DWORD PTR [ebp+0x8]              
      faed  mov    eax,edx                              
      faef  add    eax,eax                              
      faf1  add    eax,edx                              
      faf3  mov    edx,eax                              
      faf5  shl    edx,0x6                              
      faf8  add    eax,edx                              
      fafa  lea    edx,[eax*4+0x0]                      
      fb01  mov    eax,edx                              
      fb03  add    eax,DWORD PTR ds:0x1774c0               ; game+0x0F28
      fb09  lea    edx,[eax+0x18]                       
      fb0c  push   edx                                  
      fb0d  mov    edx,DWORD PTR [ebp+0x8]              
      fb10  mov    eax,edx                              
      fb12  add    eax,eax                              
      fb14  add    eax,edx                              
      fb16  mov    edx,eax                              
      fb18  shl    edx,0x6                              
      fb1b  add    eax,edx                              
      fb1d  lea    edx,[eax*4+0x0]                      
      fb24  mov    eax,edx                              
      fb26  add    eax,DWORD PTR ds:0x1774c0               ; game+0x0F28
      fb2c  lea    edx,[eax+0x14]                       
      fb2f  push   edx                                  
      fb30  call   0xf914                               
      fb35  add    esp,0x8                              
      fb38  leave                                       
      fb39  ret                                         

C transcription:

    void MoveToWalkableArea(int charid) {
        if (!is_valid_character(charid))            /* call 0x3bec8 */
            quit("!MoveToWalkableArea: invalid character specified");
        CharacterInfo *ch = &game.chars[charid];    /* game.chars = pointer at game+0xF28
                                                       (0x1774c0), stride 0x30C */
        move_character_to_xy(ch, ch->x, ch->y);     /* call 0xf914(&ch->x(+0x14), &ch->y(+0x18)) */
    }

#### ParseText  (0x29168)

    120 ParseText  fn=0x29168  (12 insns, extent to 0x29188)
      play offs: play+0x0CAC, play+0x0CB0
     29168  push   ebp                                  
     29169  mov    ebp,esp                              
     2916b  push   0x0                                  
     2916d  push   0x0                                  
     2916f  push   0x18e4d0                                ; play+0x0CB0
     29174  push   0x18e4cc                                ; play+0x0CAC
     29179  mov    eax,DWORD PTR [ebp+0x8]              
     2917c  push   eax                                  
     2917d  call   0x28e54                              
     29182  add    esp,0x14                             
     29185  leave                                       
     29186  ret                                         

C transcription:

    void ParseText(char *text) {
        parse_sentence(text, &play.num_parsed_words, play.parsed_words, NULL, 0);
        /* call 0x28e54(text, &play+0xCAC, play+0xCB0, NULL, 0) */
    }

#### PlayAmbientSound  (0xc710)

    122 PlayAmbientSound  fn=0xc710  (112 insns, extent to 0xcae4)
      quit: '!PlayAmbientSound: channel must be 1'
      quit: '!PlayAmbientSound: volume must be 1 to 255'
      c710  push   ebp                                  
      c711  mov    ebp,esp                              
      c713  sub    esp,0x20                             
      c716  cmp    DWORD PTR [ebp+0x8],0x1              
      c71a  je     0xc729                               
      c71c  push   0xc67b                                  ; str='!PlayAmbientSound: channel must be 1'
      c721  call   0x1d6d8                              
      c726  add    esp,0x4                              
      c729  cmp    DWORD PTR [ebp+0x10],0x0             
      c72d  jle    0xc73c                               
      c72f  cmp    DWORD PTR [ebp+0x10],0xff            
      c736  jg     0xc73c                               
      c738  jmp    0xc749                               
      c73c  push   0xc6a0                                  ; str='!PlayAmbientSound: volume must be 1 to 255'
      c741  call   0x1d6d8                              
      c746  add    esp,0x4                              
      c749  mov    eax,DWORD PTR [ebp+0x8]              
      c74c  push   eax                                  
      c74d  call   0xc61c                               
      c752  add    esp,0x4                              
      c755  mov    eax,DWORD PTR [ebp+0xc]              
      c758  push   eax                                  
      c759  push   0xc6cb                                  ; str='sound%d.ogg'
      c75e  lea    eax,[ebp-0x20]                       
      c761  push   eax                                  
      c762  call   0x129150                             
      c767  add    esp,0xc                              
      c76a  add    esp,0xfffffffe                       
      c76d  pushw  0x1                                  
      c770  mov    eax,DWORD PTR [ebp+0x10]             
      c773  push   eax                                  
      c774  lea    eax,[ebp-0x20]                       
      c777  push   eax                                  
      c778  call   0xc2a4                               
      c77d  add    esp,0xc                              
      c780  mov    eax,eax                              
      c782  mov    ds:0x1b5360,eax                      
      c787  cmp    DWORD PTR ds:0x1b5360,0x0            
      c78e  jne    0xc7c2                               
      c790  mov    eax,DWORD PTR [ebp+0xc]              
      c793  push   eax                                  
      c794  push   0xc6d7                                  ; str='sound%d.mp3'
      c799  lea    eax,[ebp-0x20]                       
      c79c  push   eax                                  
      c79d  call   0x129150                             
      c7a2  add    esp,0xc                              
      c7a5  add    esp,0xfffffffe                       
      c7a8  pushw  0x1                                  
      c7ab  mov    eax,DWORD PTR [ebp+0x10]             
      c7ae  push   eax                                  
      c7af  lea    eax,[ebp-0x20]                       
      c7b2  push   eax                                  
      c7b3  call   0xbe70                               
      c7b8  add    esp,0xc                              
      c7bb  mov    eax,eax                              
      c7bd  mov    ds:0x1b5360,eax                      
      c7c2  cmp    DWORD PTR ds:0x1b5360,0x0            
      c7c9  jne    0xc818                               
      c7cb  mov    eax,DWORD PTR [ebp+0xc]              
      c7ce  push   eax                                  
      c7cf  push   0xc6e3                                  ; str='sound%d.wav'
      c7d4  lea    eax,[ebp-0x20]                       
      c7d7  push   eax                                  
      c7d8  call   0x129150                             
      c7dd  add    esp,0xc                              
      c7e0  push   0xffffffff                           
      c7e2  mov    eax,DWORD PTR [ebp+0x10]             
      c7e5  push   eax                                  
      c7e6  lea    eax,[ebp-0x20]                       
      c7e9  push   eax                                  
      c7ea  call   0xbb9c                               
      c7ef  add    esp,0xc                              
      c7f2  mov    eax,eax                              
      c7f4  mov    ds:0x1b5360,eax                      
      c7f9  cmp    DWORD PTR ds:0x1b5360,0x0            
      c800  jne    0xc818                               
      c802  lea    eax,[ebp-0x20]                       
      c805  push   eax                                  
      c806  push   0xc6ef                                  ; str="Cannot load ambient sound '%s'"
      c80b  call   0xb640                               
      c810  add    esp,0x8                              
      c813  jmp    0xc87c                               
      c818  mov    ax,ds:0x174ff8                       
      c81e  mov    edx,eax                              
      c820  sar    dx,0xf                               
      c824  mov    ecx,edx                              
      c826  shr    cx,0xf                               
      c82a  mov    edx,eax                              
      c82c  add    edx,ecx                              
      c82e  mov    eax,edx                              
      c830  sar    ax,1                                 
      c833  movsx  edx,ax                               
      c836  cmp    DWORD PTR [ebp+0x14],edx             
      c839  jg     0xc84c                               
      c83b  movsx  eax,WORD PTR ds:0x174ff8             
      c842  sub    eax,DWORD PTR [ebp+0x14]             
      c845  add    eax,0xffffffe7                       
      c848  jmp    0xc852                               
      c84c  mov    eax,DWORD PTR [ebp+0x14]             
      c84f  add    eax,0xffffffe7                       
      c852  mov    ds:0x1b5374,eax                      
      c857  mov    eax,DWORD PTR [ebp+0xc]              
      c85a  mov    ds:0x1b5370,eax                      
      c85f  mov    eax,DWORD PTR [ebp+0x14]             
      c862  mov    ds:0x1b5364,eax                      
      c867  mov    eax,DWORD PTR [ebp+0x18]             
      c86a  mov    ds:0x1b5368,eax                      
      c86f  mov    eax,DWORD PTR [ebp+0x10]             
      c872  mov    ds:0x1b536c,eax                      
      c877  call   0xc48c                               
      c87c  leave                                       
      c87d  ret                                         

C transcription:

    void PlayAmbientSound(int channel, int sndnum, int vol, int x, int y) {
        if (channel != 1)
            quit("!PlayAmbientSound: channel must be 1");       /* 2.50: only channel 1 */
        if ((vol < 1) || (vol > 255))
            quit("!PlayAmbientSound: volume must be 1 to 255");
        StopAmbientSound(channel);                              /* call 0xc61c */
        sprintf(buf, "sound%d.ogg", sndnum);                    /* call 0x129150 */
        ambient_channel = load_sound(buf, vol, 1);              /* call 0xc2a4 -> ds:0x1b5360 */
        if (ambient_channel == NULL) {
            sprintf(buf, "sound%d.mp3", sndnum);
            ... (identification of the remainder of the 112 instructions NOT completed -
                 see the full annotated listing in new_exports_disasm.txt)
        }
    }
    PARTIAL transcription: the prologue above is complete and verbatim; the tail
    (0xc79d..0xcae4) was not transcribed.

#### PlayMP3File  (0x28438)

    124 PlayMP3File  fn=0x28438  (58 insns, extent to 0x285b0)
      play offs: play+0x061C, play+0x0620, play+0x0D68
      quit: '!PlayMP3File: filename too long'
     28438  push   ebp                                  
     28439  mov    ebp,esp                              
     2843b  mov    eax,DWORD PTR [ebp+0x8]              
     2843e  push   eax                                  
     2843f  call   0x127bf0                             
     28444  add    esp,0x4                              
     28447  mov    eax,eax                              
     28449  cmp    eax,0x18                             
     2844c  jbe    0x2845b                              
     2844e  push   0x283e5                                 ; str='!PlayMP3File: filename too long'
     28453  call   0x1d6d8                              
     28458  add    esp,0x4                              
     2845b  call   0x27edc                              
     28460  mov    eax,ds:0x18de40                         ; play+0x0620
     28465  push   eax                                  
     28466  mov    eax,DWORD PTR [ebp+0x8]              
     28469  push   eax                                  
     2846a  call   0xba08                               
     2846f  add    esp,0x8                              
     28472  mov    eax,eax                              
     28474  test   eax,eax                              
     28476  je     0x284a8                              
     28478  mov    DWORD PTR ds:0x1817c4,0x5            
     28482  mov    DWORD PTR ds:0x18de3c,0x3e8             ; play+0x061C
     2848c  cmp    DWORD PTR [ebp+0x8],0x18e588            ; play+0x0D68
     28493  je     0x284a6                              
     28495  mov    eax,DWORD PTR [ebp+0x8]              
     28498  push   eax                                  
     28499  push   0x18e588                                ; play+0x0D68
     2849e  call   0x127b90                             
     284a3  add    esp,0x8                              
     284a6  jmp    0x28501                              
     284a8  mov    eax,ds:0x18de40                         ; play+0x0620
     284ad  push   eax                                  
     284ae  mov    eax,DWORD PTR [ebp+0x8]              
     284b1  push   eax                                  
     284b2  call   0xb7e8                               
     284b7  add    esp,0x8                              
     284ba  mov    eax,eax                              
     284bc  test   eax,eax                              
     284be  je     0x284f0                              
     284c0  mov    DWORD PTR ds:0x1817c4,0x2            
     284ca  mov    DWORD PTR ds:0x18de3c,0x3e8             ; play+0x061C
     284d4  cmp    DWORD PTR [ebp+0x8],0x18e588            ; play+0x0D68
     284db  je     0x284ee                              
     284dd  mov    eax,DWORD PTR [ebp+0x8]              
     284e0  push   eax                                  
     284e1  push   0x18e588                                ; play+0x0D68
     284e6  call   0x127b90                             
     284eb  add    esp,0x8                              
     284ee  jmp    0x28501                              
     284f0  mov    eax,DWORD PTR [ebp+0x8]              
     284f3  push   eax                                  
     284f4  push   0x28405                                 ; str="PlayMP3File: file '%s' not found or cannot play"
     284f9  call   0xb640                               
     284fe  add    esp,0x8                              
     28501  leave                                       
     28502  ret                                         

C transcription:

    void PlayMP3File(char *filename) {
        if (strlen(filename) > 0x18)                /* call 0x127bf0, jbe -> >24 is fatal */
            quit("!PlayMP3File: filename too long");
        StopMusic();                                /* call 0x27edc = the StopMusic export */
        if (play_music_or_mod(filename, play.music_repeat)) {   /* call 0xba08(name, repeat) */
            music_type = 5;                         /* dword 0x1817c4 */
            play.cur_music_number = 1000;           /* play+0x61C */
            if (filename != play.playmp3file_name)  /* play+0xD68 */
                strcpy(play.playmp3file_name, filename);
        }
        else if (play_mp3(filename, play.music_repeat)) {       /* call 0xb7e8(name, repeat) */
            music_type = 2;
            play.cur_music_number = 1000;
            if (filename != play.playmp3file_name)
                strcpy(play.playmp3file_name, filename);
        }
        else
            printf_something("PlayMP3File: file '%s' not found or cannot play", filename);
            /* call 0xb640(fmt, filename) - a non-fatal message helper, NOT quit() */
    }
    The 0x24 / 0x18 bound check is the strcpy target size-1 (playmp3file_name[25]).
    2.50 accepts BOTH MOD (type 5) and MP3 (type 2) through this one export; 3.2.1 is MP3-only.

#### Said  (0x29188)

    156 Said  fn=0x29188  (20 insns, extent to 0x292ec)
      play offs: play+0x0CAC, play+0x0CB0
     29188  push   ebp                                  
     29189  mov    ebp,esp                              
     2918b  sub    esp,0x24                             
     2918e  mov    DWORD PTR [ebp-0x4],0x0              
     29195  mov    eax,ds:0x18e4cc                         ; play+0x0CAC
     2919a  push   eax                                  
     2919b  push   0x18e4d0                                ; play+0x0CB0
     291a0  lea    eax,[ebp-0x24]                       
     291a3  push   eax                                  
     291a4  lea    eax,[ebp-0x4]                        
     291a7  push   eax                                  
     291a8  mov    eax,DWORD PTR [ebp+0x8]              
     291ab  push   eax                                  
     291ac  call   0x28e54                              
     291b1  add    esp,0x14                             
     291b4  mov    edx,eax                              
     291b6  mov    eax,edx                              
     291b8  jmp    0x291bc                              
     291bc  leave                                       
     291bd  ret                                         

C transcription:

    int Said(char *checkwords) {
        short words[15];
        int numword = 0;
        return parse_sentence(checkwords, &numword, words,
                              play.parsed_words, play.num_parsed_words);
        /* call 0x28e54(checkwords, &numword, words, play+0xCB0, play+0xCAC) */
    }

#### SaidUnknownWord  (0x28d80)

    157 SaidUnknownWord  fn=0x28d80  (20 insns, extent to 0x29168)
      play offs: play+0x0CCE
      quit: '!String argument was null: make sure you pass a string, not an int, as a buffer'
     28d80  push   ebp                                  
     28d81  mov    ebp,esp                              
     28d83  cmp    DWORD PTR [ebp+0x8],0x1000           
     28d8a  ja     0x28d99                              
     28d8c  push   0xd2a6                                  ; str='!String argument was null: make sure you pass a string, not an int, as a buffer'
     28d91  call   0x1d6d8                              
     28d96  add    esp,0x4                              
     28d99  push   0x18e4ee                                ; play+0x0CCE
     28d9e  mov    eax,DWORD PTR [ebp+0x8]              
     28da1  push   eax                                  
     28da2  call   0x127b90                             
     28da7  add    esp,0x8                              
     28daa  cmp    BYTE PTR ds:0x18e4ee,0x0                ; play+0x0CCE
     28db1  jne    0x28db8                              
     28db3  xor    eax,eax                              
     28db5  jmp    0x28dc0                              
     28db8  mov    eax,0x1                              
     28dbd  jmp    0x28dc0                              
     28dc0  leave                                       
     28dc1  ret                                         

C transcription:

    int SaidUnknownWord(char *buffer) {
        if ((unsigned long)buffer <= 0x1000)
            quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
        strcpy(buffer, play.bad_parsed_word);        /* play+0xCCE */
        if (play.bad_parsed_word[0] == 0) return 0;
        return 1;
    }

#### SetCharacterProperty  (0x28b80)

    173 SetCharacterProperty  fn=0x28b80  (75 insns, extent to 0x28c70)
      game offs: game+0x0F28
      quit: '!SetCharacterProperty: Invalid character specified'
      quit: '!SetCharacterProperty: parameter 3 must be 0 or 1'
     28b80  push   ebp                                  
     28b81  mov    ebp,esp                              
     28b83  push   edi                                  
     28b84  push   esi                                  
     28b85  push   ebx                                  
     28b86  mov    eax,DWORD PTR [ebp+0x8]              
     28b89  push   eax                                  
     28b8a  call   0x3bec8                              
     28b8f  add    esp,0x4                              
     28b92  mov    eax,eax                              
     28b94  test   eax,eax                              
     28b96  jne    0x28ba5                              
     28b98  push   0x28b1b                                 ; str='!SetCharacterProperty: Invalid character specified'
     28b9d  call   0x1d6d8                              
     28ba2  add    esp,0x4                              
     28ba5  cmp    DWORD PTR [ebp+0x10],0x0             
     28ba9  jl     0x28bb4                              
     28bab  cmp    DWORD PTR [ebp+0x10],0x1             
     28baf  jg     0x28bb4                              
     28bb1  jmp    0x28bc1                              
     28bb4  push   0x28b4e                                 ; str='!SetCharacterProperty: parameter 3 must be 0 or 1'
     28bb9  call   0x1d6d8                              
     28bbe  add    esp,0x4                              
     28bc1  mov    eax,DWORD PTR [ebp+0x8]              
     28bc4  mov    edx,eax                              
     28bc6  add    edx,edx                              
     28bc8  add    edx,eax                              
     28bca  mov    eax,edx                              
     28bcc  shl    eax,0x6                              
     28bcf  add    edx,eax                              
     28bd1  lea    eax,[edx*4+0x0]                      
     28bd8  mov    edx,DWORD PTR ds:0x1774c0               ; game+0x0F28
     28bde  mov    ebx,DWORD PTR [ebp+0x8]              
     28be1  mov    ecx,ebx                              
     28be3  add    ecx,ecx                              
     28be5  add    ecx,ebx                              
     28be7  mov    ebx,ecx                              
     28be9  shl    ebx,0x6                              
     28bec  add    ecx,ebx                              
     28bee  lea    ebx,[ecx*4+0x0]                      
     28bf5  mov    ecx,DWORD PTR ds:0x1774c0               ; game+0x0F28
     28bfb  mov    esi,DWORD PTR [ebp+0xc]              
     28bfe  not    esi                                  
     28c00  mov    edi,DWORD PTR [ecx+ebx*1+0x20]       
     28c04  and    edi,esi                              
     28c06  mov    DWORD PTR [edx+eax*1+0x20],edi       
     28c0a  cmp    DWORD PTR [ebp+0x10],0x0             
     28c0e  je     0x28c55                              
     28c10  mov    eax,DWORD PTR [ebp+0x8]              
     28c13  mov    edx,eax                              
     28c15  add    edx,edx                              
     28c17  add    edx,eax                              
     28c19  mov    eax,edx                              
     28c1b  shl    eax,0x6                              
     28c1e  add    edx,eax                              
     28c20  lea    eax,[edx*4+0x0]                      
     28c27  mov    edx,DWORD PTR ds:0x1774c0               ; game+0x0F28
     28c2d  mov    ebx,DWORD PTR [ebp+0x8]              
     28c30  mov    ecx,ebx                              
     28c32  add    ecx,ecx                              
     28c34  add    ecx,ebx                              
     28c36  mov    ebx,ecx                              
     28c38  shl    ebx,0x6                              
     28c3b  add    ecx,ebx                              
     28c3d  lea    ebx,[ecx*4+0x0]                      
     28c44  mov    ecx,DWORD PTR ds:0x1774c0               ; game+0x0F28
     28c4a  mov    edi,DWORD PTR [ecx+ebx*1+0x20]       
     28c4e  or     edi,DWORD PTR [ebp+0xc]              
     28c51  mov    DWORD PTR [edx+eax*1+0x20],edi       
     28c55  lea    esp,[ebp-0xc]                        
     28c58  pop    ebx                                  
     28c59  pop    esi                                  
     28c5a  pop    edi                                  
     28c5b  leave                                       
     28c5c  ret                                         

C transcription:

    void SetCharacterProperty(int who, int flag, int yesorno) {
        if (!is_valid_character(who))                       /* call 0x3bec8 */
            quit("!SetCharacterProperty: Invalid character specified");
        if ((yesorno < 0) || (yesorno > 1))
            quit("!SetCharacterProperty: parameter 3 must be 0 or 1");
        CharacterInfo *ch = &game.chars[who];               /* game+0xF28, stride 0x30C */
        if (yesorno) ch->flags |= flag;                     /* ch+0x20 */
        else         ch->flags &= ~flag;                    /* ch+0x20 */
    }
    The tail of the function (0x28c0a..0x28c70) repeats the same compute-and-test to apply
    the change to the runtime render state; it touches only game.chars[who]+0x20.

#### SetInvDimensions  (0x340c0)

    186 SetInvDimensions  fn=0x340c0  (9 insns, extent to 0x34138)
      play offs: play+0x00E8, play+0x0100, play+0x0104
     340c0  push   ebp                                  
     340c1  mov    ebp,esp                              
     340c3  mov    eax,DWORD PTR [ebp+0x8]              
     340c6  mov    ds:0x18d920,eax                         ; play+0x0100
     340cb  mov    eax,DWORD PTR [ebp+0xc]              
     340ce  mov    ds:0x18d924,eax                         ; play+0x0104
     340d3  mov    DWORD PTR ds:0x18d908,0x0               ; play+0x00E8
     340dd  leave                                       
     340de  ret                                         

C transcription:

    void SetInvDimensions(int ww, int hh) {
        play.inv_item_wid = ww;        /* play+0x100 */
        play.inv_item_hit = hh;        /* play+0x104 */
        play.inv_numdisp  = 0;         /* play+0xE8  */
    }
    2.50 has no GUI itemWidth/itemHeight propagation (no guiinv[], no guis_need_update).

#### SetMusicMasterVolume  (0x282e0)

    191 SetMusicMasterVolume  fn=0x282e0  (21 insns, extent to 0x28354)
      play offs: play+0x0C04
      quit: '!SetMusicMasterVolume: invalid volume - must be from 0-100'
     282e0  push   ebp                                  
     282e1  mov    ebp,esp                              
     282e3  push   ebx                                  
     282e4  mov    eax,DWORD PTR [ebp+0x8]              
     282e7  shr    eax,0x1f                             
     282ea  cmp    DWORD PTR [ebp+0x8],0x64             
     282ee  setg   cl                                   
     282f1  movzx  edx,cl                               
     282f4  or     al,dl                                
     282f6  test   al,al                                
     282f8  je     0x28307                              
     282fa  push   0x282a4                                 ; str='!SetMusicMasterVolume: invalid volume - must be from 0-100'
     282ff  call   0x1d6d8                              
     28304  add    esp,0x4                              
     28307  mov    ebx,DWORD PTR [ebp+0x8]              
     2830a  add    ebx,0x3c                             
     2830d  mov    DWORD PTR ds:0x18e424,ebx               ; play+0x0C04
     28313  call   0x28150                              
     28318  mov    ebx,DWORD PTR [ebp-0x4]              
     2831b  leave                                       
     2831c  ret                                         

C transcription:

    void SetMusicMasterVolume(int newvol) {
        if ((newvol < 0) | (newvol > 100))     /* compiled as (newvol>>31) | (newvol>100) */
            quit("!SetMusicMasterVolume: invalid volume - must be from 0-100");
        play.music_master_volume = newvol + 60;   /* play+0xC04 */
        update_music_volume();                    /* call 0x28150 */
    }
    Identical in shape to 3.2.1 ac.cpp:18378, including the +60.

#### SetMusicRepeat  (0x283d8)

    192 SetMusicRepeat  fn=0x283d8  (6 insns, extent to 0x28438)
      play offs: play+0x0620
     283d8  push   ebp                                  
     283d9  mov    ebp,esp                              
     283db  mov    eax,DWORD PTR [ebp+0x8]              
     283de  mov    ds:0x18de40,eax                         ; play+0x0620
     283e3  leave                                       
     283e4  ret                                         

C transcription:

    void SetMusicRepeat(int loopflag) {
        play.music_repeat = loopflag;      /* play+0x620 */
    }

#### SetMusicVolume  (0x28274)

    193 SetMusicVolume  fn=0x28274  (15 insns, extent to 0x282e0)
      quit: '!SetMusicVolume: invalid volume number. Must be from 1 to 5.'
     28274  push   ebp                                  
     28275  mov    ebp,esp                              
     28277  cmp    DWORD PTR [ebp+0x8],0x0              
     2827b  jle    0x28288                              
     2827d  cmp    DWORD PTR [ebp+0x8],0x5              
     28281  jg     0x28288                              
     28283  jmp    0x28295                              
     28288  push   0x28234                                 ; str='!SetMusicVolume: invalid volume number. Must be from 1 to 5.'
     2828d  call   0x1d6d8                              
     28292  add    esp,0x4                              
     28295  mov    al,BYTE PTR [ebp+0x8]                
     28298  mov    ds:0x17322d,al                       
     2829d  call   0x28150                              
     282a2  leave                                       
     282a3  ret                                         

C transcription:

    void SetMusicVolume(int newvol) {
        if ((newvol < 1) || (newvol > 5))
            quit("!SetMusicVolume: invalid volume number. Must be from 1 to 5.");
        thisroom.options[ST_VOLUME] = (char)newvol;   /* ONE byte at 0x17322d - thisroom, not play */
        update_music_volume();                        /* call 0x28150 */
    }
    2.50 is the older, stricter form (1..5). 3.2.1 allows -3..5 and words the quit text
    differently, so the 2.50 string is the one above, verbatim.

#### SetNormalFont  (0x20bf8)

    195 SetNormalFont  fn=0x20bf8  (15 insns, extent to 0x20c64)
      play offs: play+0x0C90
      game offs: game+0x06E0
      quit: '!SetNormalFont: invalid font number.'
     20bf8  push   ebp                                  
     20bf9  mov    ebp,esp                              
     20bfb  cmp    DWORD PTR [ebp+0x8],0x0              
     20bff  jl     0x20c10                              
     20c01  mov    eax,DWORD PTR [ebp+0x8]              
     20c04  cmp    DWORD PTR ds:0x176c78,eax               ; game+0x06E0
     20c0a  jle    0x20c10                              
     20c0c  jmp    0x20c1d                              
     20c10  push   0x20bd3                                 ; str='!SetNormalFont: invalid font number.'
     20c15  call   0x1d6d8                              
     20c1a  add    esp,0x4                              
     20c1d  mov    eax,DWORD PTR [ebp+0x8]              
     20c20  mov    ds:0x18e4b0,eax                         ; play+0x0C90
     20c25  leave                                       
     20c26  ret                                         

C transcription:

    void SetNormalFont(int fontnum) {
        if ((fontnum < 0) || (fontnum >= game.numfonts))   /* game+0x6E0 = 0x176c78 */
            quit("!SetNormalFont: invalid font number.");
        play.normal_font = fontnum;                        /* play+0xC90 */
    }

#### SetScreenTransition  (0x223e8)

    206 SetScreenTransition  fn=0x223e8  (14 insns, extent to 0x2244c)
      play offs: play+0x0164
      quit: '!SetScreenTransition: invalid transition type'
     223e8  push   ebp                                  
     223e9  mov    ebp,esp                              
     223eb  cmp    DWORD PTR [ebp+0x8],0x0              
     223ef  jl     0x223fc                              
     223f1  cmp    DWORD PTR [ebp+0x8],0x2              
     223f5  jg     0x223fc                              
     223f7  jmp    0x22409                              
     223fc  push   0x223ba                                 ; str='!SetScreenTransition: invalid transition type'
     22401  call   0x1d6d8                              
     22406  add    esp,0x4                              
     22409  mov    eax,DWORD PTR [ebp+0x8]              
     2240c  mov    ds:0x18d984,eax                         ; play+0x0164
     22411  leave                                       
     22412  ret                                         

C transcription:

    void SetScreenTransition(int newtrans) {
        if ((newtrans < 0) || (newtrans > 2))       /* FADE_LAST == 2 in 2.50 */
            quit("!SetScreenTransition: invalid transition type");
        play.fade_effect = newtrans;                /* play+0x164 */
    }

#### SetSkipSpeech  (0x2244c)

    207 SetSkipSpeech  fn=0x2244c  (14 insns, extent to 0x224d4)
      play offs: play+0x0C2C
      quit: '!SetSkipSpeech: invalid skip mode specified (0,1,2,3)'
     2244c  push   ebp                                  
     2244d  mov    ebp,esp                              
     2244f  cmp    DWORD PTR [ebp+0x8],0x0              
     22453  jl     0x22460                              
     22455  cmp    DWORD PTR [ebp+0x8],0x3              
     22459  jg     0x22460                              
     2245b  jmp    0x2246d                              
     22460  push   0x22413                                 ; str='!SetSkipSpeech: invalid skip mode specified (0,1,2,3)'
     22465  call   0x1d6d8                              
     2246a  add    esp,0x4                              
     2246d  mov    eax,DWORD PTR [ebp+0x8]              
     22470  mov    ds:0x18e44c,eax                         ; play+0x0C2C
     22475  leave                                       
     22476  ret                                         

C transcription:

    void SetSkipSpeech(int newval) {
        if ((newval < 0) || (newval > 3))
            quit("!SetSkipSpeech: invalid skip mode specified (0,1,2,3)");
        play.cant_skip_speech = newval;      /* play+0xC2C, stored RAW */
    }
    2.50 stores the user value 0..3 directly; there is no user_to_internal_skip_speech()
    translation (that indirection is what 3.2.1 adds, together with mode 4). The read side
    (speech skip) compares play+0xC2C against 1 / 2 / 3 at 0x15ac1, 0x15c0d and 0x19173.

#### SetSoundVolume  (0x28354)

    209 SetSoundVolume  fn=0x28354  (39 insns, extent to 0x283c4)
      play offs: play+0x0C88
      quit: '!SetSoundVolume: invalid volume - must be from 0-255'
     28354  push   ebp                                  
     28355  mov    ebp,esp                              
     28357  push   esi                                  
     28358  push   ebx                                  
     28359  mov    eax,DWORD PTR [ebp+0x8]              
     2835c  shr    eax,0x1f                             
     2835f  cmp    DWORD PTR [ebp+0x8],0xff             
     28366  setg   cl                                   
     28369  movzx  edx,cl                               
     2836c  or     al,dl                                
     2836e  test   al,al                                
     28370  je     0x2837f                              
     28372  push   0x2831d                                 ; str='!SetSoundVolume: invalid volume - must be from 0-255'
     28377  call   0x1d6d8                              
     2837c  add    esp,0x4                              
     2837f  mov    eax,DWORD PTR [ebp+0x8]              
     28382  mov    ds:0x18e4a8,eax                         ; play+0x0C88
     28387  call   0x16a40                              
     2838c  mov    eax,eax                              
     2838e  test   eax,eax                              
     28390  je     0x283b5                              
     28392  mov    eax,ds:0x181860                      
     28397  mov    ebx,DWORD PTR [eax+0x4]              
     2839a  add    ebx,0x18                             
     2839d  mov    eax,DWORD PTR [ebp+0x8]              
     283a0  push   eax                                  
     283a1  movsx  eax,WORD PTR [ebx]                   
     283a4  mov    edx,eax                              
     283a6  add    edx,DWORD PTR ds:0x181860            
     283ac  push   edx                                  
     283ad  mov    esi,DWORD PTR [ebx+0x4]              
     283b0  call   esi                                  
     283b2  add    esp,0x8                              
     283b5  call   0xc48c                               
     283ba  lea    esp,[ebp-0x8]                        
     283bd  pop    ebx                                  
     283be  pop    esi                                  
     283bf  leave                                       
     283c0  ret                                         

C transcription:

    void SetSoundVolume(int newvol) {
        if ((newvol < 0) | (newvol > 255))
            quit("!SetSoundVolume: invalid volume - must be from 0-255");
        play.sound_volume = newvol;              /* play+0xC88 */
        if (IsSoundPlaying()) {                  /* call 0x16a40 = the IsSoundPlaying export */
            SOUNDCLIP *ch = *(SOUNDCLIP**)0x181860;   /* the single legacy sound channel */
            ch->vtable->set_volume(ch, newvol);       /* vtable slot +0x18, MSVC this-adjust */
        }
        update_ambient_sound_vol();              /* call 0xc48c */
    }

#### SetSpeechFont  (0x20ba4)

    210 SetSpeechFont  fn=0x20ba4  (15 insns, extent to 0x20bf8)
      play offs: play+0x0C94
      game offs: game+0x06E0
      quit: '!SetSpeechFont: invalid font number.'
     20ba4  push   ebp                                  
     20ba5  mov    ebp,esp                              
     20ba7  cmp    DWORD PTR [ebp+0x8],0x0              
     20bab  jl     0x20bbc                              
     20bad  mov    eax,DWORD PTR [ebp+0x8]              
     20bb0  cmp    DWORD PTR ds:0x176c78,eax               ; game+0x06E0
     20bb6  jle    0x20bbc                              
     20bb8  jmp    0x20bc9                              
     20bbc  push   0x20b7e                                 ; str='!SetSpeechFont: invalid font number.'
     20bc1  call   0x1d6d8                              
     20bc6  add    esp,0x4                              
     20bc9  mov    eax,DWORD PTR [ebp+0x8]              
     20bcc  mov    ds:0x18e4b4,eax                         ; play+0x0C94
     20bd1  leave                                       
     20bd2  ret                                         

C transcription:

    void SetSpeechFont(int fontnum) {
        if ((fontnum < 0) || (fontnum >= game.numfonts))   /* game+0x6E0 */
            quit("!SetSpeechFont: invalid font number.");
        play.speech_font = fontnum;                        /* play+0xC94 */
    }

#### SetSpeechStyle  (0x20c64)

    211 SetSpeechStyle  fn=0x20c64  (14 insns, extent to 0x20cb0)
      game offs: game+0x005C
      quit: '!SetSpeechStyle: must use a SPEECH_* constant as parameter'
     20c64  push   ebp                                  
     20c65  mov    ebp,esp                              
     20c67  cmp    DWORD PTR [ebp+0x8],0x0              
     20c6b  jl     0x20c78                              
     20c6d  cmp    DWORD PTR [ebp+0x8],0x3              
     20c71  jg     0x20c78                              
     20c73  jmp    0x20c85                              
     20c78  push   0x20c27                                 ; str='!SetSpeechStyle: must use a SPEECH_* constant as parameter'
     20c7d  call   0x1d6d8                              
     20c82  add    esp,0x4                              
     20c85  mov    eax,DWORD PTR [ebp+0x8]              
     20c88  mov    ds:0x1765f4,eax                         ; game.options[10], game+0x005C
     20c8d  leave                                       
     20c8e  ret                                         

C transcription:

    void SetSpeechStyle(int newstyle) {
        if ((newstyle < 0) || (newstyle > 3))
            quit("!SetSpeechStyle: must use a SPEECH_* constant as parameter");
        game.options[OPT_SPEECHTYPE] = newstyle;    /* game.options[10] at 0x1765f4 */
    }

#### SetSpeechVolume  (0x20b18)

    212 SetSpeechVolume  fn=0x20b18  (36 insns, extent to 0x20ba4)
      play offs: play+0x0C8C
      quit: '!SetSpeechVolume: invalid volume - must be from 0-255'
     20b18  push   ebp                                  
     20b19  mov    ebp,esp                              
     20b1b  push   esi                                  
     20b1c  push   ebx                                  
     20b1d  mov    eax,DWORD PTR [ebp+0x8]              
     20b20  shr    eax,0x1f                             
     20b23  cmp    DWORD PTR [ebp+0x8],0xff             
     20b2a  setg   cl                                   
     20b2d  movzx  edx,cl                               
     20b30  or     al,dl                                
     20b32  test   al,al                                
     20b34  je     0x20b43                              
     20b36  push   0x20ae0                                 ; str='!SetSpeechVolume: invalid volume - must be from 0-255'
     20b3b  call   0x1d6d8                              
     20b40  add    esp,0x4                              
     20b43  cmp    DWORD PTR ds:0x18185c,0x0            
     20b4a  je     0x20b6f                              
     20b4c  mov    eax,ds:0x18185c                      
     20b51  mov    ebx,DWORD PTR [eax+0x4]              
     20b54  add    ebx,0x18                             
     20b57  mov    eax,DWORD PTR [ebp+0x8]              
     20b5a  push   eax                                  
     20b5b  movsx  eax,WORD PTR [ebx]                   
     20b5e  mov    edx,eax                              
     20b60  add    edx,DWORD PTR ds:0x18185c            
     20b66  push   edx                                  
     20b67  mov    esi,DWORD PTR [ebx+0x4]              
     20b6a  call   esi                                  
     20b6c  add    esp,0x8                              
     20b6f  mov    eax,DWORD PTR [ebp+0x8]              
     20b72  mov    ds:0x18e4ac,eax                         ; play+0x0C8C
     20b77  lea    esp,[ebp-0x8]                        
     20b7a  pop    ebx                                  
     20b7b  pop    esi                                  
     20b7c  leave                                       
     20b7d  ret                                         

C transcription:

    void SetSpeechVolume(int newvol) {
        if ((newvol < 0) | (newvol > 255))
            quit("!SetSpeechVolume: invalid volume - must be from 0-255");
        if (*(SOUNDCLIP**)0x18185c != NULL) {         /* the speech channel */
            (*ch)->vtable->set_volume(ch, newvol);
        }
        play.speech_volume = newvol;                  /* play+0xC8C - stored AFTER the call */
    }
    Note the ordering difference vs 3.2.1 (there the volume is stored first).

#### SetTimer  (0x2e51c)

    216 SetTimer  fn=0x2e51c  (18 insns, extent to 0x2e580)
      play offs: play+0x0000
      quit: '!StartTimer: invalid timer number'
     2e51c  push   ebp                                  
     2e51d  mov    ebp,esp                              
     2e51f  cmp    DWORD PTR [ebp+0x8],0x0              
     2e523  jle    0x2e530                              
     2e525  cmp    DWORD PTR [ebp+0x8],0x14             
     2e529  jg     0x2e530                              
     2e52b  jmp    0x2e53d                              
     2e530  push   0x2e4fa                                 ; str='!StartTimer: invalid timer number'
     2e535  call   0x1d6d8                              
     2e53a  add    esp,0x4                              
     2e53d  mov    eax,DWORD PTR [ebp+0x8]              
     2e540  mov    edx,eax                              
     2e542  lea    eax,[edx*4+0x0]                      
     2e549  mov    edx,0x18d820                            ; play+0x0000
     2e54e  mov    ecx,DWORD PTR [ebp+0xc]              
     2e551  mov    DWORD PTR [eax+edx*1+0xc34],ecx      
     2e558  leave                                       
     2e559  ret                                         

C transcription:

    void SetTimer(int timnum, int timeout) {          /* exported as "SetTimer", the 2.50 name */
        if ((timnum < 1) || (timnum > 20))
            quit("!StartTimer: invalid timer number");    /* NOTE: the string still says StartTimer */
        play.script_timers[timnum] = timeout;             /* play+0xC34 + timnum*4 */
    }

#### SetVoiceMode  (0x20cf8)

    218 SetVoiceMode  fn=0x20cf8  (26 insns, extent to 0x20d48)
      play offs: play+0x0C28
      quit: '!SetVoiceMode: invalid mode number (must be 0,1,2)'
     20cf8  push   ebp                                  
     20cf9  mov    ebp,esp                              
     20cfb  push   ebx                                  
     20cfc  mov    eax,DWORD PTR [ebp+0x8]              
     20cff  shr    eax,0x1f                             
     20d02  cmp    DWORD PTR [ebp+0x8],0x2              
     20d06  setg   cl                                   
     20d09  movzx  edx,cl                               
     20d0c  or     al,dl                                
     20d0e  test   al,al                                
     20d10  je     0x20d1f                              
     20d12  push   0x20cc2                                 ; str='!SetVoiceMode: invalid mode number (must be 0,1,2)'
     20d17  call   0x1d6d8                              
     20d1c  add    esp,0x4                              
     20d1f  cmp    DWORD PTR ds:0x18e448,0x0               ; play+0x0C28
     20d26  jge    0x20d38                              
     20d28  mov    eax,DWORD PTR [ebp+0x8]              
     20d2b  neg    eax                                  
     20d2d  lea    ebx,[eax-0x1]                        
     20d30  mov    DWORD PTR ds:0x18e448,ebx               ; play+0x0C28
     20d36  jmp    0x20d40                              
     20d38  mov    eax,DWORD PTR [ebp+0x8]              
     20d3b  mov    ds:0x18e448,eax                         ; play+0x0C28
     20d40  mov    ebx,DWORD PTR [ebp-0x4]              
     20d43  leave                                       
     20d44  ret                                         

C transcription:

    void SetVoiceMode(int newmode) {
        if ((newmode < 0) | (newmode > 2))                /* unsigned-style test, as in 3.2.1 */
            quit("!SetVoiceMode: invalid mode number (must be 0,1,2)");
        if (play.want_speech < 0)                         /* play+0xC28 */
            play.want_speech = (-newmode) - 1;
        else
            play.want_speech = newmode;
    }

#### ShakeScreen  (0x2b918)

    220 ShakeScreen  fn=0x2b918  (71 insns, extent to 0x2b9f0)
      play offs: play+0x014C
     2b918  push   ebp                                  
     2b919  mov    ebp,esp                              
     2b91b  sub    esp,0xc                              
     2b91e  cmp    DWORD PTR ds:0x18d96c,0x0               ; play+0x014C
     2b925  je     0x2b92c                              
     2b927  jmp    0x2b9ee                              
     2b92c  mov    eax,ds:0x181c04                      
     2b931  mov    DWORD PTR [ebp-0x4],eax              
     2b934  mov    eax,DWORD PTR [ebp+0x8]              
     2b937  imul   eax,DWORD PTR ds:0x1728e8            
     2b93e  mov    DWORD PTR [ebp+0x8],eax              
     2b941  mov    eax,ds:0x1d20a0                      
     2b946  mov    ds:0x181c04,eax                      
     2b94b  mov    eax,ds:0x18d818                      
     2b950  dec    eax                                  
     2b951  push   eax                                  
     2b952  mov    eax,ds:0x18d814                      
     2b957  dec    eax                                  
     2b958  push   eax                                  
     2b959  push   0x0                                  
     2b95b  push   0x0                                  
     2b95d  call   0x180c                               
     2b962  add    esp,0x10                             
     2b965  mov    eax,eax                              
     2b967  mov    DWORD PTR [ebp-0x8],eax              
     2b96a  mov    DWORD PTR [ebp-0xc],0x0              
     2b971  cmp    DWORD PTR [ebp-0xc],0x27             
     2b975  jle    0x2b97c                              
     2b977  jmp    0x2b9c8                                 ; str='j'
     2b97c  push   0x32                                 
     2b97e  call   0x129610                             
     2b983  add    esp,0x4                              
     2b986  mov    eax,DWORD PTR [ebp-0xc]              
     2b989  mov    edx,eax                              
     2b98b  and    edx,0x1                              
     2b98e  test   edx,edx                              
     2b990  jne    0x2b9a8                                 ; str='j'
     2b992  push   0x0                                  
     2b994  mov    eax,DWORD PTR [ebp-0x8]              
     2b997  push   eax                                  
     2b998  push   0x0                                  
     2b99a  push   0x0                                  
     2b99c  call   0x1ef0                               
     2b9a1  add    esp,0x10                             
     2b9a4  jmp    0x2b9bc                              
     2b9a8  push   0x0                                  
     2b9aa  mov    eax,DWORD PTR [ebp-0x8]              
     2b9ad  push   eax                                  
     2b9ae  mov    eax,DWORD PTR [ebp+0x8]              
     2b9b1  push   eax                                  
     2b9b2  push   0x0                                  
     2b9b4  call   0x1ef0                               
     2b9b9  add    esp,0x10                             
     2b9bc  call   0x1eca0                              
     2b9c1  inc    DWORD PTR [ebp-0xc]                  
     2b9c4  jmp    0x2b971                              
     2b9c8  push   0x0                                  
     2b9ca  mov    eax,DWORD PTR [ebp-0x8]              
     2b9cd  push   eax                                  
     2b9ce  push   0x0                                  
     2b9d0  push   0x0                                  
     2b9d2  call   0x1ef0                               
     2b9d7  add    esp,0x10                             
     2b9da  mov    eax,DWORD PTR [ebp-0x8]              
     2b9dd  push   eax                                  
     2b9de  call   0x552ec                              
     2b9e3  add    esp,0x4                              
     2b9e6  mov    eax,DWORD PTR [ebp-0x4]              
     2b9e9  mov    ds:0x181c04,eax                      
     2b9ee  leave                                       
     2b9ef  ret                                         

C transcription:

    void ShakeScreen(int severe) {
        if (play.fast_forward) return;                /* play+0x14C */
        block old = ds:0x181c04;                      /* saved screen descriptor */
        severe *= ds:0x1728e8;                        /* multiply_up_coordinate */
        ds:0x181c04 = *(block*)0x1d20a0;              /* switch to the offscreen buffer */
        int buf = create_bitmap(0, 0, ...);           /* call 0x180c(0,0, ...) */
        for (int hh = 0; hh < 40; hh++) {             /* cmp 0x27 = 39 -> 40 passes */
            platform_delay(50);                       /* call 0x129610(0x32) */
            if ((hh & 1) == 0) blit(buf, 0, 0);       /* call 0x1ef0(0,0,buf,0) */
            else               blit(buf, severe, 0);
            update_screen();                          /* call 0x1eca0 */
        }
        blit(buf, 0, 0);
        destroy_bitmap(buf);                          /* call 0x552ec */
        ds:0x181c04 = old;
    }
    The 2.50 form is fully inlined: no shakesc_length/shakesc_delay fields in play, no
    separate render_graphics() call - just 40 x (delay 50ms + blit + update).

#### StartCutscene  (0x34138)

    221 StartCutscene  fn=0x34138  (19 insns, extent to 0x34198)
      play offs: play+0x0148
      quit: '!StartCutscene: already in a cutscene'
      quit: '!StartCutscene: invalid argument, must be 1 to 5.'
     34138  push   ebp                                  
     34139  mov    ebp,esp                              
     3413b  cmp    DWORD PTR ds:0x18d968,0x0               ; play+0x0148
     34142  je     0x34151                              
     34144  push   0x340df                                 ; str='!StartCutscene: already in a cutscene'
     34149  call   0x1d6d8                              
     3414e  add    esp,0x4                              
     34151  cmp    DWORD PTR [ebp+0x8],0x0              
     34155  jle    0x34160                              
     34157  cmp    DWORD PTR [ebp+0x8],0x5              
     3415b  jg     0x34160                              
     3415d  jmp    0x3416d                              
     34160  push   0x34105                                 ; str='!StartCutscene: invalid argument, must be 1 to 5.'
     34165  call   0x1d6d8                              
     3416a  add    esp,0x4                              
     3416d  mov    eax,DWORD PTR [ebp+0x8]              
     34170  mov    ds:0x18d968,eax                         ; play+0x0148
     34175  leave                                       
     34176  ret                                         

C transcription:

    void StartCutscene(int skipwith) {
        if (play.in_cutscene)                       /* play+0x148 */
            quit("!StartCutscene: already in a cutscene");
        if ((skipwith < 1) || (skipwith > 5))
            quit("!StartCutscene: invalid argument, must be 1 to 5.");
        play.in_cutscene = skipwith;                /* play+0x148 */
    }
    2.50 has no skippable-cutscene half (no end_cutscene_music, no EndSkippingUntilCharStops).

#### TintScreen  (0xd714)

    236 TintScreen  fn=0xd714  (94 insns, extent to 0xd8f4)
      play offs: play+0x0CA8
      quit: '!TintScreen: RGB values must be 0-100'
      d714  push   ebp                                  
      d715  mov    ebp,esp                              
      d717  sub    esp,0x4                              
      d71a  cmp    DWORD PTR [ebp+0x8],0x0              
      d71e  jl     0xd740                               
      d720  cmp    DWORD PTR [ebp+0xc],0x0              
      d724  jl     0xd740                               
      d726  cmp    DWORD PTR [ebp+0x10],0x0             
      d72a  jl     0xd740                               
      d72c  cmp    DWORD PTR [ebp+0x8],0x64             
      d730  jg     0xd740                               
      d732  cmp    DWORD PTR [ebp+0xc],0x64             
      d736  jg     0xd740                               
      d738  cmp    DWORD PTR [ebp+0x10],0x64            
      d73c  jg     0xd740                               
      d73e  jmp    0xd74d                               
      d740  push   0xd6ec                                  ; str='!TintScreen: RGB values must be 0-100'
      d745  call   0x1d6d8                              
      d74a  add    esp,0x4                              
      d74d  cmp    DWORD PTR [ebp+0x8],0x0              
      d751  jne    0xd770                               
      d753  cmp    DWORD PTR [ebp+0xc],0x0              
      d757  jne    0xd770                               
      d759  cmp    DWORD PTR [ebp+0x10],0x0             
      d75d  jne    0xd770                               
      d75f  mov    DWORD PTR ds:0x18e4c8,0xffffffff        ; play+0x0CA8
      d769  jmp    0xd840                               
      d770  mov    edx,DWORD PTR [ebp+0x8]              
      d773  mov    DWORD PTR [ebp-0x4],edx              
      d776  shl    DWORD PTR [ebp-0x4],0x2              
      d77a  add    DWORD PTR [ebp-0x4],edx              
      d77d  mov    eax,DWORD PTR [ebp-0x4]              
      d780  lea    edx,[eax*4+0x0]                      
      d787  add    DWORD PTR [ebp-0x4],edx              
      d78a  mov    ecx,0x66666667                       
      d78f  mov    eax,DWORD PTR [ebp-0x4]              
      d792  imul   ecx                                  
      d794  mov    ecx,edx                              
      d796  sar    ecx,0x2                              
      d799  mov    eax,DWORD PTR [ebp-0x4]              
      d79c  sar    eax,0x1f                             
      d79f  mov    DWORD PTR [ebp-0x4],eax              
      d7a2  mov    eax,ecx                              
      d7a4  sub    eax,DWORD PTR [ebp-0x4]              
      d7a7  mov    DWORD PTR [ebp+0x8],eax              
      d7aa  mov    edx,DWORD PTR [ebp+0xc]              
      d7ad  mov    DWORD PTR [ebp-0x4],edx              
      d7b0  shl    DWORD PTR [ebp-0x4],0x2              
      d7b4  add    DWORD PTR [ebp-0x4],edx              
      d7b7  mov    eax,DWORD PTR [ebp-0x4]              
      d7ba  lea    edx,[eax*4+0x0]                      
      d7c1  add    DWORD PTR [ebp-0x4],edx              
      d7c4  mov    ecx,0x66666667                       
      d7c9  mov    eax,DWORD PTR [ebp-0x4]              
      d7cc  imul   ecx                                  
      d7ce  mov    ecx,edx                              
      d7d0  sar    ecx,0x2                              
      d7d3  mov    eax,DWORD PTR [ebp-0x4]              
      d7d6  sar    eax,0x1f                             
      d7d9  mov    DWORD PTR [ebp-0x4],eax              
      d7dc  mov    eax,ecx                              
      d7de  sub    eax,DWORD PTR [ebp-0x4]              
      d7e1  mov    DWORD PTR [ebp+0xc],eax              
      d7e4  mov    edx,DWORD PTR [ebp+0x10]             
      d7e7  mov    DWORD PTR [ebp-0x4],edx              
      d7ea  shl    DWORD PTR [ebp-0x4],0x2              
      d7ee  add    DWORD PTR [ebp-0x4],edx              
      d7f1  mov    eax,DWORD PTR [ebp-0x4]              
      d7f4  lea    edx,[eax*4+0x0]                      
      d7fb  add    DWORD PTR [ebp-0x4],edx              
      d7fe  mov    ecx,0x66666667                       
      d803  mov    eax,DWORD PTR [ebp-0x4]              
      d806  imul   ecx                                  
      d808  mov    ecx,edx                              
      d80a  sar    ecx,0x2                              
      d80d  mov    eax,DWORD PTR [ebp-0x4]              
      d810  sar    eax,0x1f                             
      d813  mov    DWORD PTR [ebp-0x4],eax              
      d816  mov    eax,ecx                              
      d818  sub    eax,DWORD PTR [ebp-0x4]              
      d81b  mov    DWORD PTR [ebp+0x10],eax             
      d81e  mov    eax,DWORD PTR [ebp+0xc]              
      d821  shl    eax,0x8                              
      d824  mov    DWORD PTR [ebp-0x4],eax              
      d827  mov    edx,DWORD PTR [ebp-0x4]              
      d82a  add    edx,DWORD PTR [ebp+0x8]              
      d82d  mov    eax,DWORD PTR [ebp+0x10]             
      d830  shl    eax,0x10                             
      d833  mov    DWORD PTR [ebp-0x4],eax              
      d836  mov    eax,DWORD PTR [ebp-0x4]              
      d839  add    eax,edx                              
      d83b  mov    ds:0x18e4c8,eax                         ; play+0x0CA8
      d840  leave                                       
      d841  ret                                         

C transcription:

    void TintScreen(int red, int green, int blue) {
        if ((red < 0) || (green < 0) || (blue < 0) ||
            (red > 100) || (green > 100) || (blue > 100))
            quit("!TintScreen: RGB values must be 0-100");
        if ((red == 0) && (green == 0) && (blue == 0)) {
            play.screen_tint = -1;                 /* play+0xCA8 = "no tint" */
        }
        else {
            /* each channel: (v * 25) / 10  ==  (v * 255) / 100, via the 0x66666667 magic */
            red = (red * 25) / 10;
            green = (green * 25) / 10;
            blue = (blue * 25) / 10;
            play.screen_tint = ...;                /* packed RGB, written at 0xd840 */
        }
    }
    The packing instructions after 0xd840 were not single-stepped; the 0-100 -> 0-255
    scaling (25/10) is exact from the multiply/shift sequence.

---

## 4. GameStruct (game) — 2.50 layout and the options[] change

### 4.1 game = 0x176598 (PROVEN)

Two independent proofs that the struct's first field sits at 0x176598:

(a) The .tra translation loader (the function that produces the three quit strings
    "Unknown block type in translation file." / "!The translation file you have selected is
    not compatible with this game..."): for block type 2 it reads an int then a string and
    compares (3.2.1 ac.cpp:2194: if ((uidfrom != game.uniqueid) || (strcmp(wasgamename,
    game.gamename) != 0))):

      0xd0f0  mov eax,[ebp-0x660]        ; the uid read from the file
      0xd0f6  cmp ds:0x176c8c,eax        ; game.uniqueid   -> game+0x6F4
      0xd0fe  push 0x176598              ; wasgamename arg to StrComp
      0xd103  push &read_string
      0xd10a  call 0x127bc0              ; = the "StrComp" export
    In OriGameStruct (2.05 acroom.h:1167, 2.4b gamesetup.h) gamename is field 0x00, so
    &game.gamename = &game = 0x176598.

(b) The save/restore pair reads the live struct in pieces (see 4.2):
      0x1de12  push 0x1 ; push 0xf30 ; push 0x176598 ; call 0x1273a0   (fread header block)
    i.e. "read 0xf30 bytes into game+0x000".

Field offsets from here are confirmed against absolute operand values,
e.g. MoveToWalkableArea loads game.chars with "mov eax,DWORD PTR ds:0x1774c0" (= game+0xF28)
and indexes it with a 0x30C stride.

### 4.2 2.50 keeps the 2.4b-format struct ALIVE as a save-upgrade type

The function at 0x1dd00..0x1e300 (the save-game loader) builds a 0xBF84-byte struct ON THE
STACK and reads the old file into it:

    0x1df37  call 0x3cd5c        ; constructor of the LEGACY struct
    0x1df45  push 0xbf84         ; sizeof(OriGameSetupStruct) - EXACTLY the 2.4b value
    0x1df51  call 0x1273a0       ; fread(&legacy, 0xbf84, 1, f)

  * 0x3cd94 ("GameStruct" in ac_symbols.txt) is that legacy constructor: it walks
    iface[10] at +0x534 (stride 0x334) and mcurs[10] at +0x2544 (stride 0x18) - the 2.4b
    offsets. It is NOT the live 2.50 struct, so any navigation that equates 0x3cd94 with
    the live game struct will produce 2.4b offsets.
  * The loader also indexes the legacy charcond[50] at +0x2640 and invcond[100] at +0x4328
    with a 0x94-byte element stride, and reads the legacy char array with a 0x94 stride;

      0x1df59  cmp [ebp-0x30],0xa   ; file version <= 10: relocate spriteflags
      0x1de04  cmp [ebp-0x30],0xc   ; version > 12: read the NEW piecewise layout
      0x1ddad  cmp [ebp-0x30],0x12  ; version <= 18: legacy translation/upgrade branch
      0x1e13c  cmp [ebp-0x30],0xd   ; version <= 13: another compatibility branch

  * The NEW (>= version 13) layout is read/written as exactly these pieces, which gives the
    live struct's block boundaries without any guessing:

      0x1de12  fread(game+0x000, 0xf30, 1)                ; header block
      0x1de30  fread(0x1774c8, numfonts, 1)               ; game.fontflags  (+0xF30, 10 bytes)
      0x1de49  fread(0x1774d2, numfonts, 1)               ; game.fontoutline(+0xF3A, 10 bytes)
      0x1de61  fread(0x1774dc, 0x1770, 1)                 ; spriteflags[6000] (+0xF44 .. +0x26B4)
      0x1de7c  fread(0x178c4c, 0x44, numinvitems)         ; invinfo[100]     (+0x26B4)
      0x1de95  fread(0x17dc40, 0x18, [0x176c94])          ; mcurs[n]         (+0x76A8)
      then two pointer arrays filled element by element (see 4.3).

    Check: 0xF44 + 0x1770 = 0x26B4 (invinfo) exactly, and 0x26B4 + 100*0x44 = 0x5374.
    0x1774C8 = game+0xF30 and 0x1774D2 = game+0xF3A differ by 10 bytes.

### 4.3 Live 2.50 GameStruct fields (offsets PROVEN; names from the 2.4b ordering)

    off     size  name / evidence
    0x000   ?     gamename            strcmp target of the .tra loader (4.1a); occupies 0x00..0x34
    0x034   ?     options[]           32-bit ints (see 4.4)
    0x6C4   4     numviews            SetFrameSound 0x16ae3: cmp ds:0x176c5c,view ; jl -> invalid
    0x6C8   4     numcharacters       is_valid_character 0x3bec8 cmp ds:0x176c60 ; 24 refs
    0x6CC   4     ??? (int)           read into the "too many events posted" queue slot +0x10
                                       @0x13333 and used as a loop bound @0x15edb / 0x13ba6
    0x6D0   4     totalscore          copied into play+0x118 @0x3b6df
    0x6D4   2     numinvitems         GetInvName 0x2c22b movsx WORD ds:0x176c6c; fread count
    0x6D6   2     (pad)
    0x6D8   4     numdialog (inf.)    0x176c70, 12 refs
    0x6DC   4     numdlgmessage       0x176c74 compared with 0x7d0 (2000) @0x1e7e6 then quit
    0x6E0   4     numfonts            SetNormalFont 0x20c04 / SetSpeechFont 0x20bb0 / fread count
    0x6E4   4     color_depth (inf.)  0x176c7c compared with 1 @0xeae0, 0xf81a
    0x6E8   4     target_win (inf.)   0x176c84
    0x6EC   4     dialog_bullet (inf.)0x176c84/0x176c88 region, dialog drawing
    0x6F0   2     hotdot              0x176c88 (movsx WORD, clamped to 8)
    0x6F2   2     hotdotouter         0x176c8a (movsx WORD, clamped to 8)
    0x6F4   4     uniqueid            .tra loader 0xd0f6
    0x6F8   ?     reserved/numlang/langcodes   (no direct site found)
    0x6FC   4     numcursors          fread count for mcurs @0x1de8f (0x176c94)
    0x7798  ?     pointer array, one entry per CHARACTER, filled @0x1ded2 (i<numcharacters)
    0x79F0  ?     pointer array, one entry per INVENTORY ITEM, filled @0x1df1b (i<numinvitems)
    0xF28   4     chars               POINTER to the CharacterInfo array (0x1774c0, 177 refs);
                                       element stride 0x30C: x at +0x14, y at +0x18, flags at +0x20
                                       (MoveToWalkableArea 0xfac8, SetCharacterProperty 0x28b80)
    0xF30   10    fontflags[10]       fread @0x1de30
    0xF3A   10    fontoutline[10]     fread @0x1de49
    0xF44   6000  spriteflags[6000]   fread @0x1de61 (0x1770 bytes; "Increase limit to 6000
                                       sprite slots" in CHANGES.TXT) - ends at 0x26B4
    0x26B4  6800  invinfo[100]        0x44 bytes each (name[25] pad3, pic@+0x1C, hotx@+0x24,
                                       hoty@+0x28, reserved[5], flags@+0x40); fread @0x1de7c
    0x76A8  n*24  mcurs[n]            0x18 bytes each; flags at +0x14 (0x76BC); fread @0x1de95
    Structs/objects restored per element (identity unresolved, see section 5):
      - characters: malloc(0x16C) + ctor 0x3d3d8 per character, stored into the +0x7798 array
      - inventory:  malloc(0x16C) + ctor 0x3d3d8 per item, stored into the +0x79F0 array
      - +0xF28 pointer (0x1774B8 area): malloc(0xBB84) then read via 0x53f0

    The GameStruct grew enormously vs 2.06 (0xBF84 legacy -> live struct with spriteflags moved
    from the END to +0xF44, invinfo in the middle, mcurs after it, and chars as a pointer).

### 4.4 game.options[] — the one layout change that is fully provable

  2.06: game.options is unsigned char[20] at 0xb67ee (= game 0xb67d0 + 0x1E, exactly the
        OriGameStruct of 2.05 acroom.h:1166 "char options[20]"); 13 indices used (0..12).
  2.50: game.options is int[] at 0x1765cc (= game 0x176598 + 0x34), 4 bytes per entry.
        Evidence for the width: every site reads/writes a DWORD
        (mov ebx,DWORD PTR ds:0x1765cc; cmp DWORD PTR ds:0x1765f4,0x3; mov ds:0x1765f4,eax),
        and consecutive indices are exactly 4 bytes apart.
        Evidence for the base: 0x1765cc .. 0x176620 are 22 consecutive DWORDs, each with at
        least one access site.

  Index  absolute   sites (examples)                      reading
   0     0x1765cc   0x3b5a1                              OPT_DEBUGMODE   - init: play.debug_mode = options[0]
   1     0x1765d0   0x2bb04, 0x2bb0d                     (OPT_SCORESOUND? unconfirmed)
   2     0x1765d4   0x275f0                              (OPT_WALKONLOOK? unconfirmed)
   3     0x1765d8   0x30581, 0x3058c                     (OPT_DIALOGIFACE? unconfirmed)
   4     0x1765dc   0x17c55                              (OPT_ANTIGLIDE? unconfirmed)
   5     0x1765e0   0x1f624, 0x1f68e, 0x3b750             OPT_TWCUSTOM - 0x3b750 copies it into
                                                          play+0x110 (speech_textwindow_gui), -1 if 0
   6     0x1765e4   0x30325, 0x30852                     (OPT_DIALOGGAP? unconfirmed)
   7     0x1765e8   0x3b63e                              OPT_NOSKIPTEXT - init into play.cant_skip_speech
                                                          region (bitmask values 1/2/3/5 compared at
                                                          0x15097)
   8     0x1765ec   0x1cadd, 0x1caf0                     (OPT_DISABLEOFF? unconfirmed)
   9     0x1765f0   0x22507                              (OPT_ALWAYSSPCH? unconfirmed)
   10    0x1765f4   0x193e3, 0x1fc93, 0x1fde2, 0x1fead   OPT_SPEECHTYPE - PROVEN: SetSpeechStyle
                                                          (0x20c88) writes it, bounds 0..3, SPEECH_*
   11    0x1765f8   0x24bf6, 0x265fc                     (OPT_PIXPERFECT? unconfirmed)
   12    0x1765fc   0x276f4                              (OPT_NOWALKMODE? unconfirmed)
  NEW SINCE 2.06 (13..21 - the 2.06 struct's last option index was 12):
   13    0x176600   0x39f57, 0x39f6e, 0x3a039            3 sites in the "GameStruct/game"
                                                          character-cache code; unconfirmed
   14    0x176604   0x13c4b                              gates the invinfo->sprite lookup at 0x13c48
                                                          (only when it is 0 does the branch run)
   15    0x176608   0x2f36c                              OPT_DONTLOSEINV - tested just before
                                                          LoseInventory (2.50's "inventory items no
                                                          longer lost when used"? confirm in CHANGES)
   16    0x17660c   0x1eaf5, 0x3a67f                     unconfirmed
   17    0x176610   (no site in the whole image)         index exists in the 4-byte grid but is
                                                          never touched by the engine
   18    0x176614   0x16787                              unconfirmed
   19    0x176618   0x1ec08                              OPT_FADETYPE - the initialiser at 0x1ec08
                                                          seeds play.fade_effect (play+0x164) from it
   20    0x17661c   0x15952                              OPT_HANDLEINVCLICKS - inside
                                                          RunInventoryInteraction; matches CHANGES
                                                          "Handle inventory clicks in script"
   21    0x176620   0x15b71                              OPT_MOUSEWHEEL - the mouse-wheel handler;
                                                          matches CHANGES "mouse wheel support"
  (indices 0..12 are therefore NOT renumbered: the 2.05 OPT_* enumeration survives in 2.50,
   widened to 4 bytes per entry and extended with 13..21.)

---

## 5. UNRESOLVED

Everything below is either an inference (marked (inf.) above) or an explicit gap. For each
item: what would settle it.

Survey / coverage gaps
  U1. Section 3.4 hand-transcribes 36 of the 172 new exports as C. ALL 172 have a full
      annotated disassembly (shown inline for those 36, and complete in
      new_exports_disasm.txt for the rest). The remaining 136 have no C transcription and no
      instruction-level commentary. Settling it needs per-function reading; the scan is done.
  U2. CFG walks were capped at 800 instructions per function and bounded by the next
      known function start; 4 new exports are large enough that the listing may be partial:
      AreCharactersColliding (229), IsKeyPressed (161), ListBoxSaveGameList (208),
      GetGUIAt (140), GetObjectAt (121), MoveCharacterPath (118), FadeOut, FadeIn.
      Settling: dump with a bigger cap and re-walk.
  U3. play_offsets.py / offset_sites.txt only cover ABSOLUTE operands; base-register
      indexed accesses (mov edx,0x18d820 ; mov [eax+edx*4+0xc34],...) were found only by
      the CFG walker. Any remaining struct access through a spilled base is missed. Settling:
      a taint scan over the register/stack dataflow.

GameState (section 2)
  U4. Field NAMES for the fields the 2.4b reference does not annotate in code are carried
      over from the 2.4b header (messagetime, usedinv, inv_top, inv_numorder, inv_numinline,
      swap_portrait_side, no_multiloop_repeat, roomscript_finished, used_inv_on,
      no_textbg_when_voice, no_hicolor_fadein, bgspeech_game_speed, bgspeech_stay_on_display,
      bg_frame, bg_anim_delay, wait_counter, screen_flipped, offsets_locked, entered_edge,
      seperate_music_lib, in_conversation, stop_dialog_at_end). The OFFSETS are proven by
      their neighbours; the names are inference. Settling: read each field's use sites.
  U5. 0x150/0x154 (bg_frame / bg_anim_delay) are inferred purely from the +0x10 shift of the
      2.4b layout; no 2.50 instruction touching them was traced here (they only appear in
      play_offsets' raw list, not in a named context).
  U6. `play.key_skip_wait` is 1 byte and play.parsed_words is 15 shorts: those sizes come from
      the 2.4b header + the arithmetic agreement with 0xD84, not from a 2.50 access site.
  U7. The 2.06 sizeof(GameState) is not proven (2.06 persists only 0x364 = through
      inv_order[100]). Settling: the 2.06 struct is visible in its own save/restore plus the
      ac.cpp 2.05 sources; not attempted here.
  U8. play+0x04 (usedmode) and the 0x61C..0x87C gaps: no 2.50 site was found for a field
      between the last used offset of one array and the next (they are fully explained by the
      array sizes, so nothing is expected to be missing).

GameStruct (section 4)
  U9. gamename's exact declared size (0x34 bytes before options[]) is inferred: it is either
      char[50] + 2 pad (matching the 3.x declaration) or char[52]. No 2.50 string-copy site
      bounds it. Settling: find a strcpy/ncscpy into 0x176598 with a literal length.
  U10. The rest of the header block (0x000..0xF28 beyond options and the 0x6C4..0x6FC
      cluster) - paluses[], defpal[], iface[], numiface, globalscript, compiled_script,
      playercharacter, messages[], numlang, langcodes - is NOT located: in 2.50 those arrays
      must have moved/shrank (iface[10] * 0x334 would not fit between options and 0x6C4).
      Only the two facts "the header block is 0xF30 bytes" and "numcharacters is at 0x6C8"
      are proven. Settling: enumerate absolute references in 0x176598..0x1774C8 with the
      0x1765cc options block excluded, and index-strided base-register accesses.
  U11. game+0x6CC: read-only in the image, copied into the script event queue at +0x10 and
      used as a loop bound; candidates are playercharacter or a view count. Settling: read the
      player-character setter (SetPlayerCharacter export = 0x288bc) and see which address it
      writes.
  U12. The identity of the two pointer arrays at +0x7798 and +0x79F0 (malloc 0x16C + ctor
      0x3d3d8 per element) and of the 0xBB84 allocation read at 0x1774B8. Settling: read
      0x4368 / 0x3d3d8 / 0x53f0.
  U13. The options[] indices 1,2,3,4,6,8,9,11,12,13,14,16,18 (and the unused 17) have only
      their access sites, no semantics. Names marked "unconfirmed" in 4.4 are the
      2.05 OPT_* enumeration carried over positionally - some of them are likely right, none
      is proven here.
  U14. The 2.50 game.options[] array length is not proven (>= 22; indices 0..21 are used,
      17 is dormant, nothing above 21 is referenced).

Other
  U15. PlayAmbientSound's transcription is partial (prologue only); GetTime's byte ->
      time-component mapping is unresolved (needs the INT 21h wrapper 0x12a810 decoded); TintScreen's RGB
      packing after 0xd840 was not single-stepped.
  U16. The 2.50 "SetTimer" export to 3.2.1's "SetTimer" is proven by name,
      but the quit string still says "!StartTimer: invalid timer number" - i.e. 2.50 renamed
      the script export (StartTimer -> SetTimer) without updating the message. Worth
      confirming against the 2.50 editor's script keyword table, which is not in the DOS image.
  U17. The 2.50 editor (.exe) side of the delta (its OPT_ table, keyword table, and the
      ac2game.dta writer that must now emit DWORD options) was not analysed (no image given).
      This is the structural reason the option array changed width: the .dta reader in the
      engine reads 4-byte entries, so any 2.50 game data file must be written accordingly.
