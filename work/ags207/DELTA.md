# AGS 2.06 -> 2.07 engine delta (ac.coff)

Images analysed (all three are 32-bit x86 COFF):
* 2.05 reference: `/workspace/unpacked/ags-205/ac.coff` (full source known)
* 2.06 reference: `/workspace/unpacked/ags-206/ac.coff`
* **2.07 target: `/workspace/unpacked/ags-207/ac.coff`**

All addresses are COFF virtual (image) addresses, hex. Working artefacts are under `/workspace/work/ags207/`.

## 0. Method, and two tool caveats that had to be worked around

Tools used as instructed: `/workspace/tools/play_offsets.py`, `objdump -d --disassembler-options=intel`,
static rizin `/workspace/toolchain/rizin/bin/rizin -q -e scr.color=0 -c "s ADDR; af; pdf"`, `objdump -h` for sections.

Two things the pre-built tools get wrong on 2.07 (recorded so the workflow is reproducible):

1. **`export_table.py` is not a reliable export-order source here.** It dumps .data string order and picks the
   *first* occurrence of each name anywhere in the image. In 2.07 the script-export name strings live inside
   `.text` (0x19163..0x19890) and several names also occur in other string blobs, so the order it prints is
   polluted. The ordering in section 3 was rebuilt from the **actual registration instruction stream**:
   a raw byte scan of `.text` for `68 <fn32> 68 <str32> e8 <rel32>` where `pc + 15 + rel == 0x71b00`
   (`scAdd_External_Symbol`) inside the `setup_script_exports` block (2.07: 0x19180..0x19890, 2.06: 0x18180..0x18760).

2. **`/workspace/ags2_decomp/ags207/orig/ac_symbols.txt` is stale/misaligned for 2.07.** Its ranges do not match
   the code (e.g. its `GetInvName` range 77860..77937 decimal = 0x13024..0x13069 covers the brand-new
   `SetSoundVolume` function). It was **not** used to name anything in this report.

Third, a measurement note: `objdump -d` over the whole `.text` emits junk inside string blobs, so function
listings here were cut at 1-2 bytes of padding after `ret` (rizin `af; pdf` for cross-checking boundaries).

---

## 1. `play` (struct GameState) base in 2.07 = `0xcbc7c`

Evidence chain (identical method to the one that gives 2.06 = 0xc24e8):

1. The string `gs_globals\0` is at file offset 0x18168 of the 2.07 image = VMA **0x19168** (inside `.text`).
2. The code xref that registers it, inside `setup_script_exports`:
   ```
   0x19855:  push 0xcbc90        ; pointer registered as gs_globals
   0x1985a:  push 0x19168        ; "gs_globals"
   0x1985f:  call 0x71b00        ; scAdd_External_Symbol(name, addr)
   ```
   => the address exported as `gs_globals` is **0xcbc90**.
3. `gs_globals` == `globalvars[50]` == GameState+0x14 in every version
   (2.06: play 0xc24e8 + 0x14 = 0xc24fc, and 2.06 pushes 0xc24fc at 0x18735; 2.05: 0xc12e0 + 0x14 = 0xc12f4).
   Therefore **play = 0xcbc90 - 0x14 = 0xcbc7c**.
4. Independent confirmation: 0x19843 registers the name `game` with the pointer **0xcbc7c** itself:
   `0x19843: push 0xcbc7c ; push 0x19163 ("game") ; call 0x71b00`. In 2.05/2.06 `game` and `play` are the
   same address too.
5. Independent confirmation from the size: save/load move the whole struct:
   * 2.07 `0x16b6e: push 0x448 ; push 0xcbc7c ; call fwrite` and `0x17446: push 0x448 ; push 0xcbc7c ; call fread`
   * 2.06 `0x15d17` / `0x165c7`: `push 0x364 ; push 0xc24e8`
   * 2.05: `push 0x1c8 ; push 0xc12e0`
   `0xcbc7c + 0x448 = 0xcc0c4`, still below the next unrelated global block (mouse export is at 0xd0684), consistent.

| version | `play` | sizeof(GameState) |
|---------|--------|-------------------|
| 2.05 | 0xc12e0 | 0x1c8 |
| 2.06 | 0xc24e8 | 0x364 |
| **2.07** | **0xcbc7c** | **0x448** |

Other 2.07 object exports, for reference: `interface` 0xbe058, `mouse` 0xd0684, `system` 0xd068c.

---

## 2. 2.07 GameState layout, and the field-by-field diff against 2.06

Source: `/workspace/tools/play_offsets.py /workspace/unpacked/ags-207/ac.coff 0xcbc7c 0x448`
(raw output in `play207_state.txt`, wide span 0x900 in `play207.txt`), plus a robustness scan (`robust.py`) that
collects offsets from every instruction in the same basic window as a `0xcbc7c` reference and from absolute
references in [play, play+0x448). The robustness scan is what recovered **0x36c**, which `play_offsets.py`
misses because the write there is indexed (`[edi+edx+0x36c]` with a separate register holding the base).

### 2.1 Full 2.07 map

| offset | size | end | proposed field | 2.06 offset | status | principal sites (2.07) |
|---|---|---|---|---|---|---|
| 0x000 | 4 | 0x004 | `score` | 0x000 | unchanged | 0x800b 0xa2b3 0xb97d 0xb9ed (+32 more) |
| 0x004 | 4 | 0x008 | `usedmode` | 0x004 | unchanged | 0x12663, 0xf21c |
| 0x008 | 4 | 0x00c | `disabled_user_interface` | 0x008 | unchanged | 0x93b3 0xa12c 0xa663 0xaa48, 0x13a43 (DisableInterface) |
| 0x00c | 4 | 0x010 | `gscript_timer` | 0x00c | unchanged | 0x9352 0xb84a 0xb853 0x15b32 |
| 0x010 | 4 | 0x014 | `debug_mode` | 0x010 | unchanged | 0xd6f3, 0x1c963 (init from game.options[0]) |
| 0x014 | 200 | 0x0dc | `globalvars[50]` | 0x014 | unchanged | 0x19855 (export), 0x1529c |
| 0x0dc | 4 | 0x0e0 | `messagetime` | 0x0dc | unchanged | 0xb6bc 0xb6c5 0xb6cb 0xedb4 |
| 0x0e0 | 4 | 0x0e4 | `usedinv` | 0x0e0 | unchanged | 0xa939 0xa941 0x11d7b 0x1223f |
| 0x0e4 | 4 | 0x0e8 | `inv_top` | 0x0e4 | unchanged | 0xa264 0xbbd3 0xbbec 0xbc77 |
| 0x0e8 | 4 | 0x0ec | `inv_numdisp` | 0x0e8 | unchanged | 0xbb5c 0xbbb3 0xbbf1 0x1c973 |
| 0x0ec | 4 | 0x0f0 | `inv_numorder` | 0x0ec | unchanged | 0xa27e 0xbac6 0xbb01 0xbb1f |
| 0x0f0 | 4 | 0x0f4 | `inv_numinline` | 0x0f0 | unchanged | 0xa255 0xbb83 0xbbaa 0xbc84 |
| 0x0f4 | 4 | 0x0f8 | `text_speed` | 0x0f4 | unchanged | 0xef8a, 0x1c987 |
| 0x0f8 | 4 | 0x0fc | `bg_frame` | 0x0f8 | unchanged | 0x808d 0xc207 0x14d89 0x19a6e |
| 0x0fc | 4 | 0x100 | `bg_anim_delay` | 0x0fc | unchanged | 0x19a45 0x19a4e 0x19a69 0x1c9a5 |
| 0x100 | 4 | 0x104 | `wait_counter` | 0x100 | unchanged | 0x10b26 0x10b2b 0x19a91 0x19a9a |
| 0x104 | 4 | 0x108 | `no_fade` | 0x104 | unchanged | 0x7e1e 0x7e34, 0x9b60 (from game.options[19]) |
| 0x108 | 4 | 0x10c | `bg_frame_locked` | 0x108 | unchanged | 0x8097 0x14d6d 0x14d7c 0x19a58 |
| 0x10c | 400 | 0x29c | `globalscriptvars[100]` | 0x10c | unchanged | 0x14cf3, 0x14c96 |
| **0x29c** | 4 | 0x2a0 | **`cur_music_number`** | - | **NEW** | 0x1c9b9, 0x12da3, 0x13063, 0x17748 |
| **0x2a0** | 4 | 0x2a4 | **`music_repeat`** | - | **NEW** | 0x1c9c3, 0x1307a, 0x131e7, 0x1329d, 0x1337d |
| **0x2a4** | 200 | 0x36c | `inv_order[100]` (shorts) | 0x29c | **MOVED +0x8** | 0xbb17 (write), 0xbc17, 0xa2bb (read) |
| **0x36c** | 100 | 0x3d0 | **`char_scaled_width[50]`** (shorts, proposed) | - | **NEW** | 0xca96 (write), 0xcc73 (zero), 0x11fd6, 0x120fa (read) |
| **0x3d0** | 100 | 0x434 | **`char_scaled_height[50]`** (shorts, proposed) | - | **NEW** | 0xcabc (write), 0xcc98 (zero), 0x12008, 0xf1a4, 0xf1d9 (read) |
| **0x434** | 4 | 0x438 | **`music_master_volume`** | - | **NEW** | 0x1c9cd, 0x12fdd (write), 0x12e66 (read) |
| **0x438** | 16 | 0x448 | **`walkable_areas_on[16]`** (bytes) | - | **NEW** | 0x1c9db 0x7f7b (init 1), 0x12d0e, 0x12d8e, 0x8010 |

Total 0x448, matching the fwrite/fread size in 1.5. Note `play_offsets.py` also reports 0x120 (2 sites: 0x152b5, 0x15304);
that is inside `globalscriptvars[100]` (0x10c..0x29c), i.e. `globalscriptvars[5]`, not a new field.

### 2.2 Diff summary

* **Vanished: none.** Every 2.06 field still exists at the same offset up to 0x29c.
* **Moved: 1** field: `inv_order[100]` 0x29c -> **0x2a4** (+8), pushed up by the two new ints at 0x29c and 0x2a0.
* **New: 6** fields, all after the moved `inv_order`: 0x29c, 0x2a0, 0x36c, 0x3d0, 0x434, 0x438.
* 2.06 ended at 0x29c + 0xc8 = 0x364. 2.07 ends at 0x438 + 0x10 = 0x448.
* The new tail layout (music -> inv_order -> 2 scaled arrays -> master volume -> walkable flags) is exactly the
  order the 2.07 changelog implies: music volume functions (2.07), then the scaled-character hit-test fix, then
  RemoveWalkableArea/RestoreWalkableArea (2.07 SR-1).

