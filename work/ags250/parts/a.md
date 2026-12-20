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
    0x16C  1200  globalscriptvars[300]           memset/loop from 0x18e42c (0x4B0 bytes); 300 ints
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
  globalscriptvars   0x10C -> 0x16C AND grew 100 -> 300 ints (0x190 -> 0x4B0)
  inv_order[100]     0x29C -> became play.play_invorder[300] at 0x624 AND grew to MAX_INV=300

GROWN capacities:
  MAX_INV             100 -> 300     (play_invorder[300]; before/after confirmed by runinvorder loops)
  MAX_CHARACTERS      50  -> 150     (char_width/char_height/char_zoom[150]; 3 x 0x12C = 0x384)
  globalscriptvars    100 -> 300

NEW in the tail (after 3.2.1's layout the 2.4b notes left "unexplored": 0x8B0..0x8D2):
  num_parsed_words + parsed_words[15]  (2.50 packs the parser state into that hole)
  raw_modified (int, new: "save games now save Raw functions")
  room_changes (int)
  playmp3file_name[25]

sizeof: 2.06 persists 0x364 bytes of play; 2.50 persists 0xD84. Because 2.06's own struct
tail is not exercised by its save code, the 2.06 sizeof is UNRESOLVED here (2.4b's proven
value is 0x964; 2.50's is 0xD84).
