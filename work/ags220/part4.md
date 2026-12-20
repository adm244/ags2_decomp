---

## 4. GameStruct (`game`) — provable changes

### 4.1 Base and size

* **`game` base = 0xb2c28**, size passed to the save writer = **0xbf84** (2.06: 0xb67d0 / 0xa814 →
  the struct grew by **0x1770** bytes).
  Evidence: SaveGameSlot 0x1c740..0x1c750
  ```
  01c740: push   eax              ; the FILE*
  01c743: push   0x1
  01c744: push   0xbf84
  01c746: push   0xb2c28
  01c74b: call   0x94754          ; fwrite(&game, 0xbf84, 1, f)
  ```
  and the same base is loaded all over the binary (0xa491, 0xa4b5, 0xa754, 0x1c84a, 0x1d315,
  0x22c7a, 0x23b10 …). The head of the struct is confirmed by `game.options` sitting at
  `game + 0x1e` = 0xb2c46 exactly as in 2.06 (30-byte `gamename` first), which is what makes
  `movsx edx,BYTE [0xb2c46]` at 0x23b10 mean `game.options[0]`.

### 4.2 `game.options[]` — indices in use, and the new ones

`game.options` = 0xb2c46 (`game+0x1e`), `char options[20]` (0xb2c46..0xb2c59). Every site that
touches it (full scan in `game_sites.txt`):

| idx | 2.06 name (acroom.h) | 3.2.1 name | sites (2.20) | what the 2.20 code does |
|---|---|---|---|---|
| 0 | OPT_DEBUGMODE | same | 0x23b10 | `play.debug_mode = game.options[0]` in the reset routine |
| 1 | OPT_SCORESOUND | same | 0x1939e, 0x193a7 | GiveScore: play a sound when the score changes |
| 2 | OPT_WALKONLOOK | same | 0x16eb0 | walk-on-look behaviour |
| 3 | OPT_DIALOGIFACE | same | 0x1bec7, 0x1bed4 | dialog uses a GUI |
| 4 | OPT_ANTIGLIDE | same | 0x0c26f | anti-glide |
| 5 | OPT_TWCUSTOM | same | 0x10d98, 0x10de4 | custom text window |
| 6 | OPT_DIALOGGAP | same | 0x1c140 | dialog gap |
| 7 | OPT_NOSKIPTEXT | same | 0x23ba9 | `play.skip_display = game.options[7]` in the reset routine |
| 8 | OPT_DISABLEOFF | same | 0x0ee73 (`==1`), 0x0ee88 (`==2`) | "off" cursor behaviour |
| 9 | OPT_ALWAYSSPCH | same | 0x12c58 | always animate speech |
| 10 | OPT_SPEECHTYPE | same | 0x12353 (`==1`) | speech style |
| 11 | OPT_PIXPERFECT | same | 0x1607c | pixel-perfect |
| 12 | OPT_NOWALKMODE | same | 0x16d30 | don't switch to walk mode |
| **13** | — (not in 2.05/2.06) | OPT_LETTERBOX | 0x22362, 0x2237b, 0x223bf (writes 1), 0x223c6 | copied to the global 0xbff54, then compared with the screen height 200 (`cmp ds:0xc529c,0xc8`) → letterbox handling |
| **14** | — | OPT_FIXEDINVCURSOR | 0x0a467 | `if (game.options[14]) return;` at the head of 0xa464, the routine that puts the active inventory item's picture on the mouse cursor → "don't change the cursor when an inventory item is active" |
| **15** | — | OPT_NOLOSEINV | 0x15707 | `if (game.options[15]) goto skip;` inside the inventory-use routine (0x15650 `run_event_block`) → "don't lose inventory items on use" |
| **16** | — | OPT_NOSCALEFNT | 0x2298e | `if (game.options[16]) *(int*)0xa60b4 = 1;` after a mode change → "don't scale fonts" |
| 19 | OPT_INSTANTCHANGE (provisional name in the 2.06 scaffold) | OPT_FADETYPE | 0x0a390, 0x105fa | `play.next_screen_transition = game.options[19]` (the room-change transition type) |

So relative to 2.06 the option array keeps its size and position, but **four previously
unused slots are now live: **13, 14, 15 and 16** (2.06 only touched 0..12 and 19) and the meaning of slot 19 is refined: it is copied into
`play.next_screen_transition` (0xa390, 0x105fa), i.e. it is the **transition type** (0/1/2,
the same values SetScreenTransition accepts), not a boolean `no_fade`.

Note the 2.06 scaffold's own comment already flagged slot 19 as measured but
provisionally named; 2.20 confirms the "copy into play" shape and gives it the transition
values.

### 4.3 Fields of `game` reachable from the binary (anchors)

Only the anchors below can be named from the code; the rest of the struct cannot be
reconstructed field-by-field from a 2.20 image without a 2.20 header (see §5).