### 2.3 Evidence for each new / moved field

#### 0x29c `cur_music_number` (int) - CONFIDENT
* Initialised to -1 by the GameState initialiser: `0x1c9b9: mov dword [0xcbf18], 0xffffffff`.
* Set to -1 by the stop-music routine: `0x12da3`.
* Returned directly by the new export `GetCurrentMusic` (0x13060): `mov edx, dword [0xcbf18]`.
* Used by `PlayMusic` (0x130e4): compared / assigned the marker 0x7d0 (=2000) at `0x17748`, `0x17751`, `0x1775c`.
* `play + 0x29c = 0xcbf18`. 3.2.1 `Common/acruntim.h:556`: `int cur_music_number,music_repeat;`. Same name.

#### 0x2a0 `music_repeat` (int) - CONFIDENT
* Initialised to 1 by the initialiser: `0x1c9c3: mov dword [0xcbf1c], 1`.
* Written by the new export `SetMusicRepeat` (0x13074): `mov dword [0xcbf1c], eax`.
* Read by the music playback logic at `0x131e7`, `0x1329d`, `0x1337d` (it decides whether the channel loops).
* 3.2.1 `acruntim.h:556` second member of the same declaration; `acruntim.h:583` separately has
  `current_music_repeating` as the remembered loop flag, which is consistent with this being the script-visible flag.

#### 0x2a4 `inv_order[100]` (102 shorts = 200 bytes) - CONFIDENT (moved from 0x29c)
* 2.06 has the same code pattern at play+0x29c written by `update_invorder` (2.06 site 0xb832); 2.07 writes
  play+0x2a4 inside the same function, now at 0xbb17 (`update_invorder` starts 0xbac0, called by `LoseInventory`).
* Reads at 0xbc17 (inventory display loop) and 0xa2bb (inventory screen).
* The 8-byte displacement is fully explained by the two ints inserted at 0x29c and 0x2a0.

#### 0x36c `char_scaled_width[50]` (100 bytes as shorts) - PROPOSED NAME, measured behaviour
* 50 entries because the region is 0x3d0 - 0x36c = 0x64 = 100 bytes = 50 words, and the character index is
  multiplied by 2 before indexing (`lea eax, [edx*2]` at 0xca81). 50 == max characters in 2.06+ (changelog 2.06:
  "you can now have up to 50 instead of 15 characters").
* Written at `0xca96: mov word [edi+edx+0x36c], cx` where edx = 0xcbc7c and edi = char_index*2, so
  `play.char_scaled_width[char]`.
* The value stored ([ebp-0xc]) is computed at 0xca01..0xca30 as `(sprite_width_table[idx] * scale_percent) / 100`
  (magic 0x51eb851f + `sar 5` is the compiler divide-by-100; the sprite width table is the dword array at 0xcc4dc,
  indexed by the current frame sprite).
* Zeroed when the character is not scaled: `0xcc73` branch when the percent equals 0x64 (100).
* Read at `0x11fd6` in the hit-test width computation, and at `0x120fa` as a `!= 0` test that means "this character
  is scaled". That is exactly the 2.07 changelog entry "Fixed bug with hit-testing on scaled characters".
* Name proposed by analogy to the 3.2.1 per-character `scaled_width` idea; **2.07 keeps it in GameState, not in
  CharacterInfo** (3.2.1 no longer has such fields in GameState - grep over the whole 3.2.1 tree finds no
  `scaled_width` identifier at all). See UNRESOLVED 5.2.

#### 0x3d0 `char_scaled_height[50]` (100 bytes as shorts) - PROPOSED NAME, measured behaviour
* Written at `0xcabc: mov word [eax+edx+0x3d0], cx`, same char*2 indexing, same function and same percent.
* Value ([ebp-0x10]) computed at 0xca33..0xca75 from the height table at 0xce5ac (dword per frame) times percent / 100.
* Zeroed at 0xcc98 when percent == 100.
* Read at `0x12008` (hit test, height half) and at `0xf1a4` and `0xf1d9` in the speech-position code (the
  function that starts near 0xeeec): the speech y is `char.y*Ymult - char_scaled_height[char]` when the entry is
  non-zero, otherwise `- unscaled height`. That is the 2.07 SR-1 changelog entry "Slightly modified speech
  display, so it is always above the character head instead of on top of it".

#### 0x434 `music_master_volume` (int) - CONFIDENT
* Initialised to 0xa0 (160) by the initialiser: `0x1c9cd: mov dword [0xcc0b0], 0xa0`. 3.2.1 also starts at 160
  for the music master volume (0..100 script range + 60 head-room).
* `SetMusicMasterVolume` (0x12fb0) stores `newvol + 0x3c (60)` at 0x12fdd, exactly as 3.2.1 `SetMusicMasterVolume`
  does `play.music_master_volume = newvol+60`.
* Read at `0x12e66` in `update_music_volume` (0x12e48):
  `newvol = music_master_volume + thisroom.options[4] * 30`, clamped to 0..255 (0x12e71..0x12e87).
  The `*30` is visible as `(x<<4) - x` then `lea [edx*2]` = x*30. 3.2.1 `ac.cpp:12970` is the identical line
  `int newvol=play.music_master_volume + ((int)thisroom.options[ST_VOLUME]) * 30;` with `ST_VOLUME = 4`
  (`Common/acroom.h:143`). The 2.07 byte at 0xbaf0d is the 5th room option byte (0xbaf09..0xbaf0d are all read as
  bytes elsewhere), so 0xbaf0d == `thisroom.options[4]`.

#### 0x438 `walkable_areas_on[16]` (16 bytes) - CONFIDENT
* `memset`-style init: `0x1c9db` in the initialiser and `0x7f7b` both store 1 over 0xcc0b4..0xcc0c4 (16 bytes,
  0xcc0b4 = play+0x438).
* `RemoveWalkableArea` (0x12cdc) writes 0: `0x12d0e: mov byte [eax+edx+0x438], 0` with edx = 0xcbc7c.
* `RestoreWalkableArea` (0x12d5c) writes 1 at 0x12d8e. Both then call 0x7f8c (the walkable-area mask rebuild).
* Read at 0x8010 in the walkable-area mask builder (skips entries that are 0).
* 3.2.1 `acruntim.h:559`: `char walkable_areas_on[MAX_WALK_AREAS+1];`. 2.07 accepted range is 1..15 (see the quit
  strings in 3.4), so the array is 16 bytes and index 0 is unused padding - same shape as 3.2.1 with
  MAX_WALK_AREAS = 15.

### 2.4 What the 2.06 layout did NOT have
For completeness: the 2.06 offset map (`play206_state.txt`, play = 0xc24e8, span 0x364) contains offsets
0x000 0x004 0x008 0x00c 0x010 0x014 0x0dc 0x0e0 0x0e4 0x0e8 0x0ec 0x0f0 0x0f4 0x0f8 0x0fc 0x100 0x104 0x108 0x10c 0x29c
- nothing else in the 0x364 span. So the 2.07 fields at 0x29c, 0x2a0, 0x36c, 0x3d0, 0x434, 0x438 are genuinely new
and the 2.06 play+0x29c reference is `inv_order`: `0xb832: movsx eax, word [eax+edx+0x29c]` with edx = 0xc24e8, a read inside the inventory display loop that then indexes `game.invitems` (game+0x8558) - the same loop that in 2.07 reads 0x2a4.

---

## 3. Script export list: 2.07 vs 2.06

### 3.1 How the list and the order were recovered

`setup_script_exports` builds the export table by looping over pairs of (function pointer, name string) and calling
`scAdd_External_Symbol(name, addr)` (import at 0x71b00). Every registration compiles to the same 15-byte
instruction pattern:

```
68 <fn32>        push imm32   ; implementation address (or, for the 5 object exports, the data address)
68 <name32>      push imm32   ; pointer to the name string
e8 <rel32>       call rel32   ; -> 0x71b00  (pc_of_push + 15 + rel32 == 0x71b00)
```

Scanning the raw `.text` bytes for that pattern and filtering on `call target == 0x71b00` inside the block
0x19180..0x19890 yields **100 registrations in program order** for 2.07 (script `regs2.py`, result `regs.json`);
the same scan on 2.06 (block 0x18180..0x18760, `scAdd_External_Symbol` at 0x6f4e4) yields **84**.

Two notes:
* Each registration is exactly 18 bytes: `push fn` (5) + `push name` (5) + `call rel32` (5) + `add esp, 8` (3).
  The detected sites advance by **0x12 for every step in both versions** (checked programmatically: the set of
  consecutive differences is {18} for both 2.06 and 2.07), and the runs are contiguous:
  2.07 runs 0x19183 -> 0x19879 (100 entries, next would be 0x1988b); 2.06 runs 0x18183 -> 0x186eb (84 entries).
  A uniform stride over the whole block is the check that no registration inside the block was missed.
* `character` and `player` are **not** in this block in either version - they are registered elsewhere (not part of
  the diff). The 5 non-function entries at the end (`interface`, `game`, `gs_globals`, `mouse`, `system`) are data
  symbols; the other 95 are function exports.
* Every count was cross-checked against the 2.07 manual `/workspace/ref/re-notes/ags-archives/ags207/DOCS/ags.txt`
  and the 2.07 changelog, which name exactly the same 16 new functions (see 3.3).

### 3.2 2.07 export list, registration order (100 entries)

