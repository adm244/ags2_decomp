# Verified symbol transfer: 2.07 / 2.20 / 2.50 (from the 2.06 resolved list)

Outputs:

- ags2_decomp/ags207/orig/ac_symbols.txt + ac_symbols_report.json
- ags2_decomp/ags220/orig/ac_symbols.txt + ac_symbols_report.json
- ags2_decomp/ags250/orig/ac_symbols.txt + ac_symbols_report.json

Tooling: work/symtransfer_ext/build_stream.py (resynchronised disassembly),
xfer.py (transfer + provenance), finalize.py (boundary correction + final
reports), verify_final.py (independent checks). Intermediates and logs in
work/symtransfer_ext/.

## Method (what makes this different from tools/symtransfer.py)

1. **Resynchronised target disassembly.** objdump's linear sweep of .text
   misses 34/95 (2.07), 56/153 (2.20) and 95/243 (2.50) of the measured export
   function starts, because data (string literals) sits inside .text.
   build_stream.py walks from the measured export addresses and expands with
   every direct call target, then merges with the linear sweep.
2. **Export anchors.** For every base symbol that starts at a base script-export
   address, the target export table gives the address of the same export in the
   target (research/export_chain.json). Identity comes from the registration
   table, not from code similarity; the end comes from the matched window when it
   is identical, otherwise from the end rule.
3. **Exact transfer** of the normalised instruction sequence, with duplicate
   occurrences disambiguated by monotonic bounds between resolved neighbours and
   by order-preserving assignment inside an anchored interval.
4. **Fuzzy transfer** only at known function starts inside those bounds: similarity
   >= 0.85 (margin >= 0.03 or unique candidate), or >= 0.80 with margin >= 0.10;
   the end is the ret that maximises similarity.
5. **End rule** for exports with no transferred body: last ret before the next
   function prologue (55 89 e5). Validated 588/614 = 95.8% on the 2.06 base list.
6. **Boundary post-fix:** a transferred boundary whose end instruction is not
   ret/jmp/call (the base record stopped mid-function) is re-derived with the end
   rule when the corrected end lands on a ret/jmp.
7. **Name rules:** a base name that contradicts its export anchor is dropped
   (1 case, RunDialog); a target export whose address already carries a different
   transferred name gets the export name added as an alias on the same range
   (18 / 1 / 1 cases); names equal to an export name but at a different address are
   reported as homonyms and kept.

## Results per version

| version | before entries | after entries (distinct starts) | before export fns with a symbol | after export fns with symbol at measured address | exact | fuzzy | export alias | export boundary-only | unresolved |
|---|---|---|---|---|---|---|---|---|---|
| 2.07 | 293 (282 starts) | 660 (642 starts) | 95/95 | 95/95 | 542 | 55 | 18 | 45 | 16 |
| 2.20 | 221 (221 starts) | 660 (642 starts) | 35/153 | 153/153 | 494 | 106 | 1 | 59 | 59 |
| 2.50 | 181 (181 starts) | 694 (675 starts) | 31/243 | 243/243 | 427 | 172 | 1 | 94 | 61 |

exact = transferred with an identical normalised instruction sequence (method exact,
exact-monotonic, exact-order, export-anchor-exact). fuzzy = transferred with similarity
below 1 (method fuzzy or export-anchor-fuzzy); its quality is in the JSON report.
export alias = the export name added on a range already carrying a transferred name.
export boundary-only = export start measured from the registration table, no transferred
body, end from the end rule.

### 2.07

- entries: **660** (641 distinct names), 642 distinct starts
- method counts: {"exact": 472, "exact-monotonic": 24, "exact-order": 2, "export-alias": 18, "export-anchor-exact": 44, "export-anchor-fuzzy": 6, "export-boundary": 45, "fuzzy": 49}
- export evidence: {"body-exact": 29, "body-exact/alias": 15, "body-fuzzy": 3, "body-fuzzy/alias": 3, "boundary-only": 45} (of 95 export functions)
- boundary corrections (base record ended mid-function): 11
- mislabels dropped: [{"base_name": "RunDialog", "base_start": "0x13e74", "export_anchor": "SetBackgroundFrame", "target_start": "0x14d38", "other_export_address": "0x110c4"}]
- homonyms kept (name also used by an export at another address): FileClose@0xd78c, DisplaySpeech@0xeeec, GetLanguageString@0x23a54
- unresolved base names (16): load_new_room, remove_popup_interface, process_interface_click, check_controls, printtext, draw_interface, draw_topbar, setup_sierra_interface, draw_button_background, _display_at, is_pos_on_character, walk_character, update_music_volume, main, set, __crt1_startup
- exports with no transferred body (boundary-only, 45): AreCharObjColliding, AreObjectsColliding, CDAudio, CapturedPrint, ChangeCharacterView, Debug, DisableInterface, EnableInterface, EndCapture, FaceLocation, FileClose, FileRead, FileReadInt, FileWriteInt, GetCurrentMusic, GetGlobalInt, GetLanguageString, GetPalette, GetPlayerCharacter, InterfaceOff, InterfaceOn, LoseInventory, MoveCharacterDirect, NewRoomEx, PauseGame, PlayMusic, QuitGame, ReleaseCharacterView, RemoveWalkableArea, RestartGame, RestoreWalkableArea, SetBackgroundFrame, SetDialogOption, SetGlobalInt, SetLabelText, SetMusicMasterVolume, SetMusicRepeat, SetMusicVolume, SetObjectFrame, SetObjectGraphic, SetPlayerCharacter, SetSoundVolume, ShakeScreen, UnPauseGame, Wait