| 2.20 off | 2.20 addr | width | proposal | evidence |
|---|---|---|---|---|
| +0x000 | 0xb2c28 | 30 | `gamename[30]` (implied) | `options` starts at +0x1e in both 2.06 and 2.20 |
| +0x01e | 0xb2c46 | 20 | `options[20]` | §4.2 |
| +0x200 | 0xb2e28 | — | field exported as the script object `interface` | registration 0x1fe09 (`push 0xb2e28; push "interface"`). **No engine code reads 0xb2e28** — the live GUI array is a heap block (below). Flagged. |
| +0x4328 | 0xb6f50 | 0x94 each | array indexed in the inventory/GUI click code | 0xb48a, 0xb4c7, 0xb531, 0xb56b, 0xb59a (`lea edx,[i*0x4c]; add eax,0xb6f50` → stride 0x94) |
| +0x4638 | 0xb5260 | 4 | **`numcharacters`** | FollowCharacterEx 0x17dca/0x17de5, SaveGameSlot 0x1c75c, and `is_valid_character` range-check pattern |
| +0x463c | 0xb5264 | 4 | **`chars`** (CharacterInfo*, stride **0x140**) | 0x14a46, 0x119bc, 0x19a58, 0x17e15 …; exported as `character` (0x104d2) |
| +0x7cfc | 0xba924 | 4 | **`playercharacter`** | 0x104e5: `&game.chars[*(int*)0xba924]` → 0xcf770 (= `player`) |
| +0x8538 | 0xbb160 | 2 (short read) | **`numinvitems`** | SetInvItemPic 0xa725 (`movsx eax,WORD PTR ds:0xbb160`) |
| +0x8558 | 0xb7d80 | 0x14 each | inventory-item table, field 0 = **picture** | SetInvItemPic 0xa754 (`[item*0x14 + 0x8558] = newpic`) — note: **stride 0x14**, whereas 2.06's `InventoryItemInfo` is 0x44 (name[25]+pic+…); the 2.20 table clearly dropped something (flag in §5) |
| size | | 0xbf84 | | 0x1c746 |

Comparison with 2.06 (measured baseline): 2.06 `game` = 0xb67d0, `game.numcharacters` =
0xb8e08 → **+0x2638**; 2.20 has it at **+0x4638**, i.e. exactly **+0x2000** in front of
`numcharacters`, and `chars` follows `numcharacters` by 4 bytes in 2.20 (2.06's header has the
pointer 8 bytes after it). The 0x2000-byte insertion lies somewhere between `options` and
`numcharacters`; the only 2.20 anchor in that range is the `interface` object at +0x200.

### 4.4 Related globals that are NOT in `game` (measured, useful for the port)

```
0xb2c00   int   read at 0x8e64, 0xfc20, 0x20729
0xb2c08   int   "num_bscenes"  (SetBackgroundFrame bound check 0x1a6f4; 0x865c; 0x20149)
0xb2c0c   int   "anim_background_speed" (loaded into play.bg_anim_delay at 0x20134)
0xb2c10   int   compared with 1 at 0xd706 / 0xd74c
0xb2c14   block* thisroom.ebscene[]  (base; MergeObject: [0xb2c14 + play.bg_frame*4] = 0xaf20c+0x3a08+frame*4)
0xaf204   int   scalex (multiply_up_coordinates factor X)
0xaf208   int   scaley (factor Y)
0xaf210   int   walking speed (MoveCharacterStraight 0x19a82)
0xafb51   char  music volume 1..5 (SetMusicVolume 0x178b4, update_music_volume 0x17797)
0xafb4d   char  (0x95e4, 0x95e7) sound volume?
0xbff54   int   letterbox mode copy of game.options[13] (0x22375)
0xbff58   int   pause counter (PauseGame 0x184ef\`inc\`, UnPauseGame 0x184fb\`dec\`; IsGamePaused 0x184d0; saved 0x1c82a)
0xbff60   int   viewport_x       0xbff64  viewport_y     0xbff6c  loopcounter (saved 0x1c544)
0xbff74   RoomStatus* croom     0xbff78  InterfaceElement* guis (malloc(0x1e50) at 0x102bc, i.e. 20 * 0x184)
0xbff7c   scInstance* the global script  0xbff80  gameinst (created at 0x1051e)
0xbff84   roominst (room script instance; saved 0x1c58a..)
0xc0240   scInstance* curscript (name at +0x14, "gscript_request" slot at +0x34)
0xc0288   int   numscreenover      0xe5690  ScreenOverlay screenover[] (stride 0x14: +0 bitmap, +4 type, +8 x, +0xc y, +0x10 timeout)
0xc0290   int   displayed_room     0xc0298  (saved; guard in GetLocationType, >=0 -> return 0)
0xc029c / 0xc02a0  ints (saved)    0xc02a0
0xc031c   int   frames_per_second (GetGameSpeed, saved in the header)
0xc0328   int   inside_script      0xc0324  int (set to 0 at 0x95a0)
0xc0348   int   CD-audio active    0xc0310/0xfadc0  MOD player state    0xbff48  MOD in use
0xc03a4   int   current sound clip 0xc03a8/0xc03ac  clip channel state
0xc03b0   char* save name template ("agssave.%03d")   0xc03b4  sgsig   0xc03b8  sgsiglen (32)
0xc03f4   block* abuf              0xf9f9c  block* screen        0xc5294  block* virtual_screen (abuf restore)
0xc5298   int   scrnwid            0xc529c  int   scrnheight
0xc52a8   RoomStatus roomstats[300] (stride 0x1390; +0 beenhere, +0x168 tsdatasize, +0x16c tsdata)
0xc5714   int   palette[256]  == play + 0x468 (script export "palette")
0xcf76c   ObjectInfo objects[] (stride 0x20: +0x00 x, +0x04 y, +0x08 transparency, +0x0c pic (short),
          +0x0e baseline (short), +0x1a animating (byte), +0x1c on (byte))
0xcf770   CharacterInfo* playerchar    0xcf774  scmouse (script export "mouse")
0xdf77c   "system" script object: +0 scrnwid, +4 scrnheight, +8, +0xc (written by the reset at 0x23bd3)
0xdf78c   MoveList mls[60] (stride 0x110, saved as one fwrite of 0x110 x 60)
0xe374c   DialogTopic dialogs[] (stride 0x484, optionflags at +0x41c, count at 0xbcbf4)
0xe5be0   block* spritebitmaps[] (indexed by sprite slot)
0xca94c   int spriteheight[]       0xc5b2c  int spritewidth[]
```