| idx | registration site | function address | export name | vs 2.06 |
|---|---|---|---|---|
| 0 | 0x19183 | 0x10f8c | `AddInventory` | same |
| 1 | 0x19195 | 0xffe0 | `AnimateObject` | same |
| 2 | 0x191a7 | 0x10728 | `AreCharObjColliding` | same |
| 3 | 0x191b9 | 0x10340 | `AreObjectsColliding` | same |
| 4 | 0x191cb | 0xf994 | `CapturedPrint` | same |
| 5 | 0x191dd | 0xf8a8 | `CaptureScreen` | same |
| 6 | 0x191ef | 0x15074 | `CDAudio` | same |
| 7 | 0x19201 | 0x1478c | `ChangeCharacterView` | **NEW** |
| 8 | 0x19213 | 0x13f0c | `CyclePalette` | same |
| 9 | 0x19225 | 0x14e28 | `Debug` | same |
| 10 | 0x19237 | 0x9f20 | `DisableCursorMode` | same |
| 11 | 0x19249 | 0x13a40 | `DisableInterface` | same |
| 12 | 0x1925b | 0xf5e0 | `Display` | same |
| 13 | 0x1926d | 0xedc8 | `DisplayAt` | same |
| 14 | 0x1927f | 0xf73c | `DisplayMessage` | same |
| 15 | 0x19291 | 0xf6a4 | `DisplaySpeech` | same |
| 16 | 0x192a3 | 0x9dc8 | `EnableCursorMode` | same |
| 17 | 0x192b5 | 0x13a58 | `EnableInterface` | same |
| 18 | 0x192c7 | 0xf938 | `EndCapture` | same |
| 19 | 0x192d9 | 0x14990 | `FaceCharacter` | same |
| 20 | 0x192eb | 0x14828 | `FaceLocation` | same |
| 21 | 0x192fd | 0x13fb0 | `FadeIn` | same |
| 22 | 0x1930f | 0x7ce0 | `FadeOut` | same |
| 23 | 0x19321 | 0x134a4 | `FileClose` | same |
| 24 | 0x19333 | 0x13484 | `FileOpen` | same |
| 25 | 0x19345 | 0x1352c | `FileRead` | same |
| 26 | 0x19357 | 0x135d8 | `FileReadInt` | **NEW** |
| 27 | 0x19369 | 0x134b8 | `FileWrite` | same |
| 28 | 0x1937b | 0x13588 | `FileWriteInt` | **NEW** |
| 29 | 0x1938d | 0x13060 | `GetCurrentMusic` | **NEW** |
| 30 | 0x1939f | 0x1401c | `GetCursorMode` | same |
| 31 | 0x193b1 | 0x14cbc | `GetGlobalInt` | same |
| 32 | 0x193c3 | 0x14540 | `GetInvName` | same |
| 33 | 0x193d5 | 0x14bec | `GetLanguageString` | same |
| 34 | 0x193e7 | 0x14068 | `GetLocationName` | same |
| 35 | 0x193f9 | 0x13f9c | `GetPalette` | same |
| 36 | 0x1940b | 0x145f8 | `GetPlayerCharacter` | same |
| 37 | 0x1941d | 0x14030 | `GiveScore` | same |
| 38 | 0x1942f | 0x13758 | `InterfaceOff` | same |
| 39 | 0x19441 | 0x13638 | `InterfaceOn` | same |
| 40 | 0x19453 | 0x18c58 | `InventoryScreen` | same |
| 41 | 0x19465 | 0x13854 | `IsGamePaused` | same |
| 42 | 0x19477 | 0x10ff8 | `LoseInventory` | **NEW** |
| 43 | 0x19489 | 0x14598 | `MoveCharacter` | same |
| 44 | 0x1949b | 0x145b8 | `MoveCharacterDirect` | **NEW** |
| 45 | 0x194ad | 0x14aec | `MoveCharacterToHotspot` | same |
| 46 | 0x194bf | 0x14a44 | `MoveCharacterToObject` | same |
| 47 | 0x194d1 | 0x145d8 | `MoveObject` | same |
| 48 | 0x194e3 | 0x13ab0 | `NewRoom` | same |
| 49 | 0x194f5 | 0x13b40 | `NewRoomEx` | same |
| 50 | 0x19507 | 0x101d0 | `ObjectOff` | same |
| 51 | 0x19519 | 0x10238 | `ObjectOn` | same |
| 52 | 0x1952b | 0x13870 | `PauseGame` | **NEW** |
| 53 | 0x1953d | 0x10c64 | `PlayFlic` | same |
| 54 | 0x1954f | 0x130e4 | `PlayMusic` | same |
| 55 | 0x19561 | 0x10eb0 | `PlaySound` | same |
| 56 | 0x19573 | 0x12584 | `ProcessClick` | same |
| 57 | 0x19585 | 0x1344c | `QuitGame` | same |
| 58 | 0x19597 | 0x13fc8 | `Random` | same |
| 59 | 0x195a9 | 0x13fe8 | `RefreshMouse` | same |
| 60 | 0x195bb | 0x146f8 | `ReleaseCharacterView` | same |
| 61 | 0x195cd | 0x12cdc | `RemoveWalkableArea` | **NEW** |
| 62 | 0x195df | 0x736c | `RestartGame` | same |
| 63 | 0x195f1 | 0x755c | `RestoreGameDialog` | same |
| 64 | 0x19603 | 0x12d5c | `RestoreWalkableArea` | **NEW** |
| 65 | 0x19615 | 0x110c4 | `RunDialog` | same |
| 66 | 0x19627 | 0x75b8 | `SaveGameDialog` | same |
| 67 | 0x19639 | 0xfaa0 | `SaveScreenShot` | same |
| 68 | 0x1964b | 0x14d38 | `SetBackgroundFrame` | same |
| 69 | 0x1965d | 0x1463c | `SetCharacterView` | same |
| 70 | 0x1966f | 0x9d84 | `SetCursorMode` | same |
| 71 | 0x19681 | 0x9cdc | `SetDefaultCursor` | same |
| 72 | 0x19693 | 0x13c20 | `SetDialogOption` | same |
| 73 | 0x196a5 | 0x13b90 | `SetGameSpeed` | same |
| 74 | 0x196b7 | 0x14c5c | `SetGlobalInt` | same |
| 75 | 0x196c9 | 0x13918 | `SetLabelText` | **NEW** |
| 76 | 0x196db | 0x9c44 | `SetMouseCursor` | same |
| 77 | 0x196ed | 0x12fb0 | `SetMusicMasterVolume` | **NEW** |
| 78 | 0x196ff | 0x13074 | `SetMusicRepeat` | **NEW** |
| 79 | 0x19711 | 0x12f48 | `SetMusicVolume` | **NEW** |
| 80 | 0x19723 | 0xfccc | `SetObjectFrame` | same |
| 81 | 0x19735 | 0x102a8 | `SetObjectGraphic` | same |
| 82 | 0x19747 | 0xfb28 | `SetObjectView` | same |
| 83 | 0x19759 | 0x13f80 | `SetPalette` | same |
| 84 | 0x1976b | 0x13f44 | `SetPalRGB` | same |
| 85 | 0x1977d | 0x133cc | `SetPlayerCharacter` | same |
| 86 | 0x1978f | 0x13024 | `SetSoundVolume` | **NEW** |
| 87 | 0x197a1 | 0x13e48 | `ShakeScreen` | **NEW** |
| 88 | 0x197b3 | 0x14b98 | `StopMoving` | same |
| 89 | 0x197c5 | 0x1520c | `StrCat` | same |
| 90 | 0x197d7 | 0xa2ff4 | `StrComp` | same |
| 91 | 0x197e9 | 0xa363c | `StrCopy` | same |
| 92 | 0x197fb | 0xa326c | `StrLen` | same |
| 93 | 0x1980d | 0x1387c | `UnPauseGame` | **NEW** |
| 94 | 0x1981f | 0x10b20 | `Wait` | same |
| 95 | 0x19831 | 0xbe058 | `interface` | object |
| 96 | 0x19843 | 0xcbc7c | `game` | object |
| 97 | 0x19855 | 0xcbc90 | `gs_globals` | object |
| 98 | 0x19867 | 0xd0684 | `mouse` | object |
| 99 | 0x19879 | 0xd068c | `system` | object |

### 3.3 Diff against the 2.06 list

* 2.06: 84 registrations (79 functions + 5 object exports).
* 2.07: 100 registrations (95 functions + 5 object exports).
* **Removed: none.**
* **Order of all 84 common names is identical** in the two registration streams (verified programmatically:
  filtering either stream down to the names present in both gives the same sequence). The registrations are
  emitted alphabetically, and the 16 new names slot in alphabetically - no existing registration changed class
  position relative to another.
* **Added: 16**, all new function exports:

| new export | impl address | changelog section |
|---|---|---|
| ChangeCharacterView | 0x1478c | 2.07 base |
| FileReadInt | 0x135d8 | 2.07 base |
| FileWriteInt | 0x13588 | 2.07 base |
| GetCurrentMusic | 0x13060 | 2.07 base |
| LoseInventory | 0x10ff8 | 2.07 base |
| MoveCharacterDirect | 0x145b8 | 2.07 base |
| PauseGame | 0x13870 | 2.07 base |
| RemoveWalkableArea | 0x12cdc | 2.07 SR-1 |
| RestoreWalkableArea | 0x12d5c | 2.07 SR-1 |
| SetLabelText | 0x13918 | 2.07 base |
| SetMusicMasterVolume | 0x12fb0 | 2.07 SR-1 |
| SetMusicRepeat | 0x13074 | 2.07 base |
| SetMusicVolume | 0x12f48 | 2.07 base |
| SetSoundVolume | 0x13024 | 2.07 SR-1 |
| ShakeScreen | 0x13e48 | 2.07 SR-1 |
| UnPauseGame | 0x1387c | 2.07 base |

That matches the changelog exactly:
* 2.07 (April 2000): "Added text script functions GetCurrentMusic, SetMusicRepeat, SetMusicVolume,
  MoveCharacterDirect, ChangeCharacterView, PauseGame, UnPauseGame, LoseInventory, SetLabelText, FileWriteInt and
  FileReadInt" (11 functions).
* 2.07 SR-1 (May 2000): "Added text script functions ShakeScreen, SetMusicMasterVolume and SetSoundVolume,
  RemoveWalkableArea, RestoreWalkableArea" (5 functions).

### 3.4 The 16 new exports: annotated disassembly, C, verbatim quit() strings

Common helpers named below (all inferred from the call sites; see UNRESOLVED 5.5):

| address | identification | evidence |
|---|---|---|
| 0xd670 | `quit(const char *)` | reached only from error paths; takes one string pointer |
| 0x1cd70 | `is_valid_character(int)` | called by ChangeCharacterView; compares against `game.numcharacters` |
| 0x7f8c | walkable-area mask rebuild (`redo_walkable_areas`) | called right after writing walkable_areas_on, touches 0x8010 reader |
| 0xbac0 | `update_invorder(void)` | walks `inv_order` (play+0x2a4) and writes play+0xec/0xe4/0xe8 |
| 0x12e48 | `update_music_volume(void)` | reads music_master_volume and thisroom.options[4] |
| 0x12478 | `walk_character(cc, x, y, direct, arg5)` | shared by MoveCharacter, MoveCharacterDirect, FaceCharacter etc. |
| 0xa32c8 | `fputc(int ch, FILE *h)` | called as fputc('I', h) in FileWriteInt |
| 0xa3568 | 3-byte little-endian int writer, `write_int3(int v, FILE *h)` | called by FileWrite and FileWriteInt |
| 0xa3738 | 3-byte little-endian int reader, `read_int3(FILE *h)` | called by FileRead and FileReadInt |
| 0xa34e0 | `fgetc(FILE *h)` | FileReadInt |
| 0xa326c | `strlen(const char *)` | also the StrLen export (0xa326c) |
| 0xa363c | `strcpy(char *, const char *)` | also the StrCopy export (0xa363c) |
| 0xa49d4 | `delay(int ms)` | ShakeScreen passes 50 |
| 0x17e0 | `Bitmap *create_bitmap(w, h, depth, ...)` | ShakeScreen passes (0,0,ScreenWidth-1,ScreenHeight-1) |
| 0x2384 | `raw_zoom_blit` / `draw to screen with offset` | ShakeScreen calls it 41 times with y offset |
| 0x3cc5c | `free_bitmap(Bitmap *)` | ShakeScreen |
| 0x4a4ac | sound volume setter, `set_volume(int vol, int chan)` (inferred) | SetSoundVolume passes (v, -1) |

