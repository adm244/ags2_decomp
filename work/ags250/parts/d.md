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
      their access sites, no semantics. Species names marked "unconfirmed" in 4.4 are the
      2.05 OPT_* enumeration carried over positionally - some of them are likely right, none
      is proven here.
  U14. The 2.50 game.options[] array length is not proven (>= 22; indices 0..21 are used,
      17 is dormant, nothing above 21 is referenced).

Other
  U15. PlayAmbientSound's transcription is partial (prologue only); GetTime's byte ->
      time-component mapping is unresolved (U: needs the INT 21h wrapper); TintScreen's RGB
      packing after 0xd840 was not single-stepped.
  U16. Relationship of the avatar's "SetTimer" export to 3.2.1's "SetTimer" is proven by name,
      but the quit string still says "!StartTimer: invalid timer number" - i.e. 2.50 renamed
      the script export (StartTimer -> SetTimer) without updating the message. Worth
      confirming against the 2.50 editor's script keyword table, which is not in the DOS image.
  U17. The 2.50 editor (.exe) side of the delta (its OPT_ table, keyword table, and the
      ac2game.dta writer that must now emit DWORD options) was not analysed (no image given).
      This is the structural reason the option array changed width: the .dta reader in the
      engine reads 4-byte entries, so any 2.50 game data file must be written accordingly.
