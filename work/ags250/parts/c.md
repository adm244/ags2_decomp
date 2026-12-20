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