#### 3.4.1 `GetCurrentMusic` - 0x13060 (0x13060..0x13071)

Registration idx 29, site 0x1938d. Prototype: `int GetCurrentMusic(void)`.

```
0x00013060      push  ebp                      ; prologue
0x00013061      mov   ebp, esp
0x00013063      mov   edx, dword [0xcbf18]      ; play + 0x29c = play.cur_music_number
0x00013069      mov   eax, edx                  ; return in eax (cdecl 3-byte int slot)
0x0001306b      jmp   0x13070                  ; msvc-style jump to epilogue
0x00013070      leave
0x00013071      ret
```

```c
int GetCurrentMusic(void) {
  return play.cur_music_number;          /* GameState + 0x29c */
}
```

quit() strings: none.

#### 3.4.2 `SetMusicRepeat` - 0x13074 (0x13074..0x13080)

Registration idx 78, site 0x196ff. Prototype: `void SetMusicRepeat(int loopflag)`.

```
0x00013074      push  ebp
0x00013075      mov   ebp, esp
0x00013077      mov   eax, dword [arg_4h]       ; loopflag   (eax = [ebp+8])
0x0001307a      mov   dword [0xcbf1c], eax     ; play + 0x2a0 = play.music_repeat
0x0001307f      leave
0x00013080      ret
```

```c
void SetMusicRepeat(int loopflag) {
  play.music_repeat = loopflag;          /* GameState + 0x2a0 */
}
```

quit() strings: none.

#### 3.4.3 `SetMusicVolume` - 0x12f48 (0x12f48..0x12f78)

Registration idx 79, site 0x19711. Prototype: `void SetMusicVolume(int newvol)`.

```
0x00012f48      push  ebp
0x00012f49      mov   ebp, esp
0x00012f4b      cmp   dword [arg_4h], 0x00      ; newvol <= 0 ?
0x00012f4f      jle   0x12f5c                   ; yes -> quit (lower bound is exclusive)
0x00012f51      cmp   dword [arg_4h], 0x05      ; newvol > 5 ?
0x00012f55      jnle  0x12f5c
0x00012f57      jmp   0x12f69                   ; 1 <= newvol <= 5 -> accept
0x00012f5c      push  0x12f0b                   ; "!SetMusicVolume: invalid volume number. Must be from 1 to 5."
0x00012f61      call  0xd670                     ; quit()
0x00012f66      add   esp, 0x04
; ---------- accept path (0x12f69) ----------
0x00012f69      mov   al, byte [arg_4h]         ; (char)newvol
0x00012f6c      mov   byte [0xbaf0d], al        ; thisroom.options[ST_VOLUME] = newvol  (options[4])
0x00012f72      call  0x12e48                    ; update_music_volume()
0x00012f77      leave
0x00012f78      ret
```

```c
void SetMusicVolume(int newvol) {
  if ((newvol < 1) || (newvol > 5))
    quit("!SetMusicVolume: invalid volume number. Must be from 1 to 5.");
  thisroom.options[ST_VOLUME /* 4 */] = (char)newvol;   /* abs 0xbaf0d */
  update_music_volume();                                /* 0x12e48 */
}
```

**Delta vs 3.2.1:** 3.2.1 (`ac.cpp:18371`) accepts `newvol` in -3..5 and its quit string reads
`Must be from -3 to 5.`; the 2.07 binary accepts **1..5** only and says `Must be from 1 to 5.`. The rest is
identical (`thisroom.options[ST_VOLUME]=newvol; update_music_volume();`).

Verbatim quit() string at 0x12f0b:
```
!SetMusicVolume: invalid volume number. Must be from 1 to 5.
```

#### 3.4.4 `SetMusicMasterVolume` - 0x12fb0 (0x12fb0..0x12fec)

Registration idx 77, site 0x196ed. Prototype: `void SetMusicMasterVolume(int newvol)`.

```
0x00012fb0      push  ebp
0x00012fb1      mov   ebp, esp
0x00012fb3      push  ebx
0x00012fb4      mov   eax, dword [arg_4h]
0x00012fb7      shr   eax, 0x1f                 ; sign bit
0x00012fba      cmp   dword [arg_4h], 0x64      ; newvol > 100 ?
0x00012fbe      setnle cl
0x00012fc1      movzx edx, cl
0x00012fc4      or    al, dl                    ; (newvol < 0) | (newvol > 100)
0x00012fc6      test  al, al
0x00012fc8      jz    0x12fd7
0x00012fca      push  0x12f79                   ; "!SetSoundVolume: invalid volume - must be from 0-100"
0x00012fcf      call  0xd670                     ; quit()   <-- string says SetSoundVolume (engine typo)
0x00012fd4      add   esp, 0x04
0x00012fd7      mov   ebx, dword [arg_4h]
0x00012fda      add   ebx, 0x3c                  ; newvol + 60
0x00012fdd      mov   dword [0xcc0b0], ebx       ; play + 0x434 = play.music_master_volume
0x00012fe3      call  0x12e48                    ; update_music_volume()
0x00012fe8      mov   ebx, [var_8h]              ; restore ebx (msvc saved-register idiom)
0x00012feb      leave
0x00012fec      ret
```

```c
void SetMusicMasterVolume(int newvol) {
  if ((newvol < 0) || (newvol > 100))
    quit("!SetSoundVolume: invalid volume - must be from 0-100");   /* verbatim: copy/paste bug */
  play.music_master_volume = newvol + 60;      /* GameState + 0x434 */
  update_music_volume();                       /* 0x12e48 */
}
```

**Note:** the quit string really does say `SetSoundVolume` in the 2.07 binary (0x12f79) although the function is
`SetMusicMasterVolume` and the range is 0..100. 3.2.1 (`ac.cpp:18378`) has the same range but the corrected text
`!SetMusicMasterVolume: invalid volume - must be from 0-100`.

Verbatim quit() string at 0x12f79:
```
!SetSoundVolume: invalid volume - must be from 0-100
```

#### 3.4.5 `SetSoundVolume` - 0x13024 (0x13024..0x1305c)

Registration idx 86, site 0x1978f. Prototype: `void SetSoundVolume(int newvol)`.

```
0x00013024      push  ebp
0x00013025      mov   ebp, esp
0x00013027      mov   eax, dword [arg_4h]
0x0001302a      shr   eax, 0x1f                 ; sign bit
0x0001302d      cmp   dword [arg_4h], 0xff      ; newvol > 255 ?
0x00013034      setnle cl
0x00013037      movzx edx, cl
0x0001303a      or    al, dl                   ; (newvol < 0) | (newvol > 255)
0x0001303c      test  al, al
0x0001303e      jz    0x1304d
0x00013040      push  0x12fed                   ; "!SetSoundVolume: invalid volume - must be from 0-255"
0x00013045      call  0xd670                     ; quit()
0x0001304a      add   esp, 0x04
0x0001304d      push  0xffffffff                ; channel = -1 (all / legacy sounds)
0x0001304f      mov   eax, dword [arg_4h]
0x00013052      push  eax                       ; volume = newvol
0x00013053      call  0x4a4ac                    ; set_volume(newvol, -1)  [inferred name]
0x00013058      add   esp, 0x08
0x0001305b      leave
0x0001305c      ret
```

```c
void SetSoundVolume(int newvol) {
  if ((newvol < 0) || (newvol > 255))
    quit("!SetSoundVolume: invalid volume - must be from 0-255");
  set_volume(newvol, -1);          /* 0x4a4ac(newvol, -1); semantics in UNRESOLVED 5.4 */
}
```

**Delta vs 3.2.1:** 3.2.1 (`ac.cpp:18385`) additionally stores `play.sound_volume = newvol;` and calls
`Game_SetAudioTypeVolume` twice plus `update_ambient_sound_vol()`. **2.07 has no such GameState field and does not
call them** - it only forwards the value to one sound-volume entry point. That is a real behavioural delta, not a
disassembly gap: a search of the 2.07 GameState (0x448 bytes) found no second volume integer besides
`music_master_volume` at 0x434.

Verbatim quit() string at 0x12fed:
```
!SetSoundVolume: invalid volume - must be from 0-255
```

#### 3.4.6 `PauseGame` - 0x13870 (0x13870..0x1387a)

Registration idx 52, site 0x1952b. Prototype: `void PauseGame(void)`.

```
0x00013870      push  ebp
0x00013871      mov   ebp, esp
0x00013873      inc   dword [0xc99b8]           ; game_paused++
0x00013879      leave
0x0001387a      ret
```

```c
void PauseGame(void) {
  game_paused++;          /* global int at 0xc99b8, read by IsGamePaused (0x13854) */
}
```

quit() strings: none. 2.07 matches 3.2.1 (`ac.cpp:5254`) minus the (nonexistent) debug console print.

#### 3.4.7 `UnPauseGame` - 0x1387c (0x1387c..0x13886)

Registration idx 93, site 0x1980d. Prototype: `void UnPauseGame(void)`.

```
0x0001387c      push  ebp
0x0001387d      mov   ebp, esp
0x0001387f      dec   dword [0xc99b8]           ; game_paused--   (UNCONDITIONAL)
0x00013885      leave
0x00013886      ret
```

```c
void UnPauseGame(void) {
  game_paused--;          /* no "if (game_paused > 0)" guard in 2.07 */
}
```

quit() strings: none. **Delta vs 3.2.1:** 3.2.1 (`ac.cpp:5258`) guards with `if (game_paused > 0)`; 2.07 does not,
so an unmatched `UnPauseGame()` drives the counter negative and the game stays "not paused".

#### 3.4.8 `MoveCharacterDirect` - 0x145b8 (0x145b8..0x145d4)

Registration idx 44, site 0x1949b. Prototype: `void MoveCharacterDirect(int chac, int tox, int toy)`.

