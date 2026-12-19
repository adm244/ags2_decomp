## 1. Engine function inventory

**Provenance**: every row is one record of `reversing/analysis/matches.json` (963 records at the snapshot used for this pack). Two record shapes exist in that file and both are reproduced here as **confirmed names**:

- `kind: "function"` — mechanical exact linker-symbol match against the reference build map `Engine/acwin___Win32_DebugWorking/acwin.map` (script `reversing/scripts/build_matches.py`); the asm symbol already carries the name, so `new_name` is usually `null` and `asm_name` *is* the name. All of these are `confidence: "high"` unless noted.
- `kind: "manual"` — hand-confirmed match; the name is in `new_name` (with `asm_name` the original `sub_XXXXXXXX`). Confidence is `high` unless noted; the few `medium`/`medium-high` rows carry a short evidence note below.

Totals: **872 confirmed names** (586 engine-attributed, 286 library-attributed) plus **91 unconfirmed leads** (`kind: "manual"`, `new_name: null`) listed in Appendix 1.A. Many manual records (486 of 616) also carry `source_line`; every record carries a free-text `evidence` field. The per-row notes below only quote `evidence` where confidence is below `high`.

> The evidence/limit history behind these names lives in `reversing/notes/struct-layout-drift.md` and the running log inside `CLAUDE.md`; the JSON is the authority for name, file, line and confidence.

### 1.1 Function counts by source file

| source file | confirmed names | notes |
|---|---:|---|
| `Engine/AC.CPP` | 320 | the main engine file — by far the largest cluster |
| `Engine/acgui.cpp` | 39 | GUI methods (GUIMain / GUIObject family) |
| `Engine/acdialog.h` | 26 | dialog / save-game dialogs |
| `Common/acgui.h` | 23 | GUI struct methods inline in the header |
| `Common/CSRUN.CPP` | 22 | script VM (see Section 3) |
| `Engine/acsound.cpp` | 22 | music / sound wrappers |
| `Common/acroom.h` | 20 | room/character struct methods |
| `Common/Wgt2allg.h` | 13 | AGS wrapper around Allegro primitives |
| `Engine/routefnd.cpp` | 13 | path-finder / route functions |
| `Engine/acdialog.cpp` | 10 | dialog drawing/runtime |
| `Engine/acchars.cpp` | 9 | character helpers |
| `Common/Clib32.cpp` | 8 | CLIB archive I/O |
| `Common/MOUSEW32.CPP` | 8 | mouse driver bridge |
| `Common/cscommon.cpp` | 8 | script compiler support |
| `Common/sprcache.cpp` | 7 | sprite cache |
| `Common/lzw.cpp` | 6 | LZW/LZSS compressor |
| `Engine/acwavi.cpp` | 6 | DirectShow video (acwavi) |
| `Engine/acplatfm.cpp` | 5 | platform layer |
| `Common/acruntim.h` | 3 | runtime struct methods |
| `Common/compress.cpp` | 3 | compression helpers |
| `Engine/ali3dsw.cpp` | 3 | software 3D-ish renderer (ali3dsw) |
| `Engine/scrptrt.cpp` | 3 | script runtime API |
| `(no source_file)` | 2 | marked-allegro macros (acquire_screen/release_screen excluded below) and two AGS names confirmed by evidence alone |
| `Engine/acfonts.cpp` | 2 | font helpers |
| `Engine/acplwin.cpp` | 2 | Win32 platform layer |
| `Engine/acqgimp.cpp` | 2 | Quest For Glory character import/export |
| `Common/wgt2allg.cpp` | 1 | AGS wrapper helpers |

### 1.2 Confirmed engine names, grouped by source file

Column *asm* is the symbol in `rob_blanc_1.asm` before/at the time of the record (`=` means `asm_name` and the confirmed name are identical — the mechanical `kind: "function"` case). Column *conf* is the record own `confidence`.