### 2.20

- entries: **660** (649 distinct names), 642 distinct starts
- method counts: {"exact": 421, "exact-monotonic": 17, "exact-order": 2, "export-alias": 1, "export-anchor-exact": 54, "export-anchor-fuzzy": 56, "export-boundary": 59, "fuzzy": 50}
- export evidence: {"body-exact": 46, "body-exact/alias": 1, "body-fuzzy": 47, "boundary-only": 59} (of 153 export functions)
- boundary corrections (base record ended mid-function): 6
- mislabels dropped: []
- homonyms kept (name also used by an export at another address): FileClose@0xfda4, GetLanguageString@0x2b9ec
- unresolved base names (59): wtextcolor, wbutt, save_lzw, load_lzw, save_room, encrypt_text, load_main_block, load_room, pack_fopen, prepare_text_script, post_script_cleanup, run_text_script, run_text_script_iparam, run_text_script_2iparam, add_screen_overlay, my_fade_in, process_event, fix_player_sprite, update_stuff, sort_out_walk_behinds, add_to_sprite_list, draw_sprite_list, draw_screen_background, update_screen, quit, break_up_text_into_lines, DisplaySpeech, AnimateCharacter, fli_callback, is_pos_in_sprite, check_click_on_object, move_object, do_movelist_move, SetPalette/scSetPal, GetPalette, do_conversation, find_highest_room_entered, __actual_invscreen, mainloop, draw, draw, draw, clibfilesize, cliboffset, clibfopen, _getpixel, _putpixel, bmp_read_line, bmp_write_line, abort, init_dirent_table, get_inode_from_sda, stat_assist, stat, strdup, strtoul, itoa, setjmp, _is_remote_drive
- exports with no transferred body (boundary-only, 59): AreCharactersColliding, CallGlobalScript, CreateGraphicOverlay, CreateTextOverlay, DisableHotspot, DisplaySpeechBackground, EnableHotspot, FileReadRawChar, FileReadRawInt, FlipScreen, FollowCharacter, FollowCharacterEx, GetBackgroundFrame, GetGameSpeed, GetHotspotAt, GetLocationType, GetObjectAt, GetObjectX, GetObjectY, GetSaveSlotDescription, GetSliderValue, GetTime, GetViewportX, GetViewportY, InputBox, IsMusicPlaying, IsObjectAnimating, IsSoundPlaying, MergeObject, MoveCharacterBlocking, MoveCharacterStraight, MoveObjectDirect, MoveOverlay, ReleaseViewport, RemoveOverlay, ResetRoom, RestoreGameSlot, SaveGameSlot, SeekMODPattern, SetActiveInventory, SetButtonPic, SetCharacterClickable, SetCharacterIdle, SetCharacterSpeed, SetCharacterTransparency, SetGUIPosition, SetInvItemPic, SetObjectTransparency, SetScreenTransition, SetSkipSpeech, SetSliderValue, SetTalkingColor, SetTextOverlay, SetViewport, SetVoiceMode, SetWalkBehindBase, StopDialog, StrFormat, StringToInt

### 2.50