```
0x000145b8      push  ebp
0x000145b9      mov   ebp, esp
0x000145bb      push  0x00                      ; arg5 = 0
0x000145bd      push  0x01                      ; arg4 = direct = 1
0x000145bf      mov   eax, dword [arg_ch]       ; toy
0x000145c2      push  eax
0x000145c3      mov   eax, dword [arg_8h]       ; tox
0x000145c6      push  eax
0x000145c7      mov   eax, dword [arg_4h]       ; chac
0x000145ca      push  eax
0x000145cb      call  0x12478                   ; walk_character(chac, tox, toy, 1, 0)
0x000145d0      add   esp, 0x14
0x000145d3      leave
0x000145d4      ret
```

```c
void MoveCharacterDirect(int chac, int tox, int toy) {
  walk_character(chac, tox, toy, 1, 0);   /* 0x12478 */
}
```

For comparison, the pre-existing `MoveCharacter` (0x14598, registration idx 43) is the same wrapper with the 4th
argument 0:
```
0x00014598      push  ebp
0x00014599      mov   ebp, esp
0x0001459b      push  0x0
0x0001459d      push  0x0                      ; arg4 = direct = 0
0x0001459f      mov   eax, dword [ebp+0x10]     ; toy
0x000145a2      push  eax
0x000145a3      mov   eax, dword [ebp+0xc]      ; tox
0x000145a6      push  eax
0x000145a7      mov   eax, dword [ebp+0x8]      ; chac
0x000145aa      push  eax
0x000145ab      call  0x12478
0x000145b0      add   esp, 0x14
```
This is the same 0/1 split as 3.2.1 `ac.cpp:21421` (`MoveCharacter`) / `ac.cpp:21424` (`MoveCharacterDirect`),
except that 3.2.1 passes `true` in the 5th slot while 2.07 passes 0 in both wrappers.

quit() strings: none.

#### 3.4.9 `RemoveWalkableArea` - 0x12cdc (0x12cdc..0x12d1c)

Registration idx 61, site 0x195cd. Prototype: `void RemoveWalkableArea(int areanum)`.

```
0x00012cdc      push  ebp
0x00012cdd      mov   ebp, esp
0x00012cdf      cmp   dword [arg_4h], 0x00       ; areanum <= 0 ?
0x00012ce3      setle dl
0x00012ce6      movzx eax, dl
0x00012ce9      cmp   dword [arg_4h], 0x0f       ; areanum > 15 ?
0x00012ced      setnle cl
0x00012cf0      movzx edx, cl
0x00012cf3      or    al, dl                    ; (areanum < 1) | (areanum > 15)
0x00012cf5      test  al, al
0x00012cf7      jz    0x12d06
0x00012cf9      push  0x12ca1                    ; "!RemoveWalkableArea: invalid area number specified (1-15)."
0x00012cfe      call  0xd670                      ; quit()
0x00012d03      add   esp, 0x04
0x00012d06      mov   eax, dword [arg_4h]
0x00012d09      mov   edx, 0xcbc7c                ; play
0x00012d0e      mov   byte [eax+edx+0x438], 0x00    ; play.walkable_areas_on[areanum] = 0
0x00012d16      call  0x7f8c                     ; redo_walkable_areas()
0x00012d1b      leave
0x00012d1c      ret
```

```c
void RemoveWalkableArea(int areanum) {
  if ((areanum < 1) || (areanum > 15))
    quit("!RemoveWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[areanum] = 0;    /* GameState + 0x438 */
  redo_walkable_areas();                  /* 0x7f8c */
}
```

Verbatim quit() string at 0x12ca1:
```
!RemoveWalkableArea: invalid area number specified (1-15).
```
(note the trailing full stop; 3.2.1 `ac.cpp:18134` uses the same text without the full stop and also refreshes
afterwards)

#### 3.4.10 `RestoreWalkableArea` - 0x12d5c (0x12d5c..0x12d9c)

Registration idx 64, site 0x19603. Prototype: `void RestoreWalkableArea(int areanum)`.

```
0x00012d5c      push  ebp
0x00012d5d      mov   ebp, esp
0x00012d5f      cmp   dword [arg_4h], 0x00       ; areanum <= 0 ?
0x00012d63      setle dl
0x00012d66      movzx eax, dl
0x00012d69      cmp   dword [arg_4h], 0x0f       ; areanum > 15 ?
0x00012d6d      setnle cl
0x00012d70      movzx edx, cl
0x00012d73      or    al, dl
0x00012d75      test  al, al
0x00012d77      jz    0x12d86
0x00012d79      push  0x12d1d                    ; "!RestoreWalkableArea: invalid area number specified (1-15)."
0x00012d7e      call  0xd670                      ; quit()
0x00012d83      add   esp, 0x04
0x00012d86      mov   eax, dword [arg_4h]
0x00012d89      mov   edx, 0xcbc7c                ; play
0x00012d8e      mov   byte [eax+edx+0x438], 0x01    ; play.walkable_areas_on[areanum] = 1
0x00012d96      call  0x7f8c                     ; redo_walkable_areas()
0x00012d9b      leave
0x00012d9c      ret
```

```c
void RestoreWalkableArea(int areanum) {
  if ((areanum < 1) || (areanum > 15))
    quit("!RestoreWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[areanum] = 1;    /* GameState + 0x438 */
  redo_walkable_areas();                  /* 0x7f8c */
}
```

Verbatim quit() string at 0x12d1d:
```
!RestoreWalkableArea: invalid area number specified (1-15).
```

#### 3.4.11 `LoseInventory` - 0x10ff8 (0x10ff8..0x11098)

Registration idx 42, site 0x19477. Prototype: `void LoseInventory(int what)`.

```
0x00010ff8      push  ebp
0x00010ff9      mov   ebp, esp
0x00010ffb      push  ebx
0x00010ffc      mov   eax, dword [arg_4h]
0x00010fff      shr   eax, 0x1f                 ; sign bit
0x00011002      cmp   dword [arg_4h], 0x63      ; what > 99 ?
0x00011006      setnle cl
0x00011009      movzx edx, cl
0x0001100c      or    al, dl                   ; (what < 0) | (what > 99)
0x0001100e      test  al, al
0x00011010      jz    0x1101f
0x00011012      push  0x10fcf                   ; "!LoseInventory: invalid inventory number"
0x00011017      call  0xd670                     ; quit()
0x0001101c      add   esp, 0x04
; --- chap = current player character (pointer global 0xd0680) ---
0x0001101f      mov   eax, dword [0xd0680]      ; chap
0x00011024      mov   edx, dword [arg_4h]
0x00011027      mov   ecx, edx
0x00011029      lea   edx, dword [ecx*2]
0x00011030      cmp   word [edx+eax+0x44], 0x00  ; chap->inv[what] <= 0 ?   (inv at +0x44, shorts)
0x00011036      jle   0x1104e
0x00011038      mov   eax, dword [0xd0680]
0x0001103d      mov   edx, dword [arg_4h]
0x00011040      mov   ecx, edx
0x00011042      lea   edx, dword [ecx*2]
0x00011049      dec   word [edx+eax+0x44]     ; chap->inv[what]--
; --- clear the active inventory cursor if it is now empty ---
0x0001104e      mov   eax, dword [0xd0680]
0x00011053      mov   edx, dword [eax+0x34]     ; chap->activeinv
0x00011056      cmp   dword [arg_4h], edx       ; what == activeinv ?
0x00011059      setz  dl
0x0001105c      movzx eax, dl
0x0001105f      mov   edx, dword [0xd0680]
0x00011065      mov   ecx, dword [arg_4h]
0x00011068      mov   ebx, ecx
0x0001106a      lea   ecx, dword [ebx*2]
0x00011071      cmp   word [ecx+edx+0x44], 0x00  ; chap->inv[what] <= 0 ?
0x00011077      setle cl
0x0001107a      movzx edx, cl
0x0001107d      and   al, dl                   ; both conditions
0x0001107f      test  al, al
0x00011081      jz    0x1108f
0x00011083      mov   eax, dword [0xd0680]
0x00011088      mov   dword [eax+0x34], 0xffffffff  ; chap->activeinv = -1
0x0001108f      call  0xbac0                     ; update_invorder()
0x00011094      mov   ebx, [var_8h]              ; restore ebx
0x00011097      leave
0x00011098      ret
```

```c
void LoseInventory(int what) {
  if ((what < 0) || (what > 99))
    quit("!LoseInventory: invalid inventory number");
  CharacterInfo *chap = &game.chars[game.playercharacter];   /* via pointer global 0xd0680 */
  if (chap->inv[what] > 0)          /* short inv[100], offset +0x44 */
    chap->inv[what]--;
  if ((chap->activeinv == what) && (chap->inv[what] < 1))    /* activeinv offset +0x34 */
    chap->activeinv = -1;
  update_invorder();                /* 0xbac0 */
}
```

**Delta vs 3.2.1:** 3.2.1 (`acchars.cpp:998 Character_LoseInventory`) takes a `ScriptInvItem *` and a
`CharacterInfo *` and also updates the inventory window and calls `update_inv_cursor`; 2.07 reads the item number as a
plain int 0..99 and always acts on the player character. The `update_invorder()` call is the 2.07 way of refreshing
the inventory display.

Verbatim quit() string at 0x10fcf:
```
!LoseInventory: invalid inventory number
```

#### 3.4.12 `ChangeCharacterView` - 0x1478c (0x1478c..0x147fc)

Registration idx 7, site 0x19201. Prototype: `void ChangeCharacterView(int chaa, int vii)`.