#### `Engine/AC.CPP` (320)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `__actual_invscreen` | `sub_41F205` | manual | high |  |
| `__GetLocationType` | `sub_411E70` | manual | high |  |
| `_display_at` | `sub_413CE1` | manual | high |  |
| `_display_main` | `sub_4136F6` | manual | high |  |
| `_displayspeech` | `sub_414527` | manual | high |  |
| `_sc_sprintf` | = | function | high |  |
| `_sc_strcat` | = | function | high |  |
| `_sc_strcpy` | = | function | high |  |
| `_sc_strlower` | = | function | high |  |
| `_sc_strupper` | = | function | high |  |
| `add_inventory` | = | function | high |  |
| `add_screen_overlay` | `sub_40A129` | manual | high |  |
| `add_to_sprite_list` | `sub_4106EF` | manual | high |  |
| `animate_character` | = | function | high |  |
| `AnimateObject` | = | function | high |  |
| `AreCharactersColliding` | = | function | high |  |
| `AreCharObjColliding` | = | function | high |  |
| `AreObjectsColliding` | = | function | high |  |
| `atexit_handler` | = | function | high |  |
| `break_up_text_into_lines` | `sub_4130D4` | manual | high |  |
| `CallRoomScript` | = | function | high |  |
| `cancel_all_scripts` | `sub_409A9C` | manual | high |  |
| `ChangeCharacterView` | = | function | high |  |
| `ChangeCursorGraphic` | = | function | high |  |
| `ChangeCursorHotspot` | = | function | high |  |
| `check_controls` | `sub_40DDB7` | manual | high |  |
| `check_skip_cutscene_keypress` | `sub_40DD7C` | manual | high |  |
| `check_strlen` | `VALIDATE_STRING` | manual | high |  |
| `check_valid_file_handle` | `sub_41990A` | manual | high |  |
| `check_viewport_coords` | `sub_410D04` | manual | high |  |
| `check_write_access` | = | function | high |  |
| `clear_sprite_list` | `sub_4106E0` | manual | high |  |
| `compile_room_script` | `sub_421957` | manual | high |  |
| `construct_object_gfx` | `sub_410AFA` | manual | high |  |
| `convert_16_to_15` | `sub_4093A1` | manual | high |  |
| `convert_16_to_16bgr` | `sub_4094EC` | manual | high |  |
| `CreateGraphicOverlay` | = | function | high |  |
| `CreateTextOverlay` | = | function | high |  |
| `CyclePalette` | = | function | high |  |
| `debug_log` | `sub_40829D` | manual | high |  |
| `DisableHotspot` | = | function | high |  |
| `DisableInterface` | = | function | high |  |
| `Display` | = | function | high |  |
| `DisplayAt` | = | function | high |  |
| `DisplayAtY` | = | function | high |  |
| `DisplayMessage` | = | function | high |  |
| `DisplaySpeech` | = | function | high |  |
| `DisplaySpeechAt` | = | function | high |  |
| `DisplaySpeechBackground` | = | function | high |  |
| `dj_timer_handler` | = | function | high |  |
| `do_conversation` | `sub_41D95B` | manual | high |  |
| `do_corner` | `sub_412DFB` | manual | high |  |
| `do_main_cycle` | = | function | high |  |
| `do_movelist_move` | `sub_418798` | manual | high |  |
| `draw_button_background` | `sub_412E74` | manual | high |  |
| `draw_screen_overlay` | `sub_411940` | manual | high |  |
| `draw_sprite_compensate` | `sub_410913` | manual | high |  |
| `draw_sprite_list` | `sub_410937` | manual | high |  |
| `draw_text_window` | `sub_41344E` | manual | high |  |
| `EnableHotspot` | = | function | high |  |
| `EnableInterface` | = | function | high |  |
| `EndCutscene` | = | function | high |  |
| `EndSkippingUntilCharStops` | `sub_40AAE3` | manual | high |  |
| `ExecutingScript__run_another` | `sub_425500` | manual | high |  |
| `FileClose` | = | function | high |  |
| `FileOpen` | = | function | high |  |
| `FileRead` | = | function | high |  |
| `FileReadInt` | = | function | high |  |
| `FileReadRawChar` | = | function | high |  |
| `FileReadRawInt` | = | function | high |  |
| `FileWrite` | = | function | high |  |
| `FileWriteInt` | = | function | high |  |
| `FileWriteRawLine` | = | function | high |  |
| `find_highest_room_entered` | `sub_41E162` | manual | high |  |
| `find_next_enabled_cursor` | `sub_40D2F4` | manual | high |  |
| `find_overlay_of_type` | `sub_40A0E9` | manual | high |  |
| `find_word_in_dictionary` | `sub_419506` | manual | high |  |
| `fix_bitmap_size` | `sub_40A9FF` | manual | high |  |
| `FlipScreen` | = | function | high |  |
| `FollowCharacter` | = | function | high |  |
| `FollowCharacterEx` | = | function | high |  |
| `generate_light_table` | `sub_40ADC8` | manual | high |  |
| `get_but_pic` | `sub_412E50` | manual | high |  |
| `get_col8_lookup` | = | function | high |  |
| `get_global_message` | `sub_4152D4` | manual | high |  |
| `get_hotspot_at` | `sub_411E2A` | manual | high |  |
| `get_new_size_for_sprite` | `sub_421A57` | manual | high |  |
| `GetBackgroundFrame` | = | function | high |  |
| `GetCharacterAt` | = | function | high |  |
| `GetCurrentMusic` | = | function | high |  |
| `GetCursorMode` | = | function | high |  |
| `GetGameSpeed` | = | function | high |  |
| `GetGlobalInt` | = | function | high |  |
| `GetGUIAt` | = | function | high |  |
| `GetGUIObjectAt` | `GetGUIObectAt` | manual | high |  |
| `GetHotspotAt` | = | function | high |  |
| `GetInvName` | = | manual | high |  |
| `GetLocationName` | = | function | high |  |
| `GetLocationType` | = | function | high |  |
| `GetMaxScreenHeight` | `sub_414F63` | manual | high |  |
| `GetMIDIPosition` | = | function | high |  |
| `GetMP3PosMillis` | = | function | high |  |
| `GetObjectAt` | = | function | high |  |
| `GetObjectGraphic` | `sub_416040` | manual | high |  |
| `GetObjectX` | = | function | high |  |
| `GetObjectY` | = | function | high |  |
| `GetSaveSlotDescription` | = | function | high |  |
| `getshort` | = | function | high |  |
| `GetSliderValue` | = | function | high |  |
| `GetTextBoxText` | = | function | high |  |
| `GetTextDisplayTime` | `sub_4136AF` | manual | high |  |
| `GetTranslation` | = | manual | high |  |
| `GetViewportX` | = | function | high |  |
| `GetViewportY` | = | function | high |  |
| `GiveScore` | = | function | high |  |
| `GUIInv__Draw` | `sub_4104E0` | manual | high |  |
| `INIgetdirec` | `fix_filename_case` | function | high |  |
| `INIreadint` | = | function | high |  |
| `INIreaditem` | = | function | high |  |
| `init_gfx_mode` | `sub_421DE8` | manual | high |  |
| `init_translation` | `sub_408FE9` | manual | high |  |
| `initialize_sprite` | `sub_421AF1` | manual | high |  |
| `InterfaceOff` | = | function | high |  |
| `InterfaceOn` | = | function | high |  |
| `invscreen` | `sub_41FEA9` | manual | high |  |
| `is_pos_in_sprite` | `sub_417B1B` | manual | high |  |
| `is_valid_character` | `sub_4254D0` | manual | high |  |
| `is_valid_listbox` | `sub_41A146` | manual | high |  |
| `is_valid_object` | `sub_4256E0` | manual | high |  |
| `IsButtonDown` | = | function | high |  |
| `IsGUIOn` | = | function | high |  |
| `IsInterfaceEnabled` | = | function | high |  |
| `IsKeyPressed` | = | function | high |  |
| `IsMusicPlaying` | = | function | high |  |
| `IsMusicVoxAvailable` | = | function | high |  |
| `IsObjectAnimating` | = | function | high |  |
| `IsObjectMoving` | = | function | high |  |
| `isposinbox` | `sub_417AD9` | manual | high |  |
| `IsSoundPlaying` | = | function | high |  |
| `IsTranslationAvailable` | = | function | high |  |
| `IsVoxAvailable` | = | function | high |  |
| `ListBoxAdd` | = | function | high |  |
| `ListBoxClear` | = | function | high |  |
| `ListBoxDirList` | = | function | high |  |
| `ListBoxGetItemText` | = | function | high |  |
| `ListBoxGetNumItems` | = | function | high |  |
| `ListBoxGetSelected` | = | function | high |  |
| `ListBoxSaveGameList` | = | function | high |  |
| `ListBoxSetSelected` | = | function | high |  |
| `load_game_file` | `load_ac2game_dta` | manual | high |  |
| `load_new_room` | `sub_40B194` | manual | high |  |
| `main` | = | manual | high |  |
| `main_loop_until` | `sub_40C395` | manual | high |  |
| `mainloop` | `sub_42106D` | manual | high |  |
| `make_ts_func_name` | `sub_4166DC` | manual | high |  |
| `malloc_fail_handler` | = | function | high |  |
| `MergeObject` | = | function | high |  |
| `move_object` | `sub_418311` | manual | high |  |
| `MoveCharacter` | = | function | high |  |
| `MoveCharacterBlocking` | = | function | high |  |
| `MoveCharacterDirect` | = | function | high |  |
| `MoveCharacterPath` | = | function | high |  |
| `MoveCharacterStraight` | = | function | high |  |
| `MoveCharacterToHotspot` | = | function | high |  |
| `MoveCharacterToObject` | = | function | high |  |
| `MoveObject` | = | function | high |  |
| `MoveObjectDirect` | = | function | high |  |
| `MoveOverlay` | = | function | high |  |
| `new_room` | = | function | high |  |
| `NewRoom` | = | function | high |  |
| `NewRoomEx` | = | function | high |  |
| `ObjectOff` | = | function | high |  |
| `ObjectOn` | = | function | high |  |
| `parse_sentence` | `sub_4195B1` | manual | high |  |
| `ParseText` | = | function | high |  |
| `PauseGame` | = | function | high |  |
| `play_speech` | `sub_4141B8` | manual | high |  |
| `PlayAmbientSound` | = | function | high |  |
| `PlayMusic` | = | manual | high |  |
| `post_script_cleanup` | `sub_409B1A` | manual | high |  |
| `precache_view` | `sub_4219BB` | manual | high |  |
| `prepare_characters_for_drawing` | `sub_410D9D` | manual | high |  |
| `prepare_text_script` | `sub_409923` | manual | high |  |
| `process_event` | `sub_40C85E` | manual | high |  |
| `process_interface_click` | `sub_40D738` | manual | high |  |
| `processallevents` | `sub_40CE8A` | manual | high |  |
| `ProcessClick` | = | function | high |  |
| `put_sprite_256` | `sub_410771` | manual | high |  |
| `putpixel_compensate` | `sub_40CFC9` | manual | high |  |
| `quit` | = | function | high |  |
| `QuitGame` | = | function | high |  |
| `RawDrawImage` | = | function | high |  |
| `RawDrawLine` | = | function | high |  |
| `RawDrawTriangle` | = | function | high |  |
| `RawPrint` | = | function | high |  |
| `RawRestoreScreen` | = | function | high |  |
| `RawSaveScreen` | = | function | high |  |
| `RawSetColor` | = | function | high |  |
| `read_serialized_bitmap` | `sub_41E70E` | manual | high |  |
| `redo_walkable_areas` | `sub_40AD11` | manual | high |  |
| `RefreshMouse` | = | function | high |  |
| `ReleaseViewport` | = | function | high |  |
| `remove_popup_interface` | `sub_40D662` | manual | high |  |
| `remove_screen_overlay` | `sub_409FD4` | manual | high |  |
| `RemoveOverlay` | = | function | high |  |
| `RemoveWalkableArea` | = | function | high |  |
| `render_to_screen` | = | function | high |  |
| `replace_macro_tokens` | `sub_41024B` | manual | high |  |
| `replace_tokens` | `sub_4150F6` | manual | high |  |
| `ResetRoom` | = | function | high |  |
| `RestartGame` | = | manual | high |  |
| `restore_after_dialog` | = | function | high |  |
| `restore_game_data` | `sub_41E7AD` | manual | high |  |
| `RestoreGameSlot` | = | function | high |  |
| `RestoreWalkableArea` | = | function | high |  |
| `RoomStatus__RoomStatus` | `sub_424930` | manual | high |  |
| `run_dialog_script` | `sub_41D49B` | manual | high |  |
| `run_event_block` | `sub_417088` | manual | high |  |
| `run_event_block_inv` | `sub_40D8A9` | manual | high |  |
| `run_on_event` | `sub_40B019` | manual | high |  |
| `run_script_function_if_exist` | `sub_409DC7` | manual | high |  |
| `run_text_script_2iparam` | `sub_409F23` | manual | high |  |
| `run_text_script_iparam` | `sub_409E9A` | manual | medium | int run_text_script_iparam(ccInstance*,char*,int) at AC.CPP:3369. Structural/role match: calls prepare_text_script (already matched) then ccCallInstance (already matched) with exactly one extra parameter (arg_8), and its… |
| `RunCharacterInteraction` | = | manual | high |  |
| `RunDialog` | = | function | high |  |
| `RunHotspotInteraction` | = | function | high |  |
| `RunObjectInteraction` | = | function | high |  |
| `Said` | = | function | high |  |
| `SaidUnknownWord` | = | function | high |  |
| `SaveGameSlot` | = | manual | high |  |
| `scr_StopMusic` | = | function | high |  |
| `script_debug` | = | function | high |  |
| `script_SetTimer` | = | function | high |  |
| `scrWait` | = | function | high |  |
| `SeekMIDIPosition` | = | function | high |  |
| `SeekMODPattern` | = | function | high |  |
| `SeekMP3PosMillis` | = | function | high |  |
| `serialize_bitmap` | `sub_41E1C1` | manual | high |  |
| `set_default_glmsg` | `sub_412517` | manual | high |  |
| `set_game_speed` | = | function | high |  |
| `SetActiveInventory` | = | function | high |  |
| `SetAreaLightLevel` | = | function | high |  |
| `SetBackgroundFrame` | = | function | high |  |
| `SetButtonPic` | = | function | high |  |
| `SetCharacterBaseline` | = | function | high |  |
| `SetCharacterClickable` | = | function | high |  |
| `SetCharacterIdle` | = | function | high |  |
| `SetCharacterIgnoreLight` | = | function | high |  |
| `SetCharacterIgnoreWalkbehinds` | = | function | high |  |
| `SetCharacterProperty` | = | function | high |  |
| `SetCharacterSpeed` | = | function | high |  |
| `SetCharacterTransparency` | = | function | high |  |
| `SetCharacterView` | = | function | high |  |
| `SetDialogOption` | = | manual | high |  |
| `setevent` | = | function | high |  |
| `SetGameSpeed` | = | function | high |  |
| `SetGlobalInt` | = | function | high |  |
| `SetGUIBackgroundPic` | = | function | high |  |
| `SetGUIPosition` | = | function | high |  |
| `SetInvDimensions` | = | function | high |  |
| `SetInvItemPic` | = | manual | high |  |
| `SetLabelFont` | = | function | high |  |
| `SetLabelText` | = | function | high |  |
| `SetMouseBounds` | = | function | high |  |
| `SetMouseCursor` | = | manual | high |  |
| `SetMusicMasterVolume` | = | function | high |  |
| `SetMusicRepeat` | = | function | high |  |
| `SetMusicVolume` | = | function | high |  |
| `SetNormalFont` | = | function | high |  |
| `SetObjectBaseline` | = | function | high |  |
| `SetObjectClickable` | = | function | high |  |
| `SetObjectFrame` | = | function | high |  |
| `SetObjectGraphic` | = | function | high |  |
| `SetObjectIgnoreWalkbehinds` | `SetObjectIgnoreWalkBehinds` | manual | high |  |
| `SetObjectTransparency` | = | function | high |  |
| `SetObjectView` | = | function | high |  |
| `SetPalRGB` | = | function | high |  |
| `SetPlayerCharacter` | = | function | high |  |
| `SetRestartPoint` | = | function | high |  |
| `SetScreenTransition` | = | function | high |  |
| `SetSkipSpeech` | = | function | high |  |
| `SetSliderValue` | = | function | high |  |
| `SetSoundVolume` | = | function | high |  |
| `SetSpeechFont` | = | function | high |  |
| `SetSpeechStyle` | = | function | high |  |
| `SetSpeechVolume` | = | function | high |  |
| `SetTalkingColor` | = | function | high |  |
| `SetTextBoxText` | = | function | high |  |
| `SetTextOverlay` | = | function | high |  |
| `setup_for_dialog` | = | function | high |  |
| `setup_script_exports` | = | function | high |  |
| `SetViewport` | = | function | high |  |
| `SetVoiceMode` | = | function | high |  |
| `SetWalkBehindBase` | `SetalkBehindBase` | function | high |  |
| `ShakeScreen` | = | function | high |  |
| `sort_out_walk_behinds` | `sub_410631` | manual | high |  |
| `StartCutscene` | = | function | high |  |
| `stop_speech` | `sub_41435E` | manual | high |  |
| `StopAmbientSound` | = | function | high |  |
| `StopDialog` | = | function | high |  |
| `StrGetCharAt` | = | function | high |  |
| `StringToInt` | = | function | high |  |
| `TintScreen` | = | function | high |  |
| `TreeMap__addText` | `sub_424E20` | manual | high |  |
| `TreeMap__findValue` | `sub_425130` | manual | high |  |
| `TreeMap__TreeMap` | `??0wxRect@@QAE@XZ_0` | manual | high |  |
| `UnPauseGame` | = | function | high |  |
| `update_ambient_sound_vol` | `sub_4089CC` | manual | high |  |
| `update_events` | `_EVP_PBE_cleanup` | manual | high |  |
| `update_inv_cursor` | `sub_40CF16` | manual | high |  |
| `update_invorder` | = | function | high |  |
| `update_music_volume` | `sub_418E82` | manual | high |  |
| `update_polled_stuff` | `sub_412D3D` | manual | high |  |
| `update_stuff` | `sub_40EF0D` | manual | high |  |
| `UpdatePalette` | = | function | high |  |
| `wait_loop_still_valid` | `sub_42158D` | manual | high |  |
| `WaitKey` | = | function | high |  |
| `WaitMouseKey` | = | function | high |  |
| `winclosehook` | = | function | high |  |
| `wouttext_outline` | `sub_413635` | manual | high |  |

