---

## 5. UNRESOLVED — every inference, and what would settle it

Status legend: **[P]** proved by at least two independent facts in the 2.20 image;
**[I]** inference (one chain of evidence, or a name borrowed from 3.2.1 / from the 2.06
source); **[?]** open.

### 5.1 GameState

| # | item | status | evidence for | what would settle it |
|---|---|---|---|---|
| 1 | `play+0x0F8` = `sierra_inv_color` | **[I]** | reset writes 7 (0x23ade), 3.2.1's init writes `sierra_inv_color=7; talkanim_speed=5;` in that order, and 2.20 writes 7 then 5 at 0x23ade/0x23ae8; the only other site (0x1dcad, inventory-screen painter) feeds it to 0x24cc, a wrapper that sets the `color` global 0xc03e4 via 0x2420 | a 2.7.x/2.20-era source tree, or a second site where the value is used as a background colour; also verifying that 0x24cc is "set inventory background colour" |
| 2 | `play+0x0FC` = `talkanim_speed` | **[P]** | 0x1274d does `(WORD[play+0xFC] << 8) \| 3` into `CharacterInfo+0x3e` (animating); default 5 = 3.2.1's `play.talkanim_speed = 5` | — |
| 3 | `play+0x100/0x104/0x108/0x110` = bg_frame / bg_anim_delay / wait_counter / bg_frame_locked | **[P]** | GetBackgroundFrame returns 0xc53ac; SetBackgroundFrame writes 0xc53ac and 0xc53bc; Wait writes 0xc53b4 and calls `do_main_cycle(2, &0xc53b4)`; main loop decrements 0xc53b0 and 0xc53b4, tests 0xc53bc, reloads 0xc53b0 from 0xb2c0c | — |
| 4 | `play+0x10C` = `next_screen_transition` | **[P]** (field behaviour) / **[I]** (name) | writer SetScreenTransition (0x12bc4) and `= game.options[19]` (0xa390, 0x10601); readers 0x7e6a/0x7e84/0xa058/0xa078 branch on 0 / 1 / other into fade, instant, third variant. 3.2.1's name is `next_screen_transition` | 2.20 source for the field name. **Note the real difference:** 3.2.1's reset sets it to **-1** and each room transition then takes `game.options[OPT_FADETYPE]`; 2.20 never writes -1 — it starts at 0 and the option is copied into it explicitly before every room change |
| 5 | `play+0x374` / `play+0x3D8` = `char_sprwidth[100]` / `char_sprheight[100]` | **[P]** for the data and its use, **[?]** for the names | 0xe775/0xe79b store `spritewidth[pic]*zoom/100` and `spriteheight[pic]*zoom/100` per character; AreCharactersColliding (0x14abd…) and the sprite sorter (0xf0f6/0xf12d) fall back to the raw sprite table when the cache is 0 | the 2.7.x source (this is where 3.2.1's `chi->blocking_width/blocking_height` came from); candidate spellings could be `play.charsprW/H`, `play.charsize_x/y`, `play.charwidth/charheight` — the binary cannot tell |
| 6 | `play+0x43C` = `music_master_volume` | **[P]** | SetMusicMasterVolume stores `vol + 0x3C`; update_music_volume adds `30 * music_volume` and clamps to 0..255; reset writes 0xA0 = 160, 3.2.1 writes `play.music_master_volume=160` | — (the +0x3C bias is a 2.20 detail: the stored number is 60..160, not 0..100) |
| 7 | `play+0x440` = `walkable_areas_on[16]` | **[P]** | `memset(0xc56ec, 1, 0x10)` in the reset; Remove/RestoreWalkableArea set 0/1 at `[area + 0x440]`; 0x80e4 tests it | — (note the array is indexed 1..15, size 16, matching 3.2.1's `MAX_WALK_AREAS+1`) |
| 8 | `play+0x450` / `0x452` = `screen_flipped` / `offsets_locked` (shorts) | **[P]** | FlipScreen 0x17625 / update_screen 0xf722..0xf78c; SetViewport 0x1a64d / ReleaseViewport 0x1a65b / 0xdea9 | — |
| 9 | `play+0x454` / `0x458` = `entered_at_x` / `entered_at_y` | **[I]** (strong) | written from `forchar->x/y` in the room-entry routine (0x95c2/0x95d9); consumed in the follower placement code (0xcb04..0xcbff) with the same clamp-and-walk logic as 3.2.1 ac.cpp:7086-7125 | confirm the writer function is 2.20's `new_room`/`enter_room` (its symbol is not in the transferred list) |
| 10 | `entered_edge` **absent** in 2.20 | **[I]** | no fourth int between 0x458 and `want_speech`; nothing in 0xcb04..0xcbff reads one; the reset never initialises one | the 2.7.x source; if it existed it would be 0x45C, but 0x45C is proved to be `want_speech` |
| 11 | `play+0x45C` = `want_speech` | **[P]** | SetVoiceMode 0x11d1e..0x11d2f guards on `>= 0` then stores the mode; readers 0x11b8c (`== 0`), 0x12036 (`== 2`); reset writes -1 / 1 | — |
| 12 | `play+0x460` = `skip_display` | **[P]** | SetSkipSpeech 0x12c24, readers 0xb669 / 0xb6f5, reset from `game.options[7]` (OPT_NOSKIPTEXT) at 0x23bbc | — |
| 13 | `play+0x464` = `stop_dialog_at_end` (char) | **[I]** (strong) | StopDialog 0x18f23 tests 0 → quit "not in a dialog script", then writes **2**; dialog execution writes **1** at 0x1bbc6 and compares **2** at 0x1bbe7 → returns -2 (same DIALOG_RUNNING/DIALOG_STOP semantics as 3.2.1) | the site 0x18bd8 (`cmp eax,0xc5710`) sits inside inline string data in the disassembly and could not be read; a clean disassembly of that function (2.20's RunDialog wrapper) would confirm the read side |
| 14 | no `in_conversation` field in the saved struct | **[?]** | every play-relative offset 0..0x467 touched by the binary is accounted for in §2.1, and no 4-byte counter is used in the dialog code the way 3.2.1 uses `play.in_conversation` | 2.20 source; 2.20 may simply not have had the field yet |
| 15 | `inv_numinline` (+0x0F0) and `usedinv` (+0x0E0) unchanged | **[I]** | positions from the 2.06 layout, touched at 0xacd1/0xd52b/0xd552/0xd62c and 0xb509/0xb511/0x1632f/0x1683f respectively; no reset value found for either | the reset routine of 2.06 (the 2.20 reset here does not write 0x0F0/0x0E0 at all) |

### 5.2 Helper functions I could not name from the transferred symbol list

| address | role measured | status | what would settle it |
|---|---|---|---|
| 0x24cc | `set_colour_global_0xc03e4(arg)` — a 2-instruction wrapper over 0x2420 | the transferred symbol list labels **0x24cc "FadeIn"**, which contradicts its body (it takes `sierra_inv_color` as its argument) | a clean 2.20 symbol table; the adjacent functions 0x24e4 (→ 0xc03e8) and 0x24fc (→ 0xa60b0) are the same shape |
| 0x94c04 | varargs formatter called as `f(buf, fmt, va_list)` by CreateTextOverlay, SetTextOverlay and StrFormat (the buffer it fills is then `strncpy`'d to the destination, so it must behave like `vsprintf`) | **[I]** — but the tail of its body reads `*arg1 = 0` after calling 0x9c8e0, which does not fit a plain `vsprintf`; the exact MSVCRT routine is unresolved | disassembly of 0x9c8e0 with the MSVC 6 CRT in hand |
| 0x482b4 / 0x25498 / 0x250fc / 0x78a0 / 0x482cc / 0x254ac | create_bitmap(w,h) / bitmap_mask_color / clear_to_color / add_screen_overlay / destroy_bitmap / bitmap_color_depth | **[I]** by call shape and by 3.2.1's body of CreateGraphicOverlay and ShakeScreen | 2.20's own symbol names; only 0x254ac (`bitmap_color_depth`) is corroborated by three different call sites (MergeObject, SaveGameSlot, ShakeScreen) |
| 0x15fe4 | `is_pos_in_sprite(x, y, ox, oy_top, pic, 0, 0, 0)` (8 args) used by GetObjectAt | **[I]** | its body; the 3.2.1 equivalent is `is_pos_in_sprite` |
| 0xdc48 (MergeObject) and 0x8060 (Remove/RestoreWalkableArea) | per-object / per-room hooks called before the main work; no name in the transferred list | **[?]** | 2.20 symbols; note 0x8060 is also called right after every walkable-area change, so it is a "refresh walkable area" hook |
| 0x9653c | `delay(ms)` (ShakeScreen calls it with 50 in a 40-iteration loop) | **[I]** | Allegro/`delay` import name |
| 0xf8c14 / 0xf8c18 / 0xf8c1c | globals used by MoveCharacterStraight: 0xf8c14 = speed copy of 0xaf210, 0xf8c18/0xf8c1c = the straight-line endpoint used when `can_see_from` fails | **[?]** | the 2.7.x source of `MoveCharacterStraight` |
| 0x250fc/0x163c0/0xf370 | clear_to_color / get_region_at / get_hotspot_at | **[I]** | their bodies; 0xf370 and 0x163c0 are the only "at x,y" queries used by GetHotspotAt/GetLocationType |
| 0xc5b1c | cursor-state int written second in the save header (0x1c4fc); 2.06 wrote `cur_mode` then `cur_cursor` | **[?]** | 2.20's SaveGame source; the pair is (0xc5b1c, 0xc5b20), and 0xc5b20 is provably `cur_mode` (compared with 4, passed to set_mouse_cursor), so 0xc5b1c is the "other" cursor/mouse state (cur_cursor or mouse_over_iface) |
| 0xc0298 | saved int (0x1c7f0) and used as the early-out guard of GetLocationType (`if (x < 0) return 0`) | **[?]** | 2.20's SaveGame header field list; candidate: a "room is being changed / in_new_room" flag |
| 0xa60b4 | set to 1 by `game.options[16]` (OPT_NOSCALEFNT candidate) after a screen mode change | **[?]** | what reads 0xa60b4 — would confirm it is the "scale fonts" switch |
| 0xafb51 / 0xafb4d | char music volume 1..5 / char used at 0x95e4 | **[I]** / **[?]** | 2.06 wrote `thisroom.options[ST_VOLUME]` where 2.20 reads 0xafb51 |

### 5.3 GameStruct and other structures

| # | item | status | what would settle it |
|---|---|---|---|
| 1 | `game` base 0xb2c28, size 0xbf84 | **[P]** | — |
| 2 | `game.options` at +0x1e, 20 bytes, 13/14/15/16 newly used, 19 = transition type | **[P]** for positions and use; **[I]** for the four 3.2.1 names | a 2.20/2.7.x header with OPT_ names; the 3.2.1 names fit all four sites |
| 3 | The 2.20 GameStruct head (between `options[20]` at +0x32 and `numcharacters` at +0x4638) | **[?]** | the 2.20 header. Measured anchors only: the script object `interface` = game+0x200, and the whole block is 0x2000 bytes bigger than 2.06's (numcharacters 0x2638 → 0x4638). 2.06's head (`paluses[256]`, `defpal[256]`, `iface[10]`, `numiface`, `numviews`, `mcurs[10]`, `globalscript`) totals exactly ~0x2650 in a ctypes model, so the 0x2000 growth is *not* explained by those fields as 2.06 knew them |
| 4 | the script `interface` object at game+0x200 is **referenced by no engine code** | **[P]** (that no code reads 0xb2e28 — full-scan result) / **[?]** (why) | 2.20 source. The live GUI array is `InterfaceElement *guis` (0xbff78) = `malloc(0x1e50)` at 0x102bc, i.e. 20 elements of **0x184** bytes (x at +0x28, y at +0x2c, numControls at +0x3c, control-pointer table at +0x94), whereas 2.06's `InterfaceElement` is 0x334. So 2.20's GUI struct was rewritten; the stale `interface` export is a leftover (possibly still what scripts address — unresolved) |
| 5 | `game+0x4328`, stride 0x94 (5 sites in the inventory/GUI click code) | **[?]** | 2.20 header; function 0xad58 takes a pointer to one element |
| 6 | inventory-item table at `game+0x8558`, stride **0x14**, field 0 = picture | **[P]** for the table, **[?]** for its type | 2.06's `InventoryItemInfo` is 0x44 (name[25] + pic + cursorPic/hotx/hoty + reserved[5] + flags). A 0x14 stride means the 2.20 struct has no `name` (or the table is a different, parallel array) — a 2.20 header settles it |
| 7 | `CharacterInfo` is the 2.06 layout, size 0x140 | **[P]** | — (all fields touched by the 77 new exports land on the 2.06 offsets; 0x28/0x2c/0x2e/0x30 are the 2.06 `reserved[]` and are used as idleview/idletime/idleleft/transparency exactly as in 3.2.1) |
| 8 | 2.06/2.07 **addresses** of the data exports were not re-derived (only names were compared, which is what the deliverable asked for) | **[?]** | a scan of the 2.06 image's own registration code; my attempt to spot the pushed pointers for `interface`/`gs_globals`/`mouse`/`system` in `ags-206/ac.coff` found no `push imm32` reference to the name VAs, so 2.06 probably builds that table differently |

### 5.4 Things measured that look like 2.20 bugs (recorded verbatim, for the port)

1. `SetMusicMasterVolume` quits with **"!SetSoundVolume: invalid volume - must be from 0-100"**
   (0x178c1) — the wrong function name in the message.
2. `SetBackgroundFrame` quits with **"!SetBackgrondFrame: invalid frame number specified"**
   (0x1a6ae) — "Backgrond" missing an 'u'.
3. `SetTalkingColor` quits with **"!SetTAlkingColor: invalid colour specified"** (0x19c8c) —
   capital A.
4. `SetCharacterTransparency` quits with **"!SetCharTransparent: invalid object number
   specified"** (0x13999) and `SetObjectTransparency` with **"!SetObjectTransparent: ..."**
   (0x13825) — both say "object" and both are misspelled/wrong-noun relative to the function.
5. `SetLabelText` quits with **"!SetLabelTexT: invalid object number"** (0x18542) — capital T.
6. `SetScreenTransition` accepts 0..2 but the room-change code also copies
   `game.options[19]` into the same field without validating it.
7. `DisplaySpeechBackground` passes the character index as the `yy` argument of
   `CreateTextOverlay` (measured: `push 0x7530; push charid; push scrnwid/2; push 1;
   push -talkcolour; push text`). In 3.2.1 that argument is also `charid` — so this oddity
   is inherited from the original, not a 2.20 regression.