```
0x0001478c      push  ebp
0x0001478d      mov   ebp, esp
0x0001478f      sub   esp, 0x04
0x00014792      mov   eax, dword [arg_4h]       ; chaa
0x00014795      push  eax
0x00014796      call  0x1cd70                   ; is_valid_character(chaa)  [inferred name]
0x0001479b      add   esp, 0x04
0x0001479e      mov   eax, eax
0x000147a0      test  eax, eax
0x000147a2      jnz   0x147b1                  ; valid -> continue
0x000147a4      push  0x14758                   ; "!ChangeCharacterView: invalid character specified"
0x000147a9      call  0xd670                     ; quit()
0x000147ae      add   esp, 0x04
0x000147b1      dec   dword [arg_8h]           ; vii--   (script views are 1-based)
0x000147b4      mov   edx, dword [arg_4h]
0x000147b7      mov   eax, edx
0x000147b9      shl   eax, 0x02                 ; c*4
0x000147bc      add   eax, edx                  ; c*5
0x000147be      mov   edx, eax
0x000147c0      shl   edx, 0x06                 ; c*5*64 = c*0x140 = c*sizeof(CharacterInfo)
0x000147c3      mov   ecx, dword [0xc0494]      ; game.chars (base pointer)
0x000147c9      add   ecx, edx
0x000147cb      mov   dword [var_8h], ecx       ; chap = &game.chars[chaa]
0x000147ce      mov   eax, dword [var_8h]
0x000147d1      mov   edx, dword [arg_8h]
0x000147d4      mov   dword [eax], edx          ; chap->defview = vii          (+0x00)
0x000147d6      mov   eax, dword [var_8h]
0x000147d9      mov   edx, dword [arg_8h]
0x000147dc      mov   dword [eax+0x08], edx     ; chap->view    = vii          (+0x08)
0x000147df      mov   eax, dword [var_8h]
0x000147e2      mov   word [eax+0x3e], 0x00     ; chap->animating = 0           (+0x3e, short)
0x000147e8      mov   eax, dword [var_8h]
0x000147eb      mov   word [eax+0x3a], 0x00     ; chap->frame   = 0             (+0x3a, short)
0x000147f1      mov   eax, dword [var_8h]
0x000147f4      mov   dword [eax+0x1c], 0x00    ; chap->wait    = 0             (+0x1c, int)
0x000147fb      leave
0x000147fc      ret
```

```c
void ChangeCharacterView(int chaa, int vii) {
  if (!is_valid_character(chaa))
    quit("!ChangeCharacterView: invalid character specified");
  vii--;                                    /* 1-based script view -> 0-based engine view */
  CharacterInfo *chap = &game.chars[chaa];  /* stride 0x140, chars pointer at 0xc0494 */
  chap->defview = vii;      /* +0x00 */
  chap->view = vii;         /* +0x08 */
  chap->animating = 0;      /* +0x3e (short) */
  chap->frame = 0;          /* +0x3a (short) */
  chap->wait = 0;           /* +0x1c (int) */
}
```

The CharacterInfo field offsets above (defview 0, view 8, wait 0x1c, frame 0x3a, animating 0x3e) were verified
independently against the pre-existing `SetCharacterView` (0x1463c) and `ReleaseCharacterView` (0x146f8), which
touch the same fields with the same stride.
**Delta vs 3.2.1:** 3.2.1 (`ac.cpp:21527` -> `acchars.cpp:657 Character_ChangeView`) also calls
`suspend()`/`Character_UpdateChare`-style bookkeeping; 2.07 just resets the five fields.

Verbatim quit() string at 0x14758:
```
!ChangeCharacterView: invalid character specified
```

#### 3.4.13 `FileWriteInt` - 0x13588 (0x13588..0x135aa)

Registration idx 28, site 0x1937b. Prototype: `void FileWriteInt(FILE *haa, int into)` (script signature
`FileWriteInt(handle, value)`; the engine wrapper passes the FILE pointer first, as the existing FileWrite does).

```
0x00013588      push  ebp
0x00013589      mov   ebp, esp
0x0001358b      mov   eax, dword [arg_4h]       ; haa  (FILE *)
0x0001358e      push  eax
0x0001358f      push  0x49                      ; 'I'  (0x49)
0x00013591      call  0xa32c8                   ; fputc('I', haa)
0x00013596      add   esp, 0x08
0x00013599      mov   eax, dword [arg_4h]       ; haa
0x0001359c      push  eax
0x0001359d      mov   eax, dword [arg_8h]       ; into  (the int value)
0x000135a0      push  eax
0x000135a1      call  0xa3568                   ; write_int3(into, haa)  -> 3 little-endian bytes
0x000135a6      add   esp, 0x08
0x000135a9      leave
0x000135aa      ret
```

```c
void FileWriteInt(FILE *haa, int into) {
  fputc('I', haa);        /* 0xa32c8 */
  write_int3(into, haa);  /* 0xa3568: three bytes, little-endian */
}
```

quit() strings: none in this function.

**Important format note:** 2.07 does not use `putw()` for this: the same 3-byte helper 0xa3568 is now also used by
the rewritten `FileWrite` (0x134b8), which writes `strlen+1` through 0xa3568. `FileRead` (0x1352c) therefore reads its
length with the same helper 0xa3738 and enforces `>0xc7 or <=0` with a quit string at 0x134ff. So the 2.07 file
format is `1 tag byte + 3 bytes value` per integer, not the 2-byte `putw`. (Whether 2.06 already had this was not
checked - see UNRESOLVED 5.6.)

#### 3.4.14 `FileReadInt` - 0x135d8 (0x135d8..0x13611)

Registration idx 26, site 0x19357. Prototype: `int FileReadInt(FILE *haa)`.

```
0x000135d8      push  ebp
0x000135d9      mov   ebp, esp
0x000135db      mov   eax, dword [arg_4h]       ; haa
0x000135de      push  eax
0x000135df      call  0xa34e0                   ; fgetc(haa)
0x000135e4      add   esp, 0x04
0x000135e7      mov   eax, eax
0x000135e9      cmp   eax, 0x49                  ; == 'I' ?
0x000135ec      jz    0x135fb
0x000135ee      push  0x135ab                   ; "!FileReadInt: File read back in wrong order"
0x000135f3      call  0xd670                     ; quit()
0x000135f8      add   esp, 0x04
0x000135fb      mov   eax, dword [arg_4h]       ; haa
0x000135fe      push  eax
0x000135ff      call  0xa3738                   ; read_int3(haa)  -> int
0x00013604      add   esp, 0x04
0x00013607      mov   edx, eax
0x00013609      mov   eax, edx
0x0001360b      jmp   0x13610
0x00013610      leave
0x00013611      ret
```

```c
int FileReadInt(FILE *haa) {
  int c = fgetc(haa);          /* 0xa34e0 */
  if (c != 'I')
    quit("!FileReadInt: File read back in wrong order");
  return read_int3(haa);       /* 0xa3738: reads 3 bytes into a 32-bit int */
}
```

Verbatim quit() string at 0x135ab:
```
!FileReadInt: File read back in wrong order
```

#### 3.4.15 `SetLabelText` - 0x13918 (0x13918..0x13a3f)

Registration idx 75, site 0x196c9. Prototype: `void SetLabelText(int guin, int objn, const char *newtx)`.

```
0x00013918      push  ebp
0x00013919      mov   ebp, esp
0x0001391b      sub   esp, 0x04
0x0001391e      push  ebx
0x0001391f      mov   eax, dword [arg_ch]        ; newtx
0x00013922      push  eax
0x00013923      call  0xa326c                    ; strlen(newtx)   [same as the StrLen export]
0x00013928      add   esp, 0x04
0x0001392b      mov   eax, eax
0x0001392d      cmp   eax, 0xbe                 ; > 190 ?
0x00013932      jbe   0x13941
0x00013934      push  0x13887                    ; "SetLabelText: text too long"  (no leading !)
0x00013939      call  0xd670                      ; quit()
0x0001393e      add   esp, 0x04
; --- GUI number range check ---
0x00013941      mov   eax, dword [arg_4h]
0x00013944      shr   eax, 0x1f                 ; sign bit of guin
0x00013947      mov   edx, dword [arg_4h]
0x0001394a      cmp   dword [0xc8644], edx       ; game.numguis <= guin ?
0x00013950      setle cl
0x00013953      movzx edx, cl
0x00013956      or    al, dl                   ; (guin < 0) | (numguis <= guin)
0x00013958      test  al, al
0x0001395a      jz    0x13969
0x0001395c      push  0x138a3                    ; "SetLabelText: invalid GUI number"
0x00013961      call  0xd670                      ; quit()
0x00013966      add   esp, 0x04
; --- object number range check; gui struct stride 0x184 (388) ---
0x00013969      mov   eax, dword [arg_8h]
0x0001396c      shr   eax, 0x1f                 ; sign bit of objn
0x0001396f      mov   edx, dword [arg_4h]        ; guin
0x00013972      mov   ecx, edx
0x00013974      add   ecx, ecx                  ; g*2
0x00013976      add   ecx, edx                  ; g*3
0x00013978      mov   ebx, ecx
0x0001397a      shl   ebx, 0x05                 ; g*3*32
0x0001397d      add   ebx, edx                  ; + g
0x0001397f      lea   edx, dword [ebx*4]        ; *4  = g*388 = g*0x184
0x00013986      mov   ecx, dword [0xc99d8]       ; guis[] base
0x0001398c      mov   ebx, dword [arg_8h]        ; objn
0x0001398f      cmp   dword [ecx+edx+0x3c], ebx  ; guis[g].numcontrols <= objn ?
0x00013993      setle cl
0x00013996      movzx edx, cl
0x00013999      or    al, dl
0x0001399b      test  al, al
0x0001399d      jz    0x139ac
0x0001399f      push  0x138c4                    ; "SetLabelTexT: invalid object number"  (capital T!)
0x000139a4      call  0xd670                      ; quit()
0x000139a9      add   esp, 0x04
; --- control type check: (id >> 16) == 2 means "label" ---
0x000139ac      mov   eax, dword [arg_4h]
0x000139af      mov   edx, eax
0x000139b1      add   edx, edx
0x000139b3      add   edx, eax
0x000139b5      mov   ecx, edx
0x000139b7      shl   ecx, 0x05
0x000139ba      add   ecx, eax
0x000139bc      lea   eax, dword [ecx*4]        ; guin*0x184
0x000139c3      mov   edx, dword [0xc99d8]       ; guis[]
0x000139c9      mov   ecx, dword [arg_8h]
0x000139cc      mov   ebx, ecx
0x000139ce      lea   ecx, dword [ebx*4]        ; objn*4
0x000139d5      add   eax, edx
0x000139d7      mov   edx, dword [ecx+eax+0x10c] ; control type/id word (array of 4-byte entries at +0x10c)
0x000139de      sar   edx, 0x10               ; >> 16
0x000139e1      cmp   edx, 0x02                ; == 2 (label) ?
0x000139e4      jz    0x139f3
0x000139e6      push  0x138e8                    ; "SetLabelText: specified control is not a label"
0x000139eb      call  0xd670                      ; quit()
0x000139f0      add   esp, 0x04
; --- fetch the label object pointer and copy the text into it ---
0x000139f3      mov   eax, dword [arg_4h]
0x000139f6      mov   edx, eax
0x000139f8      add   edx, edx
0x000139fa      add   edx, eax
0x000139fc      mov   ecx, edx
0x000139fe      shl   ecx, 0x05
0x00013a01      add   ecx, eax
0x00013a03      lea   eax, dword [ecx*4]        ; guin*0x184
0x00013a0a      mov   edx, dword [0xc99d8]       ; guis[]
0x00013a10      mov   ecx, dword [arg_8h]
0x00013a13      mov   ebx, ecx
0x00013a15      lea   ecx, dword [ebx*4]        ; objn*4
0x00013a1c      add   eax, edx
0x00013a1e      mov   edx, dword [ecx+eax+0x94] ; control object pointer (array of 4-byte pointers at +0x94)
0x00013a25      mov   dword [var_8h], edx
0x00013a28      mov   eax, dword [arg_ch]        ; newtx
0x00013a2b      push  eax
0x00013a2c      mov   eax, dword [var_8h]
0x00013a2f      add   eax, 0x20                 ; label object + 0x20 == its text buffer
0x00013a32      push  eax
0x00013a33      call  0xa363c                    ; strcpy(label->text, newtx)  [same as the StrCopy export]
0x00013a38      add   esp, 0x08
0x00013a3b      mov   ebx, [var_ch]               ; restore ebx
0x00013a3e      leave
0x00013a3f      ret
```