#### `Engine/acgui.cpp` (39)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `guibuts` | `unk_4FB060` | manual | high |  |
| `GUIButton__Draw` | `sub_406B01` | manual | high |  |
| `GUIButton__GUIButton` | `sub_424050` | manual | high |  |
| `GUIButton__MouseUp` | `sub_40723F` | manual | high |  |
| `GUIButton__ReadFromFile` | `sub_406A9C` | manual | high |  |
| `GUIButton__WriteToFile` | `sub_406A4A` | manual | high |  |
| `guiinv` | `unk_4E45E0` | manual | high |  |
| `GUIInv__GUIInv` | `sub_424260` | manual | high |  |
| `GUILabel__Draw` | `sub_405B28` | manual | high |  |
| `GUILabel__GUILabel` | `sub_4241E0` | manual | high |  |
| `GUILabel__printtext_align` | `sub_405A70` | manual | high |  |
| `GUILabel__ReadFromFile` | `sub_4059FF` | manual | high |  |
| `GUILabel__WriteToFile` | `sub_4059A7` | manual | high |  |
| `guilabels` | `unk_50E1F8` | manual | high |  |
| `guilist` | `unk_4D31D0` | manual | high |  |
| `GUIListBox__AddItem` | `sub_40630B` | manual | high |  |
| `GUIListBox__Clear` | `sub_406399` | manual | high |  |
| `GUIListBox__Draw` | `sub_40649A` | manual | high |  |
| `GUIListBox__GUIListBox` | `sub_424460` | manual | high |  |
| `GUIMain__draw_at` | `sub_407650` | manual | high |  |
| `GUIMain__draw_blob` | `sub_407618` | manual | high |  |
| `GUIMain__find_object_under_mouse` | `sub_40794C` | manual | high |  |
| `GUIMain__find_object_under_mouse_0arg` | `sub_407A27` | manual | high |  |
| `GUIMain__get_control_type` | `sub_407541` | manual | high |  |
| `GUIMain__mouse_but_down` | `sub_407BCA` | manual | high |  |
| `GUIMain__mouse_but_up` | `sub_407C58` | manual | high |  |
| `GUIMain__poll` | `sub_407A3C` | manual | high |  |
| `GUIMain__rebuild_array` | `sub_407400` | manual | high |  |
| `GUIObject__GUIObject` | `sub_424080` | manual | high |  |
| `guislider` | `unk_4EDAE8` | manual | high |  |
| `GUISlider__GUISlider` | `sub_424350` | manual | high |  |
| `guitext` | `unk_4F26F0` | manual | high |  |
| `GUITextBox__Draw` | `sub_405EAA` | manual | high |  |
| `GUITextBox__GUITextBox` | `sub_424400` | manual | high |  |
| `GUITextBox__KeyPress` | `sub_406058` | manual | high |  |
| `GUITextBox__ReadFromFile` | `sub_405E39` | manual | high |  |
| `GUITextBox__WriteToFile` | `sub_405DE1` | manual | high |  |
| `read_gui` | `sub_407CA7` | manual | high |  |
| `write_gui` | `sub_407FAB` | manual | high |  |