- entries: **694** (692 distinct names), 675 distinct starts
- method counts: {"exact": 373, "exact-monotonic": 5, "exact-order": 1, "export-alias": 1, "export-anchor-exact": 48, "export-anchor-fuzzy": 118, "export-boundary": 94, "fuzzy": 54}
- export evidence: {"body-exact": 42, "body-fuzzy": 106, "body-fuzzy/alias": 1, "boundary-only": 94} (of 243 export functions)
- boundary corrections (base record ended mid-function): 2
- mislabels dropped: []
- homonyms kept (name also used by an export at another address): FileClose@0x1d9d0
- unresolved base names (61): vga256, wloadfont, wtextbackground, wgettextwidth, wouttextxy, allocall, freeall, loadcompressed_allegro, INIerror, dj_timer_handler, write_screen, cremovemenu, setup_for_dialog, my_fade_from_range, main_loop_until, run_animation, find_next_enabled_cursor, offset_over_inv, poll_mp3, ensure_text_valid, CaptureScreen, EndCapture, CapturedPrint, make_ts_func_name, play_sound, run_event_block, check_click_on_character, stopmusic, CallGlobalScript, GetLanguageString, get_graph_variable, set_graph_variable, fget_long, run_graph_script, GameStruct, RoomStatus, roomstruct, fixtoi, _getpixel, _putpixel, clear_to_color, draw_sprite, rectfill, line, hline, putpixel, getpixel, introdialog, pressedon, pressedon, init_language_text, setupmain, GetLanguageString, mnewcursor, can_see_from, try_this_square, __find_route, fixtoi, setup_screens, sin, strtok
- exports with no transferred body (boundary-only, 94): AnimateCharacter, CallRoomScript, ChangeCursorGraphic, ChangeCursorHotspot, DisplayAtY, DisplayMessageAtY, DisplaySpeechAt, EndCutscene, FileIsEOF, FileWriteRawLine, GetCharacterAt, GetGUIAt, GetGUIObjectAt, GetMIDIPosition, GetMP3PosMillis, GetMessageText, GetObjectGraphic, GetTextBoxText, GetTranslation, GetTranslationName, GetWalkableAreaAt, IsButtonDown, IsGUIOn, IsInterfaceEnabled, IsKeyPressed, IsMusicVoxAvailable, IsObjectMoving, IsTimerExpired, IsTranslationAvailable, IsVoxAvailable, ListBoxAdd, ListBoxClear, ListBoxDirList, ListBoxGetItemText, ListBoxGetNumItems, ListBoxGetSelected, ListBoxSaveGameList, ListBoxSetSelected, ListBoxSetTopItem, MoveCharacterPath, MoveToWalkableArea, ParseText, PlayAmbientSound, PlayMP3File, PlaySpeech, PlayVideo, RawClearScreen, RawDrawImage, RawDrawLine, RawDrawTriangle, RawPrint, RawPrintMessageWrapped, RawRestoreScreen, RawSaveScreen, RawSetColor, RunCharacterInteraction, RunHotspotInteraction, RunInventoryInteraction, RunObjectInteraction, Said, SaidUnknownWord, SeekMIDIPosition, SeekMP3PosMillis, SetAreaLightLevel, SetCharacterBaseline, SetCharacterIgnoreLight, SetCharacterIgnoreWalkbehinds, SetCharacterProperty, SetFrameSound, SetGUIBackgroundPic, SetInvDimensions, SetLabelFont, SetMouseBounds, SetNextCursorMode, SetNormalFont, SetObjectBaseline, SetObjectClickable, SetObjectIgnoreWalkbehinds, SetRestartPoint, SetSpeechFont, SetSpeechStyle, SetSpeechVolume, SetTextBoxText, SetTimer, StartCutscene, StopAmbientSound, StopMusic, StrCaseComp, StrGetCharAt, StrToLowerCase, StrToUpperCase, TintScreen, WaitKey, WaitMouseKey

## Validation (verify_final.py)

- 2.07: 660 entries, sorted=True, overlaps=0, export name+address present 95/95, start-not-decoded=0, end-not-ret/jmp/call=0, exact spot-check 118/120 identical
- 2.20: 660 entries, sorted=True, overlaps=0, export name+address present 153/153, start-not-decoded=0, end-not-ret/jmp/call=0, exact spot-check 120/120 identical
- 2.50: 694 entries, sorted=True, overlaps=0, export name+address present 243/243, start-not-decoded=0, end-not-ret/jmp/call=0, exact spot-check 120/120 identical

## Data (object) exports

Object exports are .data addresses (or runtime pointers), not function boundaries, so
they are not written into ac_symbols.txt; each report lists them under object_exports.
2.07: 5 objects + character/player; 2.20: 6 objects + character/player;
2.50: 6 objects + character/player (see research/export_chain.md).

## Names dropped from the previous (unverified) lists

- 2.07: none (the 293 names of the previous list are all present).
- 2.20: 14 names the transfer could not re-establish: _display_at, do_movelist_move,
  draw_button_background, draw_sprite_list, load_lzw, printtext, process_event,
  run_text_script_2iparam, save_lzw, sort_out_walk_behinds, update_music_volume,
  update_screen, walk_character, wbutt.
- 2.50: 27 names the transfer could not re-establish (GetLanguageString, RoomStatus,
  _display_at, dj_timer_handler, do_movelist_move, draw_button_background,
  draw_sprite_list, find_next_enabled_cursor, freeall, get_graph_variable,
  loadcompressed_allegro, main_loop_until, my_fade_from_range, offset_over_inv,
  poll_mp3, printtext, process_event, save_lzw, set_graph_variable, setup_for_dialog,
  sort_out_walk_behinds, stopmusic, update_music_volume, update_screen, vga256,
  walk_character, wbutt).