```c
void SetLabelText(int guin, int objn, const char *newtx) {
  if ((unsigned)strlen(newtx) > 190)
    quit("SetLabelText: text too long");
  if ((guin < 0) || (game.numguis <= guin))                 /* numguis at 0xc8644 */
    quit("SetLabelText: invalid GUI number");
  if ((objn < 0) || (guis[guin].numcontrols <= objn))       /* guis[] at 0xc99d8, stride 0x184 */
    quit("SetLabelTexT: invalid object number");
  if ((guis[guin].controls[objn].typeid >> 16) != 2)        /* +0x10c array, label type == 2 */
    quit("SetLabelText: specified control is not a label");
  strcpy((char *)guis[guin].controls[objn].object + 0x20, newtx);
}
```

Verbatim quit() strings (four, in order):
```
0x13887  SetLabelText: text too long
0x138a3  SetLabelText: invalid GUI number
0x138c4  SetLabelTexT: invalid object number          <-- capital T in the original binary
0x138e8  SetLabelText: specified control is not a label
```
Note: these four strings have no leading `!`, unlike the other new exports. 3.2.1 (`ac.cpp:20194`) has the same
four checks, with the typo fixed in `invalid object number` and a length limit derived from the buffer size.

#### 3.4.16 `ShakeScreen` - 0x13e48 (0x13e48..0x13f0b)

Registration idx 87, site 0x197a1. Prototype: `void ShakeScreen(int amount)`.

```
0x00013e48      push  ebp
0x00013e49      mov   ebp, esp
0x00013e4b      sub   esp, 0x0c
0x00013e4e      mov   eax, dword [0xc9b14]       ; old_screen_buffer (global)
0x00013e53      mov   dword [var_8h], eax        ; var_8 = old
0x00013e56      mov   eax, dword [arg_4h]        ; amount
0x00013e59      imul  eax, dword [0xba5c4]        ; amount *= Y screen multiplier (symult)
0x00013e60      mov   dword [arg_4h], eax
0x00013e63      mov   eax, dword [0xdafa4]        ; source/back buffer pointer (global)
0x00013e68      mov   dword [0xc9b14], eax        ; redirect the screen buffer to it (shake)
0x00013e6d      mov   eax, dword [0xcbc6c]        ; screen height
0x00013e72      dec   eax
0x00013e73      push  eax                        ; 4th arg = height-1
0x00013e74      mov   eax, dword [0xcbc68]        ; screen width
0x00013e79      dec   eax
0x00013e7a      push  eax                        ; 3rd arg = width-1
0x00013e7b      push  0x00                       ; 2nd arg = 0
0x00013e7d      push  0x00                       ; 1st arg = 0
0x00013e7f      call  0x17e0                    ; tty = create_bitmap(0, 0, width-1, height-1)
0x00013e84      add   esp, 0x10
0x00013e87      mov   eax, eax
0x00013e89      mov   dword [var_ch], eax        ; var_ch = tty
0x00013e8c      mov   dword [var_10h], 0x00      ; hh = 0
; ================= loop: for (hh = 0; hh <= 0x27; hh++)  (40 iterations) ============
0x00013e93      cmp   dword [var_10h], 0x27      ; hh > 39 ?
0x00013e97      jle   0x13e9c
0x00013e99      jmp   0x13ee4
0x00013e9c      push  0x32                       ; 50
0x00013e9e      call  0xa49d4                    ; delay(50)  (ticks/ms)
0x00013ea3      add   esp, 0x04
0x00013ea6      mov   eax, dword [var_10h]
0x00013ea9      mov   edx, eax
0x00013eab      and   edx, 0x01                  ; hh & 1
0x00013eae      test  edx, edx
0x00013eb0      jnz   0x13ec8
;   even iteration: blit with y offset 0
0x00013eb2      push  0x00                       ; arg4
0x00013eb4      mov   eax, dword [var_ch]
0x00013eb7      push  eax                        ; tty
0x00013eb8      push  0x00                       ; x offset 0
0x00013eba      push  0x00                       ; ...
0x00013ebc      call  0x2384                     ; blit(tty, 0, 0, 0)
0x00013ec1      add   esp, 0x10
0x00013ec4      jmp   0x13edc
;   odd iteration: blit shifted down by amount
0x00013ec8      push  0x00                       ; arg4
0x00013eca      mov   eax, dword [var_ch]
0x00013ecd      push  eax                        ; tty
0x00013ece      mov   eax, dword [arg_4h]        ; amount (already scaled)
0x00013ed1      push  eax                        ; y offset = amount
0x00013ed2      push  0x00                       ; x offset 0
0x00013ed4      call  0x2384                     ; blit(tty, 0, amount, 0)
0x00013ed9      add   esp, 0x10
; ------ loop latch ------
0x00013edc      inc   dword [var_10h]           ; hh++
0x00013edf      jmp   0x13e93
; ================= after loop ============
0x00013ee4      push  0x00
0x00013ee6      mov   eax, dword [var_ch]
0x00013ee9      push  eax
0x00013eea      push  0x00
0x00013eec      push  0x00
0x00013eee      call  0x2384                     ; final blit(tty, 0, 0, 0) -> restore the image
0x00013ef3      add   esp, 0x10
0x00013ef6      mov   eax, dword [var_ch]
0x00013ef9      push  eax
0x00013efa      call  0x3cc5c                    ; free_bitmap(tty)
0x00013eff      add   esp, 0x04
0x00013f02      mov   eax, dword [var_8h]        ; old
0x00013f05      mov   dword [0xc9b14], eax        ; restore the screen buffer global
0x00013f0a      leave
0x00013f0b      ret
```

```c
void ShakeScreen(int amount) {
  void *old = (void *)scr_buf_global_0xc9b14;          /* saved screen buffer pointer */
  amount *= ymul_global_0xba5c4;                       /* multiply_up_coordinate-ish (y) */
  scr_buf_global_0xc9b14 = (void *)0xdafa4_ptr;        /* redirect the screen pointer */
  /* create a full-screen bitmap: args (0, 0, screen_width-1, screen_height-1) */
  void *tty = create_bitmap(0, 0, screen_width_0xcbc68 - 1, screen_height_0xcbc6c - 1);
  for (int hh = 0; hh < 40; hh++) {                    /* cmp hh, 0x27 -> 0..39 */
    delay(50);                                         /* 0xa49d4(50) */
    if (hh & 1)
      blit(tty, 0, amount, 0);                         /* 0x2384(tty, 0, amount, 0) */
    else
      blit(tty, 0, 0, 0);                              /* 0x2384(tty, 0, 0, 0) */
  }
  blit(tty, 0, 0, 0);
  free_bitmap(tty);                                    /* 0x3cc5c */
  scr_buf_global_0xc9b14 = old;
}
```

quit() strings: none.

**Delta vs 3.2.1:** 3.2.1 (`ac.cpp:20963`) is structurally the same 40-iteration loop with `platform->Delay(50)` and
`render_graphics()`, but it always redraws at the *current* offset via `play.shakesc_amount/shakesc_delay/shakesc_length`
and hides the mouse cursor; 2.07 instead swaps the screen-buffer global for the duration of the effect and restores
it at the end. The 2.07 version also only multiplies by the Y multiplier (0xba5c4), not X.
---

## 4. `game` (struct GameStruct): base, layout, and `game.options[]`

### 4.1 Base in 2.07 = `0xbde58`

Proved the same way as 2.06 (2.06 base 0xb67d0, `options[0]` at 0xb67ee = base+0x1e):

* 2.07 game initialisation at `0x1c950` does `movsx edx, byte [0xbde76]` and stores it to `play+0x10` (`debug_mode`)
  - byte-identical logic to 2.06 `0x1b867`, which does `movsx edx, byte [0xb67ee]` into `play+0x10`.
  So `0xbde76` is `game.options[0]` and **game = 0xbde76 - 0x1e = 0xbde58**.
* Cross-check by identical field displacements (2.06 base 0xb67d0 -> 2.07 base 0xbde58):

| field | 2.06 address | 2.06 offset | 2.07 address | 2.07 offset |
|---|---|---|---|---|
| `interface` export | 0xb69d0 | 0x200 | 0xbe058 | 0x200 |
| `numcharacters` | 0xb8e08 | 0x2638 | 0xc0490 | 0x2638 |
| `playercharacter` | 0xbe4cc | 0x7cfc | 0xc5b54 | 0x7cfc |
| inventory items array (`invitems`) | 0xb67d0+0x8558 | 0x8558 | 0xbde58+0x8558 | 0x8558 |

### 4.2 Layout change provable: none

Everything I could test is identical:
* `game.options[0..13]` and `[19]` sit at the same game-relative offsets (byte 0x1e + N) in both versions and are
  read at the same kind of sites.
* All four large game-relative displacements the compiler materialises with `mov edx, <game base>` followed by an
  indexed access are the same set in both builds: **0x853c, 0x8558, 0xa008, 0xa7e2**.
* The `interface` object export is game+0x200 in both; `numcharacters` at game+0x2638 in both; `playercharacter` at
  game+0x7cfc in both; the character array pointer global 0xc0494 (`game.chars`) and the CharacterInfo stride 0x140
  are unchanged (used by ChangeCharacterView, SetCharacterView, LoseInventory, FaceCharacter).

**Caveat:** this is a spot-check, not a full struct proof - the binary never stores `sizeof(GameStruct)`. See
UNRESOLVED 5.6 for what would settle it.

### 4.3 `game.options[N]` indices in use