#### `Engine/acdialog.h` (26)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `checkcontrols` | `sub_425A22` | manual | high |  |
| `CSCICreateControl` | `sub_425D18` | manual | high |  |
| `CSCIDrawWindow` | `sub_425836` | manual | high |  |
| `CSCISendControlMessage` | `sub_425FF6` | manual | high |  |
| `CSCIWaitMessage` | `sub_425AF7` | manual | high |  |
| `finddefaultcontrol` | `sub_425A93` | manual | high |  |
| `multiply_up` | `sub_4257ED` | manual | high |  |
| `MyLabel__draw` | `sub_427CB0` | manual | high |  |
| `MyLabel__MyLabel` | `sub_427C50` | manual | high |  |
| `MyListBox__additem` | `sub_427BD0` | manual | high |  |
| `MyListBox__clearlist` | `sub_427B80` | manual | high |  |
| `MyListBox__draw` | `sub_4273E0` | manual | high |  |
| `MyListBox__MyListBox` | `sub_427340` | manual | high |  |
| `MyListBox__pressedon` | `sub_4277F0` | manual | high |  |
| `MyListBox__processmessage` | `sub_427910` | manual | high |  |
| `MyTextBox__draw` | `sub_427E90` | manual | high |  |
| `MyTextBox__MyTextBox` | `sub_427E20` | manual | high |  |
| `MyTextBox__processmessage` | `sub_427FB0` | manual | high |  |
| `NewControl__drawandmouse` | `sub_427B50` | manual | high |  |
| `NewControl__drawifneeded` | `sub_426F80` | manual | high |  |
| `NewControl__mouseisinarea` | `sub_426EF0` | manual | high |  |
| `NewControl__NewControl` | `sub_427030` | manual | high |  |
| `PushButton__draw` | `sub_427060` | manual | high |  |
| `PushButton__pressedon` | `sub_427290` | manual | high |  |
| `PushButton__PushButton` | `sub_426FC0` | manual | high |  |
| `wbutt` | `sub_425780` | manual | high |  |

#### `Common/acgui.h` (23)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `check_font` | `sub_424040` | manual | high |  |
| `GUIButton__KeyPress` | `unknown_libname_2` | manual | high |  |
| `GUIButton__MouseDown` | `sub_424120` | manual | high |  |
| `GUIButton__MouseLeave` | `sub_4240F0` | manual | high |  |
| `GUIButton__MouseMove` | `unknown_libname_1` | manual | high |  |
| `GUIButton__MouseOver` | `sub_4240B0` | manual | high |  |
| `GUIInv__MouseLeave` | `sub_424310` | manual | high |  |
| `GUIInv__MouseOver` | `sub_4242F0` | manual | high |  |
| `GUIInv__MouseUp` | `sub_424330` | manual | high |  |
| `GUIInv__ReadFromFile` | `sub_4242C0` | manual | high |  |
| `GUIInv__WriteToFile` | `sub_424290` | manual | high |  |
| `GUIListBox__MouseDown` | `sub_406950` | manual | high |  |
| `GUIListBox__MouseMove` | `sub_424490` | manual | high |  |
| `GUIListBox__ReadFromFile` | `sub_4061EA` | manual | high |  |
| `GUIListBox__WriteToFile` | `sub_406159` | manual | high |  |
| `GUIMain__is_mouse_on_gui` | `sub_407587` | manual | high |  |
| `GUIObject__MouseDown_default` | `unknown_libname_4` | manual | medium | virtual int GUIObject::MouseDown() { return 0; } at acgui.h:140 -- the base class's default (non-pure) implementation, inherited by any GUIObject-derived class that doesn't override it. Matches exactly: "xor eax,eax; ret… |
| `GUISlider__Draw` | `sub_4054B2` | manual | high |  |
| `GUISlider__MouseDown` | `sub_424380` | manual | high |  |
| `GUISlider__MouseMove` | `sub_4058A4` | manual | high |  |
| `GUISlider__MouseUp` | `sub_4243A0` | manual | high |  |
| `GUISlider__ReadFromFile` | `sub_405477` | manual | high |  |
| `GUISlider__WriteToFile` | `sub_40543C` | manual | high |  |

#### `Common/CSRUN.CPP` (22)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `call_function` | `sub_42B17F` | manual | high |  |
| `ccAbortAndDestroyInstance` | `sub_42C270` | manual | high |  |
| `ccAbortInstance` | `sub_42C24C` | manual | high |  |
| `ccCallInstance` | `sub_42BF84` | manual | high |  |
| `ccCreateInstance` | `sub_42B026` | manual | high |  |
| `ccCreateInstanceEx` | `sub_42AAAB` | manual | high |  |
| `ccForkInstance` | `sub_42B039` | manual | high |  |
| `ccFreeInstance` | `sub_42B054` | manual | high |  |
| `ccGetCurrentInstance` | `sub_42AAA1` | manual | high |  |
| `ccGetSymbolAddr` | `sub_42B11D` | manual | high |  |
| `dump_instruction` | `sub_42A620` | manual | high |  |
| `fget_long` | `sub_42C318` | manual | high |  |
| `fprintf` | = | function | high |  |
| `fread_script` | `sub_42C337` | manual | high |  |
| `freadstring` | `sub_42C294` | manual | high |  |
| `nullfree` | `unknown_libname_5` | manual | high |  |
| `simp` | `unk_534930` | manual | high |  |
| `SystemImports__add` | `sub_42A7D3` | manual | high |  |
| `SystemImports__get_addr_of` | `sub_42A885` | manual | high |  |
| `SystemImports__get_index_of` | `sub_42A8E1` | manual | high |  |
| `SystemImports__is_script_import` | `sub_42A934` | manual | high |  |
| `SystemImports__remove_range` | `sub_42A969` | manual | high |  |

#### `Engine/acsound.cpp` (22)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `almp3_create_mp3` | `sub_47E3F0` | manual | high |  |
| `destroy_mod` | `sub_4779A0` | manual | high |  |
| `is_mod_playing` | `sub_4778B0` | manual | high |  |
| `load_mod` | `sub_477320` | manual | high |  |
| `my_load_mp3` | `sub_408623` | manual | high |  |
| `my_load_static_mp3` | `sub_408811` | manual | high |  |
| `my_load_wave` | `sub_408556` | manual | high |  |
| `MYMP3__destroy` | `sub_424C50` | manual | high |  |
| `MYMP3__MYMP3` | `sub_424B30` | manual | high |  |
| `MYMP3__poll` | `sub_424B50` | manual | high |  |
| `MYMP3__set_volume` | `sub_424C00` | manual | high |  |
| `MYSTATICMP3__destroy` | `sub_424D80` | manual | high |  |
| `MYSTATICMP3__MYSTATICMP3` | `sub_424CC0` | manual | high |  |
| `MYSTATICMP3__poll` | `sub_424CE0` | manual | high |  |
| `MYSTATICMP3__set_volume` | `sub_424D30` | manual | high |  |
| `MYWAVE__destroy` | `sub_424AE0` | manual | high |  |
| `MYWAVE__MYWAVE` | `sub_424A60` | manual | high |  |
| `MYWAVE__poll` | `sub_424A80` | manual | high |  |
| `MYWAVE__set_volume` | `sub_424AC0` | manual | high |  |
| `play_mod` | `sub_477470` | manual | high |  |
| `SOUNDCLIP__SOUNDCLIP` | `sub_424B10` | manual | high |  |
| `stop_mod` | `sub_477790` | manual | high |  |