Scan of every `byte ds:<addr>` access in the options byte array (2.07 base 0xbde76, 2.06 base 0xb67ee):

| index | 2.06 site(s) | 2.07 site(s) | status |
|---|---|---|---|
| 0 | 0x1b854 | 0x1c950 | same (debug_mode -> play+0x10) |
| 1 | 0x1339e 0x133a7 | 0x14042 0x1404b | same |
| 2 | 0x1218c | 0x12730 | same |
| 3 | 0x1559c 0x155a9 | 0x163cc 0x163d5 | same |
| 4 | 0xaa4d | 0xb371 | same |
| 5 | 0xe80c 0xe8b4 | 0xe700 0xe74c | same |
| 6 | 0x15794 | 0x165d4 | same |
| 7 | 0xa119 | 0xaa31 | same |
| 8 | 0xb94f 0xb998 | 0xcf6b | same |
| 9 | 0xf398 | 0xf60c | same |
| 10 | 0xefbf | 0xf227 | same |
| 11 | 0x116e0 | 0x11b7c | same |
| 12 | 0x12014 | 0x125b8 | same |
| 13 | 0x1a87a | 0x1b99a | same |
| **14** | *(never read)* | **0xa84d, 0x18640** | **NEW in 2.07** |
| 19 | 0x941b 0xde4e | 0x9b9b 0xdfce | same (control of `play.no_fade`, GameState+0x104) |

* `options[19]` (the instant-room-change flag) is unchanged in both: 2.06 reads it at 0x941b and 0xde4e, 2.07 at
  0x9b9b and 0xdfce, both writing `play.no_fade` (0xc25ec / 0xcbd80 = play+0x104).
* **New index in use: `game.options[14]` = byte 0xbde84**, read at exactly two sites:
  * `0xa84d: cmp byte [0xbde84], 0 ; jne 0xa90e` in the pre-GUI mouse click handling;
  * `0x18640: cmp byte [0xbde84], 0 ; jne 0x187c6` in the new GUI mouse click handling.
  In both, when the option is **0** the code does `mov eax, [game + 0x8558 + i*0x44]` (the inventory item record),
  then indexes the sprite table at 0xcc4dc with the item sprite number and stores it into the cursor-graphic global
  `0xc03fc`. That is: "selecting an inventory item changes the mouse cursor to the item graphic" - only when
  options[14] == 0. The 2.07 manual (`DOCS/ags.txt`, game options list) has 15 bullets mapping to indices 0..14, and
the 15th (line 804) is exactly **"Don't modify inventory cursor - ... if you want to create a Lucasarts-style game
(where the inventory cursor is always a cross-hair), check this option and it won't be changed."** The 2.07 SR-1
changelog lists "Added option to not change inventory cursor to the item's graphic". Three independent sources agree,
so I am confident `options[14]` == that flag.
* No other new index: the SR-1 entry "Added option to dialogs for the character to not say the option clicked" is
  not in `game.options[]` (indices 15..18 are still never read); it must live in the dialog data, which is not part
  of this delta.

---

## 5. UNRESOLVED

**5.1 `play+0x36c` and `play+0x3d0` - exact names and element type.**
Measured: 100 bytes each = 50 two-byte entries, indexed by character number, holding
sprite_dimension * scale_percent / 100, zeroed when the scale is 100; read by the hit-test code and by the
speech-position code. Names proposed: `char_scaled_width[50]`, `char_scaled_height[50]`. These names are NOT in any
source available here (3.2.1 has no such field anywhere - grep finds no `scaled_width`/`scaled_height`), so they are
a guess by role. What would settle it: the 3.x source that still keeps them in GameState, or the 2.07 roomedit
binary (not in this workspace). Element type `short` is measured (2-byte store, index*2), not guessed.

**5.2 `play+0x2a0` = `music_repeat`: read polarity not checked.**
The three read sites (0x131e7, 0x1329d, 0x1337d) are in the music playback code, but I did not verify whether the
value is tested as "loop" or "do not loop". The 2.07 changelog and 3.2.1 declare `music_repeat` next to
`cur_music_number`, which is why the name is assigned. Settle: read the three sites in context.

**5.3 `play+0x29c` compared against 0x7d0 (2000).**
In `PlayMusic` the field is compared with / assigned 2000 at 0x17748, 0x17751, 0x1775c. That matches the 3.2.1 trick
of parking a sentinel in `cur_music_number`, but I did not read the surrounding code to state the exact condition.
Settle: disassemble 0x17700..0x17790.

**5.4 `SetSoundVolume` calls only ONE function (0x4a4ac) with (newvol, -1).**
0x4a4ac was not identified from source; the `-1` second argument and the `(vol, chan)` shape suggest a legacy
sound-volume setter, but whether it covers music/ambient as 3.2.1 does (3 separate calls) is unknown. Settle:
disassemble 0x4a4ac and check what volume globals it writes.

**5.5 Helper identities (0xd670 quit, 0x1cd70 is_valid_character, 0x7f8c redo_walkable_areas, 0xbac0
update_invorder, 0x12e48 update_music_volume, 0x12478 walk_character, 0xa32c8 fputc, 0xa34e0 fgetc, 0xa326c strlen,
0xa363c strcpy, 0xa3568 write_int3, 0xa3738 read_int3, 0xa49d4 delay, 0x17e0 create_bitmap, 0x2384 blit, 0x3cc5c
free_bitmap) are inferred from call shape and surrounding constants, not from symbols.**
The 2.07 symbol list cannot be used (it is stale). Some are cross-confirmed because they are also script exports in
2.07 (0xa326c = StrLen, 0xa363c = StrCopy, 0xa2de0 = FileWrite-length helper, 0xa32c8/0xa34e0 are C RTL thunks).
The rest are named by analogy with 2.06/2.05 code. Settle: body-diff each helper against its 2.06 counterpart (the
2.06 addresses for several are already known from the export table, e.g. 2.06 `StrLen` etc.), or map the 2.06
symbol list (2.06 symbol list is usable) onto 2.07 by matching code bytes.

**5.6 GameStruct: only a spot-check.**
Proved unchanged: options bytes 0x1e..0x2c and 0x31, `interface` +0x200, `numcharacters` +0x2638,
`playercharacter` +0x7cfc, the large displacements {0x853c, 0x8558, 0xa008, 0xa7e2}. A full layout proof needs the
struct size, which the binary never materialises (no `malloc(sizeof(GameStruct))` was located). Settle: find the
game-struct load/copy routine (the code that reads the game file header) and its fixed-size memcpy.

**5.7 `options[14]` semantic: strong inference, three agreeing sources, but no disassembly of the editor.**
Manual bullet 15 (index 14) + SR-1 changelog + the two read sites making the cursor-graphic assignment conditional
all point at "don't modify inventory cursor". What would settle it beyond doubt: the 2.07 roomedit binary (which
serialises this options array in order) or a save-game/room-file with the option toggled.

**5.8 File format: 3-byte int helper (0xa3568/0xa3738) vs 2.05 `putw`.**
2.07 `FileWrite`/`FileRead`/`FileWriteInt`/`FileReadInt` all use the 3-byte helper, and `FileRead` range-checks the
length (`>0xc7 or <=0`, quit string at 0x134ff). I did NOT check whether 2.06 already had this helper (2.06
`FileWrite` export = 0x12c14 decimal 76820). Settle: disassemble 2.06 0x12c14 and compare.

**5.9 `play+0x438` index 0.**
The range check is 1..15, so array index 0 is unreachable from the new exports and is always 1 after init; 3.2.1
declares `char walkable_areas_on[MAX_WALK_AREAS+1]` with MAX_WALK_AREAS = 15. That the constant is 15 in 2.07 is
proved by the quit strings ("1-15") and by the 16-byte memset at 0x1c9db. No open question here beyond the naming of
the array (which matches 3.2.1 exactly).

---

## 6. Related observations and file inventory

### 6.1 Related observations (outside the strict delta but found while measuring)
* The 2.07 `.text` tail (0x79960..0x79b97) registers ~50 internal `string.*` / `vector.*` symbols and there is an
  `sc*` symbol block around 0x709xx/0x787xx. These are C++-runtime / internal names, registered outside
  `setup_script_exports`; they are not part of the 2.07 script API diff and their registration order does not
  interleave with the 100 entries above.
* The exports `character` and `player` are registered in a different place in both versions and were not part of the
  100/84 comparison. (If the matching-decomp project needs their 2.07 addresses, they must be located separately.)
* 2.07 `FileWrite` (0x134b8) = `write_int3(strlen(text)+1, h)` then the bytes via 0xa2de0; `FileRead` (0x1352c) =
  `read_int3(h)` then a range check. This is a behaviour change from 2.05 (which used `putw`/`getw`) regardless of
  whether 2.06 already had it.
* The `SetMusicMasterVolume` quit string says `!SetSoundVolume` (real bug in the 2.07 binary, 0x12f79);
  `SetLabelText` has the typo `SetLabelTexT: invalid object number` at 0x138c4. Both are reproduced verbatim above
  because the decompilation should keep them.
* `ShakeScreen` in 2.07 guards nothing about pause/fast-forward (3.2.1 checks `play.fast_forward`); it swaps the
  screen-buffer global 0xc9b14 for the duration and restores it, and multiplies the amount only by the Y
  screen-scale global 0xba5c4.

### 6.2 Artefacts under `/workspace/work/ags207/`

| file | contents |
|---|---|
| `DELTA.md` | this report |
| `play207_state.txt` | `play_offsets.py` output, 2.07, span 0x448 |
| `play206_state.txt` | `play_offsets.py` output, 2.06, span 0x364 |
| `play207.txt`, `play206_wide.txt` | wide-span (0x900) offset scans |
| `robust.py`, `robust_out.txt` | secondary offset scan that recovered play+0x36c |
| `regs.json`, `regs_out.txt`, `regs2.py` | the registration-pattern scan; 2.06 (84) and 2.07 (100) tables in order |
| `export_table_md.txt` | the 2.07 100-entry table rendered as markdown |
| `exports207.txt`, `exports_parse.py` | first-pass export parse (see the caveat in section 0) |
| `rz_*.txt` | rizin `af; pdf` listing of each of the 16 new export functions |
| `fn_*.txt`, `fns_all.txt` | objdump listings of the same 16 functions |
| `d205.txt`, `d206.txt`, `d207.txt` | full disassembly dumps of the three images |
| `qstr.py` | helper that reads a NUL-terminated string at a VMA (used for the quit strings) |
| `_p1.md` .. `_p5.md` | the parts this report was assembled from |

Nothing outside `/workspace/work/ags207/` was modified; `/workspace/ags2_decomp` was read only.