#### `Common/acroom.h` (20)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `add_to_eventblock` | `sub_403A5C` | manual | high |  |
| `AnimationStruct__AnimationStruct` | `sub_4247A0` | manual | high |  |
| `decrypt_text` | `sub_40390F` | manual | high |  |
| `freadmissout` | `sub_403A1A` | manual | high |  |
| `FullAnimation__FullAnimation` | `sub_424770` | manual | high |  |
| `InterfaceElement__InterfaceElement` | `sub_424870` | manual | high |  |
| `load_lzw` | `sub_40365D` | manual | high |  |
| `load_main_block` | `sub_403AD9` | manual | high |  |
| `load_room` | `sub_404959` | manual | high |  |
| `loadcompressed_allegro` | `sub_403846` | manual | high |  |
| `MouseCursor__MouseCursor` | `sub_4248F0` | manual | medium-high | MouseCursor's own default constructor, identified as the per-element callback for `mcurs[10]`'s own construction (see GameSetupStructBase's own constructor entry, sub_424830). `[this+0]=0x806(2054)` matches `pic`@+0x00 (… |
| `PolyPoints__PolyPoints` | `sub_4247D0` | manual | high |  |
| `read_dictionary` | `sub_4039AB` | manual | high |  |
| `read_string_decrypt` | `sub_403969` | manual | high |  |
| `roomstruct__freemessage` | `sub_4033C3` | manual | high |  |
| `roomstruct__roomstruct` | `sub_424570` | manual | high |  |
| `rstruc__dynamic_initializer` | `sub_4081C5` | manual | high |  |
| `rstruc__dynamic_initializer_entry` | `sub_4081BB` | manual | high |  |
| `sprstruc__sprstruc` | `sub_424750` | manual | high |  |
| `WordsDictionary__find_index` | `sub_403239` | manual | high |  |

#### `Common/Wgt2allg.h` (13)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `__my_setcolor` | `sub_4017CF` | manual | high |  |
| `wcolrotate` | `sub_401111` | manual | high |  |
| `wgettextheight` | `sub_401DBB` | manual | high |  |
| `wgettextwidth` | `sub_401D17` | manual | high |  |
| `wloadsprites` | `sub_4012DF` | manual | high |  |
| `wnewblock` | `sub_401177` | manual | high |  |
| `wouttextxy` | `sub_401E63` | manual | high |  |
| `wputblock` | `sub_40177C` | manual | high |  |
| `wrectangle` | `sub_43CB80` | manual | high |  |
| `wsetcolor` | `sub_40187F` | manual | high |  |
| `wsetrgb` | `sub_401078` | manual | high |  |
| `wsetscreen` | `sub_401058` | manual | high |  |
| `wtexttransparent` | `sub_401B02` | manual | high |  |

#### `Engine/routefnd.cpp` (13)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `__find_route` | `sub_43358C` | manual | high |  |
| `calculate_move_stage` | `sub_43378B` | manual | high |  |
| `can_see_from` | `sub_431F99` | manual | high |  |
| `find_route` | `sub_4338F9` | manual | high |  |
| `find_route_dijkstra` | `sub_4328A4` | manual | high |  |
| `get_route_composition` | = | function | high |  |
| `init_pathfinder` | = | function | high |  |
| `is_route_possible` | `sub_432008` | manual | high |  |
| `line_callback` | `sub_431ECC` | manual | high |  |
| `print_welcome_text` | = | function | high |  |
| `round_down_coords` | `sub_432796` | manual | high |  |
| `route_script_link` | = | function | high |  |
| `try_this_square` | `sub_432459` | manual | high |  |

#### `Engine/acdialog.cpp` (10)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `CSCIDeleteControl` | `sub_425FC7` | manual | high |  |
| `CSCIEraseWindow` | `sub_425988` | manual | high |  |
| `enternumberwindow` | = | function | high |  |
| `enterstringwindow` | `sub_42657F` | manual | high |  |
| `loadgamedialog` | `sub_426357` | manual | high |  |
| `myscimessagebox` | `sub_426D80` | manual | high |  |
| `preparesavegamelist` | `sub_426032` | manual | high |  |
| `quitdialog` | `sub_426E8E` | manual | high |  |
| `rec_mgetbutton` | `sub_431D1A` | manual | high |  |
| `savegamedialog` | `sub_4266C2` | manual | high |  |

#### `Engine/acchars.cpp` (9)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `FaceCharacter` | = | function | high |  |
| `FaceLocation` | = | function | high |  |
| `find_looporder_index` | `sub_40EB43` | manual | high |  |
| `find_nearest_walkable_area` | `sub_40AE7D` | manual | high |  |
| `fix_player_sprite` | `sub_40EB7B` | manual | high |  |
| `MoveToWalkableArea` | = | function | high |  |
| `ReleaseCharacterView` | = | function | high |  |
| `StopMoving` | = | function | high |  |
| `walk_character` | `sub_418401` | manual | high |  |

#### `Common/Clib32.cpp` (8)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `clibfilesize` | = | function | high |  |
| `clibfindindex` | `sub_42A0FE` | manual | high |  |
| `clibfopen` | = | function | high |  |
| `cliboffset` | = | function | high |  |
| `clibopenfile` | = | function | high |  |
| `csetlib` | = | function | high |  |
| `read_new_format_clib` | `sub_429BB0` | manual | high |  |
| `sprintf` | = | function | high |  |

#### `Common/MOUSEW32.CPP` (8)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `domouse` | = | function | high |  |
| `mgetgraphpos` | `sub_4318CD` | manual | high |  |
| `mgraphconfine` | `sub_4318B0` | manual | high |  |
| `minstalled` | = | function | high |  |
| `misbuttondown` | `sub_431D9A` | manual | high |  |
| `msetcursorlimit` | `sub_43195E` | manual | high |  |
| `msetgraphpos` | `sub_431DBF` | manual | high |  |
| `msethotspot` | `sub_431DD4` | manual | high |  |

#### `Common/cscommon.cpp` (8)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `cc_error` | `sub_42A400` | manual | high |  |
| `ccFreeScript` | `sub_42A4DB` | manual | high |  |
| `ccGetOption` | `sub_42A4C1` | manual | high |  |
| `ccSetOption` | = | function | high |  |
| `fgetstring` | `sub_403024` | manual | high |  |
| `fputstring` | `sub_402FD9` | manual | high |  |
| `SystemImports__SystemImports` | `sub_42C640` | manual | high |  |
| `vsprintf` | = | function | high |  |

#### `Common/sprcache.cpp` (7)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `SpriteCache__initFile` | = | manual | high |  |
| `SpriteCache__loadSprite` | `sub_4026CD` | manual | high |  |
| `SpriteCache__operator_index` | `sub_402447` | manual | high |  |
| `SpriteCache__precache` | `sub_402696` | manual | high |  |
| `SpriteCache__removeOldest` | `sub_4025A6` | manual | high |  |
| `SpriteCache__set` | `sub_40242B` | manual | high |  |
| `SpriteCache__SpriteCache` | `sub_40237B` | manual | high |  |

#### `Common/lzw.cpp` (6)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `_delete` | `sub_4310DD` | manual | medium-high | void _delete(int z) (lzw.cpp:87-...) -- lzwcompress's own binary-tree node-removal helper, genuinely AGS-owned code (Common/lzw.cpp). Identified at the signature/call-order level: exactly 1 parameter, matching `_delete(i… |
| `insert` | `sub_430ED0` | manual | medium-high | int insert(int i,int run) (lzw.cpp:49-85) -- lzwcompress's own binary-tree node-insertion/longest-match-search helper, genuinely AGS-owned code. Identified at the signature/call-order level: exactly 2 parameters, matchin… |
| `lzwcompress` | `sub_4312CE` | manual | medium-high | void lzwcompress(FILE*f,FILE*out) (lzw.cpp:119-...) -- the LZW/LZSS binary-tree-based COMPRESSOR, genuinely part of AGS's own Common/lzw.cpp (in scope, not a third-party-library exclusion), `lzwexpand`'s write-side sibli… |
| `lzwexpand` | `sub_43167B` | manual | high |  |
| `lzwexpand_to_mem` | `sub_43186F` | manual | high |  |
| `myputc` | `sub_43160D` | manual | high |  |

#### `Engine/acwavi.cpp` (6)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `dxmedia_play_video` | `sub_428B70` | manual | high |  |
| `ExitCode` | `sub_428720` | manual | high |  |
| `get_bitmap_surface` | `sub_4287B5` | manual | high |  |
| `InitRenderToSurface` | `sub_4287CB` | manual | high |  |
| `RenderFileToMMStream` | `sub_428905` | manual | high |  |
| `RenderToSurface` | `sub_428A9E` | manual | high |  |

#### `Engine/acplatfm.cpp` (5)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `cd_player_init` | = | function | high |  |
| `GetPlayerCharacter` | = | function | high |  |
| `IsGamePaused` | = | function | high |  |
| `localtime` | = | function | high |  |
| `time` | = | function | high |  |

#### `Common/acruntim.h` (3)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `ExecutingScript__ExecutingScript` | `sub_4249E0` | manual | high |  |
| `ExecutingScript__init` | `sub_424A00` | manual | high |  |
| `GameSetup__GameSetup` | `sub_424970` | manual | medium-high | GameSetup's own default constructor, for the global `usetup` object (already known via `usetup_digicard`/`usetup_base_width`/`usetup_base_height`, though those last two turn out to be standalone globals NOT touched by th… |

#### `Common/compress.cpp` (3)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `cpackbitl` | `sub_402B7F` | manual | high |  |
| `csavecompressed` | `sub_402CF6` | manual | high |  |
| `cunpackbitl` | `sub_402EDA` | manual | high |  |

#### `Engine/ali3dsw.cpp` (3)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `clear` | = | function | high |  |
| `FadeIn` | = | function | high |  |
| `FadeOut` | = | function | high |  |

#### `Engine/scrptrt.cpp` (3)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `getlong` | `sub_434000` | manual | high |  |
| `load_graphical_scripts` | = | function | high |  |
| `load_script_configuration` | `sub_434031` | manual | high |  |

#### `(no source_file)` (2)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `run_animation` | `sub_40C75E` | manual | high |  |
| `run_graph_script` | `sub_41D342` | manual | high |  |

#### `Engine/acfonts.cpp` (2)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `EnsureTextValidForFont` | `sub_4133F7` | manual | high |  |
| `WFNFontRenderer__RenderText` | `sub_401B30` | manual | high |  |

#### `Engine/acplwin.cpp` (2)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `acwsetup` | `sub_4299E9` | manual | high |  |
| `PlayVideo` | = | function | high |  |

#### `Engine/acqgimp.cpp` (2)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `convByte` | `sub_4284A8` | manual | high |  |
| `convWord` | `sub_428477` | manual | high |  |

#### `Common/wgt2allg.cpp` (1)

| name | asm | kind | conf | note |
|---|---|---|---|---|
| `wtextcolor` | `sub_401F62` | manual | high |  |

### Appendix 1.A — unconfirmed leads (name not yet assigned)

91 records have `new_name: null` and `kind: "manual"`. They are NOT part of the naming vocabulary; they are recorded here so a reconstructor does not re-derive them. `conf` is the record own confidence that the *analysis* is sound.

| asm | conf | is_library | evidence (truncated) |
|---|---|---|---|
| `CDAudio` | high | None | int cd_manager(int cmdd,int datt) at AC.CPP:21160-21171 (script-exported as "CDAudio", AC.CPP:24887): "if(!triedToUseCdAudioCommand){triedToUseCdAudioCommand=true;init_cd_player();} if(cmdd==0) return… |
| `DialogFunc` | high | None | The Win32 DialogProc callback for AGS's own Windows audio/video setup dialog, registered via sub_4299E9 (this build's own acwsetup(titleBuffer)-equivalent, already matched via platform_RunSetup's own… |
| `DisableCursorMode` | high | None | void disable_cursor_mode(int modd) at AC.CPP:5321-5337. A complete, exact, zero-drift mirror of EnableCursorMode's own entry -- sets MCF_DISABLED on mcurs[modd].flags, the same GOBJ_BUTTON/leftclick/l… |
| `EnableCursorMode` | high | None | void enable_cursor_mode(int modd) at AC.CPP:5304-5319. A complete, exact, zero-drift match: clears MCF_DISABLED on mcurs[modd].flags (byte_515870[modd*0x18]&=~2), then double-loops every GUI (dword_51… |
| `GetTime` | high | None | int sc_GetTime(int whatti) at AC.CPP:15447-15462 (2011's C symbol for the script-facing GetTime -- this build's own IDA label already matches the script name). This build's simpler predecessor calls t… |
| `InputBox` | high | None | void sc_inputbox(const char*msg,char*bufr) at AC.CPP:18000-18005 (script-exported as "InputBox"): "VALIDATE_STRING(bufr); setup_for_dialog(); enterstringwindow(get_translation(msg),bufr); restore_afte… |
| `InventoryScreen` | high | None | void sc_invscreen() at AC.CPP:24101-24103: "curscript->queue_action(ePSAInvScreen,0,\"InventoryScreen\");". This build has no generic action-queue mechanism at all (already established -- 2002 gives e… |
| `LoseInventory` | high | None | Already correctly named in the IDB (matching 2011's own script-facing LoseInventory name), previously with no matches.json entry at all. Validates the inventory number (0-99), decrements CharacterInfo… |
| `PlayFlic` | high | None | CONFIRMED ABSENT from 2011's reference source ENTIRELY -- no trace of PlayFlic, play_flc, or any .FLI/.FLC-related identifier anywhere in Engine/. This build supports an OLDER, self-contained FLIC-for… |
| `PlaySound` | high | None | Already correctly named in the IDB (the script export name), previously with no matches.json entry. This build's version is a genuine standalone predecessor of 2011's PlaySoundEx (AC.CPP:15928-15947,… |
| `PlaySpeech` | high | None | void __scr_play_speech(int,int) at AC.CPP:13486-13490 (script-exported as "PlaySpeech"). A complete, exact, zero-drift match -- and a fun one: this function is a STUB in BOTH builds, nine years apart.… |
| `Random` | high | None | int __Rand(int upto) at AC.CPP:20363-20368 (script-exported as "Random", AC.CPP:25072): "upto++; if(upto<1) quit(\"!Random: invalid parameter passed -- must be at least 0.\"); return rand()%upto;". Th… |
| `RawClearScreen` | high | None | No 2011 source counterpart exists under this exact name (not found anywhere in Engine/AC.CPP), but the body is unambiguous and fits the same already-established RAW_START-macro pattern as every other… |
| `RestoreGameDialog` | high | None | No 2011 source counterpart exists under this name (this build's own hardcoded CSCI-dialog-based save/restore UI predates 2011's later, presumably script/GUI-template-based redesign entirely) -- confir… |
| `SaveGameDialog` | high | None | No 2011 source counterpart exists under this name, same as RestoreGameDialog's own entry -- this build's hardcoded CSCI-dialog-based save/restore UI predates 2011's later redesign entirely. Confirmed… |
| `SaveScreenshot` | medium-high | None | No 2011 source counterpart exists under this name. Body: if the caller-supplied filename has no '.' extension, appends ".bmp" via strcat; then calls a 3-argument function (filename, virtual_scren [alr… |
| `SetCursorMode` | high | None | void set_cursor_mode(int newmode) at AC.CPP:5220-5237. Matches source's body closely -- MCF_DISABLED check (byte_515870[mode*0x18]&2) -> find_next_enabled_cursor+return; MODE_USE(4) check with playerc… |
| `SetDefaultCursor` | high | None | void set_default_cursor() at AC.CPP:5137-5139: "set_mouse_cursor(cur_mode);". A complete, exact, zero-drift one-line match: "call SetMouseCursor(dword_4EDA7C)" -- dword_4EDA7C already established as c… |
| `SetNextCursorMode` | high | None | void SetNextCursor() at AC.CPP:5215-5217: "set_cursor_mode(find_next_enabled_cursor(cur_mode+1));". A complete, exact, zero-drift match: "call find_next_enabled_cursor(dword_4EDA7C+1); call SetCursorM… |
| `WordsDictionary__sort_wrapper` | high | False | WordsDictionary::sort() at acroom.h:931-949 -- DECISIVE, complete, instruction-for-instruction match found immediately after sub_423FD0 (this round's own new find) while tracing the surrounding bounda… |
| `check_click_on_character` | high | None | int check_click_on_character(int,int,int) at AC.CPP:16378-16385. Already correctly named in the live IDB (from an earlier ProcessClick round) but never given its own matches.json entry. A complete, ex… |
| `check_click_on_object` | high | None | int check_click_on_object(int,int,int) at AC.CPP:16280-16285. Already correctly named in the live IDB (from an earlier ProcessClick round) but never given its own matches.json entry. A complete, exact… |
| `compile_room_script` | high | None | void compile_room_script() at AC.CPP:25789. Already correctly named via linker symbol (string match: "Unable to create local script: %s"), but no dedicated matches.json entry existed until this round.… |
| `fixup_datafile` | high | True | Confirmed as Allegro's own datafile (.dat) object-fixup routine via its own internal dispatch on Allegro's well-known 4-byte object-type tag constants (0x424D5020="BMP "/DAT_BITMAP, 0x524C4520="RLE "/… |
| `init_font?` | medium | None | Already IDA-named via a tentative FLIRT match (the trailing '?' is IDA's own uncertainty marker) -- 'init_font' does not appear anywhere in the 2011 reference source (Engine/, Common/), so this name i… |
| `install_mp3_player` | high | None | A genuine, deliberate no-op: "push ebp; mov ebp,esp; pop ebp; retn" -- an empty function body with no work at all, called from main (already matched). No trace of this name anywhere in 2011's referenc… |
| `isTimerExpired` | high | None | int IsTimerExpired(int tnum) at AC.CPP:21179-21187. Exact match: same range validation as script_SetTimer (tnum in [1,MAX_TIMERS=21)), quitting "!IsTimerExpired: invalid timer number" otherwise; then… |
| `platform_DisplayAlert` | high | None | void AGSWin32::DisplayAlert(const char*,...) at acplwin.cpp:585-592: "vsprintf(displbuf,text,ap); MessageBox(allegro_wnd,displbuf,"Adventure Game Studio",MB_OK\|MB_ICONEXCLAMATION);". Matches closely -… |
| `platform_RunSetup` | high | None | int AGSWin32::RunSetup() at acplwin.cpp:705-710: "const char*engineVersion=get_engine_version(); sprintf(titleBuffer,\"Adventure Game Studio v%s setup\",engineVersion); return acwsetup(titleBuffer,eng… |
| `qg2export` | high | None | static int exportQFG2Char(char*,char*) at acqgimp.cpp:223-275. Sibling of qgimport's own match (see its entry) -- same "root/ade" password-string identification approach expected at this function's ow… |
| `qgimport` | high | None | static int importQFGChar(char*,char*) at acqgimp.cpp:80-150. Decisively confirmed via the literal password string "root/ade" (matching source's qgpassword exactly) checked via strcmp against the calle… |
| `scAdd_External_Symbol` | high | None | ccAddExternalSymbol is a macro ("#define scAdd_External_Symbol ccAddExternalSymbol", AC.CPP:24236) whose expansion target IS this function's own literal linked-symbol name -- decisively identifying it… |
| `setWindowIcon` | medium-high | None | void AGSWin32::SetGameWindowIcon() at acplwin.cpp:712-714: "set_icon();" -- set_icon() itself is declared extern (acplwin.cpp:46) with no body present in this repo's checkout, so a direct line-for-lin… |
| `setWindowTitle` | medium-high | None | Allegro's own set_window_title(const char*) -- checks a graphics-driver vtable slot (dword_536F68+0x20, the same driver-object global identified via install_allegro's own setup sequence) and calls thr… |
| `setup_qg_exports` | high | None | void QGRegisterFunctions() at Engine/acqgimp.cpp:277-282. A genuinely fun discovery: acqgimp.cpp is a dedicated, self-contained, explicitly marked "privileged" file ("NOTE: This file contains privileg… |
| `sub_401570` | medium | None | A standalone (non-member-function) sprite-file WRITER, a genuine ancestor of SpriteCache::saveToFile (Common/sprcache.cpp:466-...) but NOT the same function -- the parameter shape is fundamentally dif… |
| `sub_401895` | high | None | A trivial one-line accessor: `memcpy(&global,ptr+4,4); return global;` -- extracts the wrapped alfont font-handle pointer (at offset +4) from this build's own tagged font-wrapper struct (see init_font… |
| `sub_401AAC` | medium | None | This build's own font-load-and-size-adjust helper, called once per game font from load_ac2game_dta (already matched) with (filename, requestedSize). Calls init_font? (the tagged TTF/WFN loader just ab… |
| `sub_401FF8` | medium-high | False | A bitmap-palette-remapping utility: sub_401FF8(color *sourcePal, BITMAP *bmp, color *targetPal) builds a 256-entry translation table by calling bestfit_color(targetPal, sourcePal[i].r/g/b) for every i… |
| `sub_404E92` | high | None | INIreaditem's own private fatal-error reporter, called from 2 sites inside INIreaditem (already matched). Takes a single error-code argument (0-7), indexes an 8-entry local table of distinct error-mes… |
| `sub_404EF7` | high | None | INIreaditem's own private end-of-buffer check (INIreaditem, already matched -- see its own entry documenting this build's completely different, custom, 4-parameter binary-mode INI parser with no 2011… |
| `sub_404F12` | high | None | INIreaditem's own private counting-getc helper (see sub_404EF7's own entry, its paired end-of-buffer check, for the full context). Increments dword_5230A8 (the running byte-position counter sub_404EF7… |
| `sub_408356` | high | None | update_music_volume's (already matched) own MP3-branch helper: stores the caller-supplied volume into a global (dword_4B42A0, already established as ALMP3-adjacent from an earlier round), and if an MP… |
| `sub_408392` | medium-high | None | This build's own MP3-crossfade stop/cleanup helper, called from sub_4083FC (PlayMusic's load-and-start helper, already matched) and from mainloop/new_room's crossfade-cleanup branches (both already ma… |
| `sub_4083FC` | medium | None | SOUNDCLIP *my_load_static_mp3(const char *filname, int voll, bool loop) at acsound.cpp:~415-477 (the buffered/non-streaming MP3 loader, distinct from the streaming my_load_mp3 nearby). Exact call-shap… |
| `sub_4084E0` | medium-high | None | This build's own MP3-crossfade-continuation check, called from FadeOut (already matched) and sub_40A21C (also unmatched, a candidate for a future round). Operates on dword_523214, the already-confirme… |
| `sub_4096B5` | high | None | This build's own room-screen-tint compositing helper -- no clean 2011 identifier exists (2011's equivalent logic is fused into gfxDriver-based rendering with no narrow standalone function to compare a… |
| `sub_409756` | high | None | "abuf=screen; sub_4096B5();" -- points the current draw target at the real Allegro screen bitmap (bypassing the virtual screen), then composites/tints as needed via sub_4096B5 (this round's own new en… |
| `sub_40976A` | high | None | "sub_4096B5(); wsetscreen(virtual_scren);" -- composites/tints as needed (this round's own new entry for sub_4096B5) then restores the draw target back to the virtual screen via the already-matched ws… |
| `sub_40A21C` | medium-high | None | This build's own AGS-side palette-fade-over-N-steps helper, predating 2011's gfxDriver-based fade abstraction entirely (2011's my_fade_out/my_fade_in delegate to gfxDriver->FadeOut(), with no comparab… |
| `sub_40A358` | medium-high | None | FadeOut's (already matched) own 'fade the screen to black' helper, called with (speed, 0, 0xFF) i.e. the full palette range. Captures the current screen palette via the newly-matched get_palette (sub_… |
| `sub_40A6D8` | medium | None | GameState field lead (fresh survey round): called from the already-matched `FadeIn` and `process_event`, this function gates a hi-color-depth-specific fast path -- "if (color_depth>1) { if (dword_4EEB… |
| `sub_40C335` | high | None | Unnamed helper, called only from new_room (already matched) -- runs the room-level EventBlock: "mov String1,\"room\"; mov ecx,dword_523128(croom); add ecx,12C8h; push ecx; push arg_0; push -1; push -1… |
| `sub_40C3E0` | medium | None | Unnamed helper, likely RoomObject-animation-related (called from sub_40C75E, also unmatched). No string evidence, no confirmed source-file match yet -- documented here purely for the STRUCT-FIELD evid… |
| `sub_40D80C` | medium | None | GameState/inventory-grid hit-test helper -- found while chasing GameState's dword_4EEB08 lead. Instruction-for-instruction algorithmic match to 2011's offset_over_inv(GUIInv*) (AC.CPP:5394-5409): "mov… |
| `sub_410C6A` | high | None | This build own black-to-maskcolor sprite-conversion helper, called from prepare_characters_for_drawing (already matched). Body: calls bmp_bpp(bmp) (this session own new match, sub_40347F) and proceeds… |
| `sub_416719` | high | False | PlayFlic's own per-frame update callback, registered with Allegro's public play_fli(const char*,BITMAP*,int,int(*callback)(void)) -- found via a size-ranked sweep of large unnamed AGS-side functions,… |
| `sub_416C18` | medium-high | None | This build's own sound-effect load-and-play helper, called only from PlaySound (see its own entry) with an already-resolved filename. Destroys any existing sound-effect handle (dword_523220) via its v… |
| `sub_417ECD` | high | None | Unnamed internal helper, called from GetCharacterAt (already matched) -- finds which character (if any) is under a given screen pixel. Loops all characters, filtering each on: room@+0x0C == newnum (mu… |
| `sub_41CD6D` | high | None | Graph-script flag GETTER, called only from sub_41CDC3's IF_FLAG/IF_NOT_FLAG opcodes (cases 14/15). Signature (int flagnum): if flagnum<100, returns RoomStatus.flagstates[flagnum] (dword_523128=croom,… |
| `sub_41CD95` | high | None | Graph-script flag SETTER -- exact mirror of sub_41CD6D (see its own entry), called only from sub_41CDC3's SET_FLAG/CLEAR_FLAG opcodes (cases 11/12). Signature (int flagnum, int value): if flagnum<100,… |
| `sub_41CDC3` | high | None | Unnamed (no 2011 counterpart exists, living or dead -- the entire 'Graphical Script' subsystem it belongs to has zero trace in the 2011 reference source beyond one comment line, see run_graph_script's… |
| `sub_41D323` | high | None | Trivial private helper of run_graph_script (its only two callers, sub_41D342+0x65/+0x83): "fread(&local,sizeof(int),1,Stream); return local;" -- a bare getw()-equivalent single-int stream reader, used… |
| `sub_41D7F7` | high | None | do_conversation own private per-dialog-option rendering helper (12 parameters), called TWICE from do_conversation (already matched, at two distinct points -- plausibly once for a layout/height-measure… |
| `sub_421F22` | high | None | Found while sweeping main()'s own remaining direct sub_* calls (called once, right after main's own inlined 'chdir to this exe's own directory' block and right before the DBG_REGONLY early-exit check… |
| `sub_423FD0` | high | False | WordsDictionary's own word-insertion primitive: sub_423FD0(this, char *Source, short arg_4) checks `this->num_words>=1500` (the MAX_PARSER_WORD_LENGTH-adjacent capacity already confirmed for this buil… |
| `sub_424160` | high | False | GUIButton::GUIButton()'s own constructor-continuation, called immediately after the vtable patch (see GUIButton::GUIButton's own entry). Resets pic/overpic/pushedpic/usepic(-1), ispushed/isover(0), an… |
| `sub_424220` | high | False | GUILabel::GUILabel()'s own constructor-continuation (same pattern as GUIButton's sub_424160, this round's own sibling match). Sets `[this+0xE8]=0, [this+0xEC]=0, [this+0xF0]=0, [this+0x20](byte)=0` --… |
| `sub_4243C0` | high | False | GUISlider::GUISlider()'s own constructor-continuation. Sets `[this+0x20]=0, [this+0x24]=10, [this+0x28]=0, [this+0x1C]=0`. Matches 2011's declared field order `int min, max; int value,mpressed;` (acgu… |
| `sub_424430` | high | False | GUITextBox::GUITextBox()'s own constructor-continuation. Sets `[this+0xE8]=0, [this+0xEC]=0, [this+0x20](byte)=0` -- the same `font`/`textcol` positions as GUILabel (this round's own sibling match, bo… |
| `sub_4244D0` | high | False | GUIListBox::GUIListBox()'s own constructor-continuation. Sets nine fields: `[+0x1BC]=0, [+0x1C0]=0, [+0x1C]=0, [+0x1B0]=0, [+0x1B8]=0, [+0x1B4]=0, [+0x1CC]=0, [+0x1D0]=0, [+0x1D4]=7`. DECISIVE, zero-d… |
| `sub_4247F0` | high | False | Part of GameSetupStructBase's (this build's own confirmed OriGameSetupStruct-lineage global 'game' object's) own constructor chain -- found while tracing the CRT static-initializer table's `game_gamen… |
| `sub_424810` | high | False | A further thin forwarding link in GameSetupStructBase's own constructor chain (sub_4247F0 -> sub_424810 -> sub_424830). Left unnamed, same reasoning as sub_4247F0. |
| `sub_424830` | high | False | The real body of GameSetupStructBase's own constructor (reached via sub_4247F0/sub_424810's own thin forwarding). DECISIVE, independent THIRD/FOURTH confirmation of two already-fully-mapped array fiel… |
| `sub_425230` | high | None | Trivial one-line __thiscall helper: "return (*this != 0) ? 1 : 0;" -- a null-check on a pointer-sized field. Called with &dword_4EDA58 (this build's single ambient-sound SOUNDCLIP* handle, already con… |
| `sub_425450` | high | True | Allegro's internal 8-bit-specific putpixel fast path (Allegro's own _putpixel8-equivalent) -- exact mirror of sub_425490 (see its own entry): acquires a scanline pointer (sub_4253B0), writes one byte… |
| `sub_425490` | high | True | Allegro's internal 8-bit-specific getpixel fast path (Allegro's own _getpixel8-equivalent): acquires a scanline pointer via a line-lock helper (sub_425430), reads one byte directly, then releases the… |
| `sub_42B394` | medium | None | Closest role/file match is cc_run_code (Common/CSRUN.CPP:1287), the bytecode-interpreter switch loop -- string matches (stack overflow x4 via PUSH_CALL_STACK macro sites, "invalid instruction %d found… |
| `sub_433DC8` | high | True | fixed fixdiv(fixed x,fixed y) (also aliased as `fdiv`, alcompat.h:47) -- Allegro's public 16.16 fixed-point division. Matches the well-known algorithm exactly: takes absolute values of both operands (… |
| `sub_433DDD` | high | True | fixed fixcos(fixed x) { return _cos_tbl[((x+0x4000)>>15)&0x1FF]; } (fmaths.inl:193-196, aliased as `fcos`, alcompat.h:50) -- a complete, exact, zero-drift match: (arg_0+0x4000)>>15 & 0x1FF indexing dw… |
| `sub_433DEE` | high | True | fixed fixsin(fixed x) { return _cos_tbl[((x-0x400000+0x4000)>>15)&0x1FF]; } (fmaths.inl:199-202, aliased as `fsin`, alcompat.h:51) -- a complete, exact, zero-drift match: (arg_0-0x3FC000)>>15 & 0x1FF… |
| `sub_433DFF` | medium | True | fixed fixatan(fixed x) (also aliased as `fatan`, alcompat.h:55) -- Allegro's public fixed-point arctangent. Identified by call-shape/role only (a 1-argument function at a different, more distant addre… |
| `sub_434E70` | medium | None | Found while sweeping main()'s own remaining direct sub_* calls (called once, with the literal argument 0xEEEEF, right after the 16-bit-BGR/color-order correction block and right before set_display_swi… |
| `sub_477870` | medium | None | JGMOD's own internal pattern-seek implementation -- found while sweeping SeekMODPattern's (already matched) own remaining callee. Writes three internal fields (dword_55D10C/55D0FC/55D100 -- plausibly… |
| `sub_477A70` | medium-high | None | update_music_volume's (already matched) own JGMOD-branch helper: clamps the caller-supplied volume to [0,255], stores it into a global (dword_4C2B50), then loops over `dword_55D0C0` (a channel count)… |
| `sub_47EBD0` | medium | None | ALMP3's own internal 'current playback position in milliseconds' implementation -- found while sweeping GetMP3PosMillis's (already matched) own remaining callee. Reads several fields deep inside a lar… |
| `sub_48ADF0` | medium | True | alfont's own internal glyph-bitmap-cache CLEANUP helper, found while checking the font-rendering family's remaining direct callees (alfont_set_font_size, this project's own already-matched entry, call… |
| `sub_48AEF0` | medium | True | alfont's own internal glyph-bitmap-cache ALLOCATOR, called from alfont_load_font_from_mem (already matched). Lazily mallocs a per-face glyph-bitmap-pointer array ([face+0]+0x10 entries * 4 bytes -> [f… |
| `sub_48B140` | medium | True | alfont's own public TrueType text-output function (plausibly `alfont_textout_ex` or similar -- no local alfont source tree exists in this repo to pin an exact name, and the function's own size (~210 l… |
| `sub_48BA20` | low | True | A 'free one glyph' helper called from alfont's own glyph-cache cleanup (sub_48ADF0, this round's own sibling match) and from sub_48B140 (the already-characterized, deliberately-unnamed TTF text-render… |
| `sub_48C640` | medium | True | alfont's own internal font-face-loading wrapper, called from alfont_load_font_from_mem (already matched). Checks its second argument for NULL (returning a literal error code 6, consistent with FreeTyp… |
