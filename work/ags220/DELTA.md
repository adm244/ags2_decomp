# AGS 2.20 DOS engine — delta from 2.07 (for the matching-decompilation project)

Target image: `/workspace/unpacked/ags-22/acdos.coff` (COFF, .text VMA 0x10f8 / file offset 248,
.data VMA 0xa6000, .bss VMA 0x10d600). Version string in the binary: **"2.20.154"** (0x1c44a,
written into every save by SaveGameSlot at 0x1c4c7). VA→file offset: `248 + (vma - 0x10f8)`.

All measurements below were made on that image with objdump (Intel syntax) and the project tools.
Nothing in `/workspace/ags2_decomp` was modified; raw dumps live in `/workspace/work/ags220/`.
Working files:

| file | content |
|---|---|
| `exports_220.txt` | 159 script exports in registration order (idx, name, impl ptr, registration site) |
| `play220_800.txt` / `play220_8000.txt` | every `play`-relative offset touched, span 0x800 / 0x8000 |
| `play_sites.txt` | instruction context for every one of those sites |
| `new_disasm.txt` | annotated disassembly of the 77 new exports (strings, quit(), export names) |
| `new_meta.txt` | name / address / instruction count for the same 77 |
| `game_sites.txt` | every absolute reference into the GameStruct window 0xb2b00..0xb2e40 and 0xb6600..0xb9000 |
| `full_disasm.txt` | complete objdump of .text (210 636 lines), used for the scans above |
| `scan_game.py`, `names.py`, `site_summary.py`, `dump_new.py` | the scripts that produced the above |

Reproduce:

```
python3 /workspace/tools/play_offsets.py /workspace/unpacked/ags-22/acdos.coff c52ac 8000 > play220_8000.txt
objdump -d --no-show-raw-insn --disassembler-options=intel /workspace/unpacked/ags-22/acdos.coff > full_disasm.txt
python3 scan_game.py ; python3 site_summary.py ; python3 dump_new.py
```

---

## 1. The `play` (GameState) base in 2.20: **0xc52ac**

Two independent proofs, both from the export table (the routine that calls
`scAdd_External_Symbol` = 0x2d9e0, args pushed right-to-left: name string, then pointer):

```
01fe1b: push   0xc52ac          ; <- the pointer registered as "game"
01fe20: push   0x1f31f          ; "game"
01fe25: call   0x2d9e0
01fe2a: add    esp,0x8
01fe2d: push   0xc52c0          ; <- the pointer registered as "gs_globals"
01fe32: push   0x1f324          ; "gs_globals"
01fe37: call   0x2d9e0
```

Strings read out of the image:

```
0x1f315 'interface'   0x1f31f 'game'   0x1f324 'gs_globals'   0x1f32f 'mouse'
0x0fe4c 'character'   0x0fe56 'player'
```

* In the AGS script object model `game` **is** the GameState (the script-visible
  `game.score`, `game.text_speed`, ...), so the export named `game` points at
  `play` itself. Registering `gs_globals` at `play + 0x14` is the known
  `globalvars[50]` trick from the 2.06 solve.
* `0xc52c0 - 0xc52ac = 0x14` = `offsetof(GameState, globalvars)`.
* Two more fixed points that only close if the base is right:
  * `palette` is exported at **0xc5714** = 0xc52ac + **0x468**, and the save code writes
    exactly **0x468** bytes starting at 0xc52ac (SaveGameSlot, 0x1c716/0x1c71b:
    `push 0x468; push 0xc52ac; call 0x94754` = `fwrite(&play, 0x468, 1, f)`). So GameState
    ends where `palette` begins — the size 0x468 is measured twice, from two directions.
  * `character` is exported at the *current value* of `game.chars` (0x104d2:
    `mov eax,ds:0xb5264; push eax; push 0xfe4c("character"); call 0x2d9e0`),
    `player` at 0xcf770 which 0x104e5..0x104ff computes as `&game.chars[game.playercharacter]`
    (`game.playercharacter` = `*(int*)0xba924`, stride 0x140).
* Instruction-level uses of the base: 0x23ad4 `mov DWORD PTR ds:0xc52ac,0x0` (reset of
  `play.score`), 0x19392 `add DWORD PTR ds:0xc52ac,eax` (GiveScore), 0x12b5e/0x12afe
  `mov edx,0xc52ac` in `get_graph_variable`/`set_graph_variable` (index 0..0x63 at
  `[eax+edx+0x114]`).

For comparison, 2.06: `play` = 0xc24e8, saved size 0x364. 2.20: `play` = 0xc52ac,
saved size 0x468 (**+0x104 bytes of GameState**).

---

## 2. 2.20 GameState — full offset map

Size of the saved struct: **0x468**. Offsets beyond 0x464 are *not* GameState
(`play_offsets.py` reports 0x868..0x880, 0x2868, 0x56a0 because it does not know the struct
size — see §2.4).

### 2.1 The map

| off | size | 2.20 field (proposed name) | 2.06 off / name | 3.2.1 equivalent | status |
|---|---|---|---|---|---|
| 0x000 | 4 | `score` | 0x000 `score` | `play.score` | proved |
| 0x004 | 4 | `usedmode` | 0x004 `usedmode` | `play.usedmode` | unchanged (position); 1 site 0x16dd7 |
| 0x008 | 4 | `disabled_user_interface` | 0x008 same | same | proved (reset 0x23afc, 4 sites) |
| 0x00C | 4 | `gscript_timer` | 0x00C same | same | proved (reset 0x23b06 = -1) |
| 0x010 | 4 | `debug_mode` | 0x010 same | same | proved (reset 0x23b23 from `game.options[0]`) |
| 0x014 | 200 | `globalvars[50]` | 0x014 same | same | proved (export `gs_globals` = 0xc52c0) |
| 0x0DC | 4 | `messagetime` | 0x0DC same | same | proved (reset 0x23af2 = -1) |
| 0x0E0 | 4 | `usedinv` | 0x0E0 same | same | proved (2.06 position, 4 sites) |
| 0x0E4 | 4 | `inv_top` | 0x0E4 same | same | proved (reset 0x23b29 = 0) |
| 0x0E8 | 4 | `inv_numdisp` | 0x0E8 same | same | proved (reset 0x23b33 = 0) |
| 0x0EC | 4 | `inv_numorder` | 0x0EC same | `obsolete_inv_numorder` | proved (reset 0x23b3d = -1) |
| 0x0F0 | 4 | `inv_numinline` | 0x0F0 same | `inv_numinline` | unchanged (4 sites) |
| 0x0F4 | 4 | `text_speed` | 0x0F4 same | `play.text_speed` | proved: reset 0x23b47 = **15** (3.2.1: `play.text_speed=15`); read at 0x11a3f / 0x11ea3 as the divisor in the background-speech timeout `(strlen/play.text_speed + 1) * frames_per_second` |
| 0x0F8 | 4 | **`sierra_inv_color`** (NEW) | — | `play.sierra_inv_color` | **inference from 3.2.1 init order** (see §2.2.A) |
| 0x0FC | 4 | **`talkanim_speed`** (NEW) | — | `play.talkanim_speed` | proved (see §2.2.B) |
| 0x100 | 4 | **`bg_frame`** (moved from 0x0F8) | 0x0F8 `bg_frame` | `play.bg_frame` | proved (GetBackgroundFrame 0x1a73f, SetBackgroundFrame 0x1a735, reset 0x23b51 = 0) |
| 0x104 | 4 | **`bg_anim_delay`** (moved from 0x0FC) | 0x0FC `bg_anim_delay` | `play.bg_anim_delay` | proved (main loop 0x20115/0x2011e/0x20139, reload from 0xb2c0c) |
| 0x108 | 4 | **`wait_counter`** (moved from 0x100) | 0x100 `wait_counter` | `play.wait_counter` | proved (Wait 0x14cde/0x14ce3, main loop 0x20161/0x2016a) |
| 0x10C | 4 | **`next_screen_transition`** (NEW; replaces 2.06 `no_fade`) | (2.06 `no_fade` was at 0x104) | `play.next_screen_transition` | proved writer+readers; **the default differs from 3.2.1** (§2.2.D) |
| 0x110 | 4 | **`bg_frame_locked`** (moved from 0x108) | 0x108 `bg_frame_locked` | `play.bg_frame_locked` | proved (SetBackgroundFrame 0x1a719/0x1a728, main loop 0x20128, reset 0x23b5b = 0, 0x803e) |
| 0x114 | 400 | `globalscriptvars[100]` | 0x10C same | same | proved (0x12b63 guard 0x63, `[eax+edx+0x114]`; 0x12b06 write) |
| 0x2A4 | 4 | **`cur_music_number`** (NEW) | — | `play.cur_music_number` | proved (GetCurrentMusic 0x179ab, reset 0x23b79 = -1, stopmusic 0x17633 = -1, newmusic 0x17a67) |
| 0x2A8 | 4 | **`music_repeat`** (NEW) | — | `play.music_repeat` | proved (SetMusicRepeat 0x179c2, 4 reads in PlayMusic, reset 0x23b83 = 1) |
| 0x2AC | 200 | `inv_order[100]` (shorts, moved from 0x29C) | 0x29C same | `short inv_order[]` | proved (0xd4bf write, 0xd5bf read, index from update_invorder 0xd468) |
| 0x374 | 200 | **`char_sprwidth[100]`** (NEW, shorts) | — | (no 3.2.1 counterpart: 3.2.1 uses `chi->blocking_width`) | proved writer/readers, **name is a proposal** (§2.2.E) |
| 0x3D8 | 200 | **`char_sprheight[100]`** (NEW, shorts) | — | (ditto `blocking_height`) | proved writer/readers (§2.2.E) |
| 0x43C | 4 | **`music_master_volume`** (NEW) | — | `play.music_master_volume` | proved (SetMusicMasterVolume 0x17925 = vol+0x3C, update_music_volume 0x177ae, reset 0x23b8d = **0xA0 = 160** = 3.2.1's literal `play.music_master_volume=160`) |
| 0x440 | 16 | **`walkable_areas_on[16]`** (NEW, bytes) | — | `char walkable_areas_on[MAX_WALK_AREAS+1]` | proved (reset memset 0x23bcb `memset(0xc56ec,1,0x10)`; Remove/RestoreWalkableArea 0x173fa/0x1747a; 0x80e4) |
| 0x450 | 2 | **`screen_flipped`** (NEW, short) | — | `short screen_flipped` | proved (FlipScreen 0x17625, update_screen 0xf722..0xf78c, reset 0x23b97) |
| 0x452 | 2 | **`offsets_locked`** (NEW, short) | — | `short offsets_locked` | proved (SetViewport 0x1a64d = 1, ReleaseViewport 0x1a65b = 0, 0xdea9, reset 0x23ba0 / 0x8048) |
| 0x454 | 4 | **`entered_at_x`** (NEW) | — | `play.entered_at_x` | proved semantics (§2.2.F) |
| 0x458 | 4 | **`entered_at_y`** (NEW) | — | `play.entered_at_y` | proved semantics (§2.2.F) |
| 0x45C | 4 | **`want_speech`** (NEW) | — | `play.want_speech` | proved via SetVoiceMode (§2.2.G) |
| 0x460 | 4 | **`skip_display`** (NEW) | — | `play.skip_display` | proved (SetSkipSpeech 0x12c24, reset 0x23bbc from `game.options[7]` = OPT_NOSKIPTEXT, readers 0xb669/0xb6f5) |
| 0x464 | 1 | **`stop_dialog_at_end`** (NEW, char) | — | `play.stop_dialog_at_end` | strong inference (§2.2.H) |
| 0x465..0x467 | 3 | padding | | | |

Removed relative to 2.06: **`no_fade` (2.06 @0x104)** — replaced by `next_screen_transition`
(0x10C), and every other 2.06 field survives, some at new addresses.

### 2.2 Evidence for the new / moved fields

#### A. +0x0F8 — proposed `sierra_inv_color` (default 7)

Only two sites: reset 0x23ade `mov DWORD PTR ds:0xc53a4,0x7`, and 0x1dcad inside the inventory
screen painter, which feeds it to a tiny colour setter:

```
01dcad: mov    eax,ds:0xc53a4
01dcb2: mov    DWORD PTR [ebp-0x368],eax
01dcb8: push   DWORD PTR [ebp-0x368]
01dcbe: call   0x24cc                 ; sets the colour global 0xc03e4 (via 0x2420)
```
`0x24cc` is `*(color*)0xc03e4 = (colordepth==8 ? arg : (arg>31 ? arg : ...))` — i.e. it assigns a
`color` value. **This is an inference**: the name comes from the 3.2.1 init block, where the
two consecutive statements are
`play.sierra_inv_color=7; play.talkanim_speed = 5;` and 2.20's reset sets **+0x0F8 = 7** then
**+0x0FC = 5** at consecutive addresses, while +0x0FC is independently proved to be
`talkanim_speed` (below). What would settle it: a 2.20-era source or a second use of the field
as a background colour of the Sierra-style inventory window.

#### B. +0x0FC — `talkanim_speed` (default 5)

Read in the speech code at 0x1274d and packed into the character's `animating` word:

```
01274d: mov    cx,WORD PTR ds:0xc53a8     ; play.talkanim_speed
012754: shl    cx,0x8
012758: mov    edi,ecx
01275a: or     edi,0x3
01275d: ...  character = &game.chars[c]
012763: mov    WORD PTR [edx+eax*1+0x3e],di   ; chi->animating = (speed<<8)|3
```
(CharacterInfo `animating` is the short at +0x3E — confirmed by the 2.06 layout, §3.1.)
Default 5 = 3.2.1's `play.talkanim_speed = 5`. Proved.

#### C. +0x100 / +0x104 / +0x108 / +0x110 — the background-animation block moved by +8

```
SetBackgroundFrame (0x1a6e4):
01a6e7: cmp  DWORD PTR [ebp+0x8],0xffffffff
01a6f1: mov  edx,[ebp+0x8]
01a6f4: cmp  DWORD PTR ds:0xb2c08,edx        ; >= num_bscenes  -> quit
01a706: push 0x1a6ae   ; "!SetBackgrondFrame: invalid frame number specified"   (typo verbatim)
01a713: cmp  DWORD PTR [ebp+0x8],0x0
01a719: mov  DWORD PTR ds:0xc53bc,0x0        ; play+0x110 = 0   (frame < 0 -> unlock)
01a728: mov  DWORD PTR ds:0xc53bc,0x1        ; play+0x110 = 1   (lock)
01a732: mov  eax,[ebp+0x8]
01a735: mov  ds:0xc53ac,eax                  ; play+0x100 = bg_frame

main loop (0x20115..0x2016a):
020115: cmp  DWORD PTR ds:0xc53b0,0x0        ; play+0x104 bg_anim_delay
02011e: dec  DWORD PTR ds:0xc53b0
020128: cmp  DWORD PTR ds:0xc53bc,0x0        ; play+0x110 bg_frame_locked -> skip anim
020134: mov  eax,ds:0xb2c0c                  ; game-side anim speed
020139: mov  ds:0xc53b0,eax                  ; reload bg_anim_delay
020161: cmp  DWORD PTR ds:0xc53b4,0x0        ; play+0x108 wait_counter
02016a: dec  DWORD PTR ds:0xc53b4
```
`Wait` (0x14cd8) writes `play+0x108` and passes its address to the main cycle:
```
014cde: mov    ds:0xc53b4,eax
014ce3: push   0xc53b4
014ce7: push   0x2
014ce9: call   0x20480            ; do_main_cycle(2, &play.wait_counter)
```
`GetBackgroundFrame` (new export, 0x1a73c) is literally `return play + 0x100;`:
```
01a73f: mov    edx,DWORD PTR ds:0xc53ac
01a745: mov    eax,edx
```
So: 0x100 = `bg_frame`, 0x104 = `bg_anim_delay`, 0x108 = `wait_counter`,
0x110 = `bg_frame_locked`. All four are the 2.06 fields at 0x0F8/0x0FC/0x100/0x108,
displaced by the two ints inserted in front of them (+0x0F8, +0x0FC).
Reset values: 0x23b51 (bg_frame=0), 0x23b65 (bg_anim_delay=0), 0x23b6f (wait_counter=0),
0x23b5b (bg_frame_locked=0), plus 0x8034/0x803e on room entry.

#### D. +0x10C — `next_screen_transition` (0 = fade, 1 = instant, 2 = third variant)

Written only by the new export `SetScreenTransition` (0x12bc4) after validating 0..2, and by
the room-change code (`play.next_screen_transition = game.options[19]`, 0xa390 and 0x10601).
Read in the two transition helpers:
```
007e6a: cmp DWORD PTR ds:0xc53b8,0x0   ; 0 -> call 0x7b20(5)              (fade)
007e84: cmp DWORD PTR ds:0xc53b8,0x1   ; 1 -> 0x4e980(pal,0,0xff,0)      (palette set, no fade)
007ea8:                                ; >=2 -> build a temp bitmap (0x47a28/0x4a420) and blit
00a058: cmp DWORD PTR ds:0xc53b8,0x0   ; 0 -> 0x7d44(palette,5)          (fade in)
00a078: cmp DWORD PTR ds:0xc53b8,0x1   ; 1 -> 0x4e980(palette,0,0xff,0)
```
3.2.1 has the same field and the same 3-branch shape, but 3.2.1's reset sets it to **-1**
("use the room's own transition"), and 2.20's reset (0x23ad4..0x23c00) does **not** write
0xc53b8 at all — the field starts as 0 (BSS) and can only ever be 0, 1 or 2. The name
`next_screen_transition` is taken from 3.2.1; 2.20's behaviour (never -1) is a measured
difference and is flagged in §5.

#### E. +0x374 and +0x3D8 — per-character scaled sprite size caches (100 shorts each)

Two arrays of 100 shorts, indexed by character number, filled together in the character
animation/update code (0xe775 / 0xe79b) from the sprite tables and the zoom factor:

```
00e6e0: mov    edx,0xc5b2c        ; spritewidth[]
00e6e8: mov    edi,[eax+edx*1]    ;   width  of the current frame's pic
00e6eb: imul   edi,[ebp-0x8]      ;   * zoom
00e6f2: mov    ecx,0x51eb851f     ;   /100 (magic)
00e70f: mov    [ebp-0xc],eax      ;   -> scaled width
00e725: mov    edx,0xca94c        ; spriteheight[]
00e72d: mov    eax,[edi+edx*1]    ;   height of the current frame's pic
00e730: imul   eax,[ebp-0x8]      ;   * zoom  /100
00e754: mov    [ebp-0x10],eax     ;   -> scaled height
00e76a: mov    edx,0xc52ac        ; play
00e775: mov    WORD PTR [edi+edx*1+0x374],cx    ; play.charsprW[char]  = scaled width
00e790: mov    edx,0xc52ac
00e79b: mov    WORD PTR [eax+edx*1+0x3d8],cx    ; play.charsprH[char]  = scaled height
```
Readers:
* `AreCharactersColliding` (new export, 0x149f0): `if (play+0x374[c] == 0) w =
  spritewidth[views[view].loops[loop].frames[frame].pic]; else w = play+0x374[c];`
  (0x14abd, 0x14b69, 0x14b85, 0x14c31), then `w /= scalex (0xaf204)`.
* 0xf0f6 / 0xf12d (screen drawing / sprite sorting): `if (play+0x3d8[c] > 0) y -=
  play+0x3d8[c]; else y -= spriteheight[pic];`

So both arrays are **cached on-screen size of the character's current sprite, already scaled**
(they are 0 until the character has been drawn/animated once, which is why both readers fall
back to the raw sprite table). The names `char_sprwidth` / `char_sprheight` are proposals —
see UNRESOLVED (they are the 2.20 ancestors of 3.2.1's `chi->blocking_width`/`blocking_height`,
which 3.2.1 moved into CharacterInfo).

#### F. +0x454 / +0x458 — `entered_at_x`, `entered_at_y`

Set together in the room-entry routine (0x95c2 / 0x95d9) from the entering follower's
coordinates:
```
0095b0: mov    edx,[ebp+0xc]        ; forchar (a CharacterInfo*)
0095b9: mov    ecx,DWORD PTR [ecx+0x14]   ; forchar->x   (CharacterInfo +0x14 = x)
0095c2: mov    ds:0xc5700,eax            ; play+0x454 = entered_at_x
0095cd: mov    ecx,DWORD PTR [ecx+0x18]   ; forchar->y   (+0x18 = y)
0095d9: mov    ds:0xc5704,eax            ; play+0x458 = entered_at_y
```
Consumed in the follower-placement code (0xcb04, 0xcb28, 0xcb3c, 0xcb5b, 0xcb7c, 0xcba0, 0xcbc0,
0xcbe4, 0xcbf4, 0xcbff): `chi->x = play+0x454; chi->y = play+0x458;` with the same
"clamp to 7 / room bounds, then walk_character(..., entered_at_x, entered_at_y)" logic that
3.2.1 has at ac.cpp:7086-7125 for `play.entered_at_x/entered_at_y`.

No sign of `entered_edge` in 2.20: the party is not placed on an edge and no fourth field
sits between these two and `want_speech`. 3.2.1's `entered_edge` is therefore absent
(see §5).

#### G. +0x45C — `want_speech`

```
SetVoiceMode (new export, 0x11cf8):
011d1e: cmp    DWORD PTR ds:0xc5708,0x0
011d25: jge    0x11d2c                 ; if (play.want_speech >= 0)   <- speech available
011d27: jmp    0x11d34                 ;   otherwise ignore the call (stay negative)
011d2c: mov    eax,[ebp+0x8]
011d2f: mov    ds:0xc5708,eax          ; play.want_speech = newmod
readers: 0x11b8c (cmp ds:0xc5708,0)  and 0x12036 (cmp ds:0xc5708,2)
reset:   0x21c48 writes -1 (no speech available), 0x21cf8 writes 1
```
This is exactly 3.2.1's
`if (play.want_speech >= 0) play.want_speech = newmod;` (ac.cpp:14173-14180; the engine stores
`(-newmod)-1` while speech is unavailable). Proved.

#### H. +0x464 — `stop_dialog_at_end` (char; values 0 = none, 1 = running, 2 = stop)

```
StopDialog (new export, 0x18f20):
018f23: cmp    BYTE PTR ds:0xc5710,0x0
018f2a: jne    0x18f39
018f2c: push 0x18efa  ; "!StopDialog: not in a dialog script"
018f31: call 0xfb30   ; quit
018f39: mov    BYTE PTR ds:0xc5710,0x2        ; -> DIALOG_STOP

dialog execution (0x1bbc0):
01bbc0: cmp    BYTE PTR [ebp-0x5],0x7         ; DCMD_RUNTEXTSCRIPT
01bbc6: mov    BYTE PTR ds:0xc5710,0x1        ; DIALOG_RUNNING while the script runs
01bbdf: call   0x7604 (run_text_script_2iparam)
01bbe7: cmp    BYTE PTR ds:0xc5710,0x2        ; was StopDialog called?
01bbee: jne    0x1bc04
01bbf0: mov    BYTE PTR ds:0xc5710,0x0
01bbf7: mov    eax,0xfffffffe                ; return -2
```
`0x2` = "stop" and `0x1` = "running" are 3.2.1's `DIALOG_STOP`/`DIALOG_RUNNING`; 3.2.1's
RunDialog sets `play.stop_dialog_at_end = DIALOG_RUNNING` right before running the script and
`StopDialog()` sets `DIALOG_STOP` — the wording of the quit message ("not in a **dialog
script**") is 3.2.1's verbatim. The type differs (3.2.1 `int`, 2.20 `char`) and 2.20 has no
`in_conversation` field anywhere in the saved struct (see §5). The one site I could not
verify is 0x18bd8 (`cmp eax,0xc5710`), which lies inside a blob of inline string data and is
mis-disassembled — flagged.

### 2.3 Diff summary vs 2.06

* Score / usedmode / disabled_user_interface / gscript_timer / debug_mode / globalvars[50] /
  messagetime / usedinv / inv_top / inv_numdisp / inv_numorder / inv_numinline / text_speed:
  **same offsets (0x000..0x0F4)**, same sizes.
* Inserted after `text_speed`: **`sierra_inv_color` (0x0F8)**, **`talkanim_speed` (0x0FC)**.
* Background-animation block moved by **+8**: bg_frame 0x0F8→**0x100**, bg_anim_delay
  0x0FC→**0x104**, wait_counter 0x100→**0x108**, and `bg_frame_locked` 0x108→**0x110** with a
  new int at 0x10C in front of it (`next_screen_transition`).
* `no_fade` (2.06 0x104) is **gone**; its role is `next_screen_transition`.
* `globalscriptvars` moved 0x10C→**0x114** (still 400 bytes, +`0x8`).
* New music block inserted after it: `cur_music_number` (0x2A4), `music_repeat` (0x2A8).
* `inv_order[100]` moved 0x29C→**0x2AC** (+0x10).
* New after `inv_order`: `char_sprwidth[100]` (0x374), `char_sprheight[100]` (0x3D8),
  `music_master_volume` (0x43C), `walkable_areas_on[16]` (0x440), `screen_flipped` (0x450),
  `offsets_locked` (0x452), `entered_at_x` (0x454), `entered_at_y` (0x458),
  `want_speech` (0x45C), `skip_display` (0x460), `stop_dialog_at_end` (0x464).
* Total 0x364 → **0x468**.

### 2.4 Addresses that `play_offsets.py` reports as "play+0x868 … play+0x56A0" are NOT GameState

`play` ends at 0xc52ac+0x468 = **0xc5714**. Everything the tool lists beyond 0x464 is a
neighbouring global in the same .bss run:

| tool "offset" | address | real object | evidence |
|---|---|---|---|
| +0x468 | 0xc5714 | `int palette[256]` — the script export `palette` | registered at 0x1fe5b; `fwrite(&palette,4,256,f)` at 0x1c792; UpdatePalette = `setpal` |
| +0x868 | 0xc5b14 | global int, main-loop state | 0x2018d, 0x201a2, 0x23d4f |
| +0x86C | 0xc5b18 | global int | 0x2017a, 0x20187 |
| +0x870 | 0xc5b1c | cursor-state int #1, written in the save header | 0xa5cf, 0xa6dc, 0xaa40, 0xb4a0, 0x1c4fc |
| +0x874 | 0xc5b20 | **`cur_mode`** (current cursor mode) | compared with 4 at 0xa763, passed to `set_mouse_cursor` (0xa534) at 0xa785, written in the save header 0x1c50e |
| +0x880 | 0xc5b2c | `int spritewidth[]` | leaf width table of AreCharactersColliding / CreateGraphicOverlay |
| — | 0xca94c | `int spriteheight[]` | CreateGraphicOverlay, GetObjectAt, 0xf10d |
| +0x2868 | 0xc7b14 | unrelated global | 0x1e101, 0x1e162, 0x1e651 |
| +0x56A0 | 0xca94c | = `spriteheight[]` (the tool aliased it) | 0x88ba, 0xa512, 0xdcb5, 0xe13f |

(The 2.06 header wrote `cur_mode` then `cur_cursor`; 2.20 writes 0xc5b1c then 0xc5b20, so
0xc5b1c is one of `cur_cursor`/`mouse_on_iface` — see §5.)
## 3. Script export table, 2.20, in registration order, diffed against 2.06 / 2.07

2.06 and 2.07 export lists are **identical** (86 names, `diff` clean). 2.20 registers **161**
names: the 159-entry table below, plus `character` and `player` which are registered
earlier in the same init routine from computed pointers (0x104dd / 0x10510, see §1).
Counting: 86 - 2 removed + 77 added = 161.

Name strings came from the pointer pushed right before each `call 0x2d9e0`
(`scAdd_External_Symbol`); the registration *order* is the ascending site address.

### 3.1 Full table (registration order)

| idx | name | impl | registration site | vs 2.06/2.07 |
|---|---|---|---|---|
| — | `character` | value of `game.chars` (0xb5264) | 0x104dd | in 2.06 |
| — | `player` | 0xcf770 = `&game.chars[game.playercharacter]` | 0x10510 | in 2.06 |
| 1 | `AddInventory` | 0x15388 | 0x1f351 | same |
| 2 | `AnimateObject` | 0x13dd8 | 0x1f363 | same |
| 3 | `AreCharactersColliding` | 0x149f0 | 0x1f375 | **NEW** |
| 4 | `AreCharObjColliding` | 0x145e4 | 0x1f387 | same |
| 5 | `AreObjectsColliding` | 0x14290 | 0x1f399 | same |
| 6 | `CallGlobalScript` | 0x18e6c | 0x1f3ab | **NEW** |
| 7 | `CapturedPrint` | 0x13360 | 0x1f3bd | same |
| 8 | `CaptureScreen` | 0x13274 | 0x1f3cf | same |
| 9 | `CDAudio` | 0x1aa34 | 0x1f3e1 | same |
| 10 | `ChangeCharacterView` | 0x1a014 | 0x1f3f3 | **NEW** |
| 11 | `CreateGraphicOverlay` | 0x11660 | 0x1f405 | **NEW** |
| 12 | `CreateTextOverlay` | 0x11734 | 0x1f417 | **NEW** |
| 13 | `CyclePalette` | 0x19294 | 0x1f429 | same |
| 14 | `Debug` | 0x1a7e8 | 0x1f43b | same |
| 15 | `DisableCursorMode` | 0xa8f0 | 0x1f44d | same |
| 16 | `DisableHotspot` | 0x174b4 | 0x1f45f | **NEW** |
| 17 | `DisableInterface` | 0x18b1c | 0x1f471 | same |
| 18 | `Display` | 0x12c2c | 0x1f483 | same |
| 19 | `DisplayAt` | 0x11a60 | 0x1f495 | same |
| 20 | `DisplayMessage` | 0x13084 | 0x1f4a7 | same |
| 21 | `DisplaySpeech` | 0x12cf0 | 0x1f4b9 | same |
| 22 | `DisplaySpeechBackground` | 0x119a0 | 0x1f4cb | **NEW** |
| 23 | `EnableCursorMode` | 0xa798 | 0x1f4dd | same |
| 24 | `EnableHotspot` | 0x1751c | 0x1f4ef | **NEW** |
| 25 | `EnableInterface` | 0x18b34 | 0x1f501 | same |
| 26 | `EndCapture` | 0x13304 | 0x1f513 | same |
| 27 | `FaceCharacter` | 0x1a334 | 0x1f525 | same |
| 28 | `FaceLocation` | 0x1a1cc | 0x1f537 | same |
| 29 | `FadeIn` | 0x19308 | 0x1f549 | same |
| 30 | `FadeOut` | 0x7b20 | 0x1f55b | same |
| 31 | `FileClose` | 0x17fa0 | 0x1f56d | same |
| 32 | `FileOpen` | 0x17f80 | 0x1f57f | same |
| 33 | `FileRead` | 0x18028 | 0x1f591 | same |
| 34 | `FileReadInt` | 0x180d4 | 0x1f5a3 | **NEW** |
| 35 | `FileReadRawChar` | 0x18110 | 0x1f5b5 | **NEW** |
| 36 | `FileReadRawInt` | 0x1812c | 0x1f5c7 | **NEW** |
| 37 | `FileWrite` | 0x17fb4 | 0x1f5d9 | same |
| 38 | `FileWriteInt` | 0x18084 | 0x1f5eb | **NEW** |
| 39 | `FlipScreen` | 0x175fc | 0x1f5fd | **NEW** |
| 40 | `FollowCharacter` | 0x17e50 | 0x1f60f | **NEW** |
| 41 | `FollowCharacterEx` | 0x17dbc | 0x1f621 | **NEW** |
| 42 | `GetBackgroundFrame` | 0x1a73c | 0x1f633 | **NEW** |
| 43 | `GetCurrentMusic` | 0x179a8 | 0x1f645 | **NEW** |
| 44 | `GetCursorMode` | 0x19378 | 0x1f657 | same |
| 45 | `GetGameSpeed` | 0x18ee8 | 0x1f669 | **NEW** |
| 46 | `GetGlobalInt` | 0x12b2c | 0x1f67b | same |
| 47 | `GetHotspotAt` | 0x193bc | 0x1f68d | **NEW** |
| 48 | `GetInvName` | 0x19918 | 0x1f69f | same |
| 49 | `GetLanguageString` | 0x1a5d8 | 0x1f6b1 | same |
| 50 | `GetLocationName` | 0x1953c | 0x1f6c3 | same |
| 51 | `GetLocationType` | 0x1943c | 0x1f6d5 | **NEW** |
| 52 | `GetObjectAt` | 0x16108 | 0x1f6e7 | **NEW** |
| 53 | `GetObjectX` | 0x168e8 | 0x1f6f9 | **NEW** |
| 54 | `GetObjectY` | 0x1694c | 0x1f70b | **NEW** |
| 55 | `GetPlayerCharacter` | 0x19b40 | 0x1f71d | same |
| 56 | `GetSaveSlotDescription` | 0x6eb8 | 0x1f72f | **NEW** |
| 57 | `GetSliderValue` | 0x18844 | 0x1f741 | **NEW** |
| 58 | `GetTime` | 0x14d34 | 0x1f753 | **NEW** |
| 59 | `GetViewportX` | 0x1a668 | 0x1f765 | **NEW** |
| 60 | `GetViewportY` | 0x1a68c | 0x1f777 | **NEW** |
| 61 | `GiveScore` | 0x1938c | 0x1f789 | same |
| 62 | `InputBox` | 0x17f60 | 0x1f79b | **NEW** |
| 63 | `InterfaceOff` | 0x1828c | 0x1f7ad | same |
| 64 | `InterfaceOn` | 0x1816c | 0x1f7bf | same |
| 65 | `InventoryScreen` | 0x1ea80 | 0x1f7d1 | same |
| 66 | `IsGamePaused` | 0x184d0 | 0x1f7e3 | same |
| 67 | `IsMusicPlaying` | 0x176e4 | 0x1f7f5 | **NEW** |
| 68 | `IsObjectAnimating` | 0x169b4 | 0x1f807 | **NEW** |
| 69 | `IsSoundPlaying` | 0x15230 | 0x1f819 | **NEW** |
| 70 | `LoseInventory` | 0x153f4 | 0x1f82b | **NEW** |
| 71 | `MergeObject` | 0x13fc0 | 0x1f83d | **NEW** |
| 72 | `MoveCharacter` | 0x19970 | 0x1f84f | same |
| 73 | `MoveCharacterBlocking` | 0x1a528 | 0x1f861 | **NEW** |
| 74 | `MoveCharacterDirect` | 0x19990 | 0x1f873 | **NEW** |
| 75 | `MoveCharacterStraight` | 0x19a24 | 0x1f885 | **NEW** |
| 76 | `MoveCharacterToHotspot` | 0x1a47c | 0x1f897 | same |
| 77 | `MoveCharacterToObject` | 0x1a3e8 | 0x1f8a9 | same |
| 78 | `MoveObject` | 0x19b00 | 0x1f8bb | same |
| 79 | `MoveObjectDirect` | 0x19b20 | 0x1f8cd | **NEW** |
| 80 | `MoveOverlay` | 0x11920 | 0x1f8df | **NEW** |
| 81 | `NewRoom` | 0x18bd4 | 0x1f8f1 | same |
| 82 | `NewRoomEx` | 0x18c88 | 0x1f903 | same |
| 83 | `ObjectOff` | 0x14120 | 0x1f915 | same |
| 84 | `ObjectOn` | 0x14194 | 0x1f927 | same |
| 85 | `PauseGame` | 0x184ec | 0x1f939 | **NEW** |
| 86 | `PlayFlic` | 0x14f6c | 0x1f94b | same |
| 87 | `PlayMusic` | 0x17a2c | 0x1f95d | same |
| 88 | `PlaySound` | 0x1527c | 0x1f96f | same |
| 89 | `ProcessClick` | 0x16cfc | 0x1f981 | same |
| 90 | `QuitGame` | 0x17f28 | 0x1f993 | same |
| 91 | `Random` | 0x19320 | 0x1f9a5 | same |
| 92 | `RefreshMouse` | 0x19344 | 0x1f9b7 | same |
| 93 | `ReleaseCharacterView` | 0x19eb8 | 0x1f9c9 | same |
| 94 | `ReleaseViewport` | 0x1a658 | 0x1f9db | **NEW** |
| 95 | `RemoveOverlay` | 0x11630 | 0x1f9ed | **NEW** |
| 96 | `RemoveWalkableArea` | 0x173c8 | 0x1f9ff | **NEW** |
| 97 | `ResetRoom` | 0x18d00 | 0x1fa11 | **NEW** |
| 98 | `RestartGame` | 0x6b60 | 0x1fa23 | same |
| 99 | `RestoreGameDialog` | 0x6f14 | 0x1fa35 | same |
| 100 | `RestoreGameSlot` | 0x6e7c | 0x1fa47 | **NEW** |
| 101 | `RestoreWalkableArea` | 0x17448 | 0x1fa59 | **NEW** |
| 102 | `RunDialog` | 0x154d8 | 0x1fa6b | same |
| 103 | `SaveGameDialog` | 0x6f8c | 0x1fa7d | same |
| 104 | `SaveGameSlot` | 0x1c454 | 0x1fa8f | **NEW** |
| 105 | `SaveScreenShot` | 0x1346c | 0x1faa1 | same |
| 106 | `SeekMODPattern` | 0x17768 | 0x1fab3 | **NEW** |
| 107 | `SetActiveInventory` | 0xae30 | 0x1fac5 | **NEW** |
| 108 | `SetBackgroundFrame` | 0x1a6e4 | 0x1fad7 | same |
| 109 | `SetButtonPic` | 0x18994 | 0x1fae9 | **NEW** |
| 110 | `SetCharacterClickable` | 0x1a104 | 0x1fafb | **NEW** |
| 111 | `SetCharacterIdle` | 0x17e98 | 0x1fb0d | **NEW** |
| 112 | `SetCharacterSpeed` | 0x19bd8 | 0x1fb1f | **NEW** |
| 113 | `SetCharacterTransparency` | 0x13a10 | 0x1fb31 | **NEW** |
| 114 | `SetCharacterView` | 0x19dbc | 0x1fb43 | same |
| 115 | `SetCursorMode` | 0xa674 | 0x1fb55 | same |
| 116 | `SetDefaultCursor` | 0xa5cc | 0x1fb67 | same |
| 117 | `SetDialogOption` | 0x18fa8 | 0x1fb79 | same |
| 118 | `SetGameSpeed` | 0x18ebc | 0x1fb8b | same |
| 119 | `SetGlobalInt` | 0x12acc | 0x1fb9d | same |
| 120 | `SetGUIPosition` | 0x18410 | 0x1fbaf | **NEW** |
| 121 | `SetInvItemPic` | 0xa71c | 0x1fbc1 | **NEW** |
| 122 | `SetLabelText` | 0x18598 | 0x1fbd3 | **NEW** |
| 123 | `SetMouseCursor` | 0xa534 | 0x1fbe5 | same |
| 124 | `SetMusicMasterVolume` | 0x178f8 | 0x1fbf7 | **NEW** |
| 125 | `SetMusicRepeat` | 0x179bc | 0x1fc09 | **NEW** |
| 126 | `SetMusicVolume` | 0x17890 | 0x1fc1b | **NEW** |
| 127 | `SetObjectFrame` | 0x136a8 | 0x1fc2d | same |
| 128 | `SetObjectGraphic` | 0x14210 | 0x1fc3f | same |
| 129 | `SetObjectTransparency` | 0x138a0 | 0x1fc51 | **NEW** |
| 130 | `SetObjectView` | 0x134f4 | 0x1fc63 | same |
| 131 | `SetPalRGB` | 0x192cc | 0x1fc75 | same |
| 132 | `SetPlayerCharacter` | 0x17d2c | 0x1fc87 | same |
| 133 | `SetScreenTransition` | 0x12ba0 | 0x1fc99 | **NEW** |
| 134 | `SetSkipSpeech` | 0x12c00 | 0x1fcab | **NEW** |
| 135 | `SetSliderValue` | 0x18710 | 0x1fcbd | **NEW** |
| 136 | `SetSoundVolume` | 0x1796c | 0x1fccf | **NEW** |
| 137 | `SetTalkingColor` | 0x19cb8 | 0x1fce1 | **NEW** |
| 138 | `SetTextOverlay` | 0x1187c | 0x1fcf3 | **NEW** |
| 139 | `SetViewport` | 0x1a62c | 0x1fd05 | **NEW** |
| 140 | `SetVoiceMode` | 0x11cf8 | 0x1fd17 | **NEW** |
| 141 | `SetWalkBehindBase` | 0x17590 | 0x1fd29 | **NEW** |
| 142 | `ShakeScreen` | 0x191d0 | 0x1fd3b | **NEW** |
| 143 | `StopDialog` | 0x18f20 | 0x1fd4d | **NEW** |
| 144 | `StopMoving` | 0x1a584 | 0x1fd5f | same |
| 145 | `StrCat` | 0x1abdc | 0x1fd71 | same |
| 146 | `StrComp` | 0x94968 | 0x1fd83 | same |
| 147 | `StrCopy` | 0x1ac30 | 0x1fd95 | same |
| 148 | `StrFormat` | 0x1ac58 | 0x1fda7 | **NEW** |
| 149 | `StringToInt` | 0x14cf4 | 0x1fdb9 | **NEW** |
| 150 | `StrLen` | 0x94be0 | 0x1fdcb | same |
| 151 | `UnPauseGame` | 0x184f8 | 0x1fddd | **NEW** |
| 152 | `UpdatePalette` | 0x6bcc | 0x1fdef | **NEW** |
| 153 | `Wait` | 0x14cd8 | 0x1fe01 | same |
| 154 | `interface` | 0xb2e28 | 0x1fe13 | same |
| 155 | `game` | 0xc52ac | 0x1fe25 | same |
| 156 | `gs_globals` | 0xc52c0 | 0x1fe37 | same |
| 157 | `mouse` | 0xcf774 | 0x1fe49 | same |
| 158 | `palette` | 0xc5714 | 0x1fe5b | **NEW** |
| 159 | `system` | 0xdf77c | 0x1fe6d | same |

### 3.2 Removed since 2.07

`character`, `player`, `GetPalette`, `SetPalette`

### 3.3 Added since 2.07 (77 names, alphabetical in the binary)

- `AreCharactersColliding`, `CallGlobalScript`, `ChangeCharacterView`, `CreateGraphicOverlay`, `CreateTextOverlay`, `DisableHotspot`
- `DisplaySpeechBackground`, `EnableHotspot`, `FileReadInt`, `FileReadRawChar`, `FileReadRawInt`, `FileWriteInt`
- `FlipScreen`, `FollowCharacter`, `FollowCharacterEx`, `GetBackgroundFrame`, `GetCurrentMusic`, `GetGameSpeed`
- `GetHotspotAt`, `GetLocationType`, `GetObjectAt`, `GetObjectX`, `GetObjectY`, `GetSaveSlotDescription`
- `GetSliderValue`, `GetTime`, `GetViewportX`, `GetViewportY`, `InputBox`, `IsMusicPlaying`
- `IsObjectAnimating`, `IsSoundPlaying`, `LoseInventory`, `MergeObject`, `MoveCharacterBlocking`, `MoveCharacterDirect`
- `MoveCharacterStraight`, `MoveObjectDirect`, `MoveOverlay`, `PauseGame`, `ReleaseViewport`, `RemoveOverlay`
- `RemoveWalkableArea`, `ResetRoom`, `RestoreGameSlot`, `RestoreWalkableArea`, `SaveGameSlot`, `SeekMODPattern`
- `SetActiveInventory`, `SetButtonPic`, `SetCharacterClickable`, `SetCharacterIdle`, `SetCharacterSpeed`, `SetCharacterTransparency`
- `SetGUIPosition`, `SetInvItemPic`, `SetLabelText`, `SetMusicMasterVolume`, `SetMusicRepeat`, `SetMusicVolume`
- `SetObjectTransparency`, `SetScreenTransition`, `SetSkipSpeech`, `SetSliderValue`, `SetSoundVolume`, `SetTalkingColor`
- `SetTextOverlay`, `SetViewport`, `SetVoiceMode`, `SetWalkBehindBase`, `ShakeScreen`, `StopDialog`
- `StrFormat`, `StringToInt`, `UnPauseGame`, `UpdatePalette`, `palette`

Registration-order index and address of the new ones:

| idx | name | impl |
|---|---|---|
| 3 | `AreCharactersColliding` | 0x149f0 |
| 6 | `CallGlobalScript` | 0x18e6c |
| 10 | `ChangeCharacterView` | 0x1a014 |
| 11 | `CreateGraphicOverlay` | 0x11660 |
| 12 | `CreateTextOverlay` | 0x11734 |
| 16 | `DisableHotspot` | 0x174b4 |
| 22 | `DisplaySpeechBackground` | 0x119a0 |
| 24 | `EnableHotspot` | 0x1751c |
| 34 | `FileReadInt` | 0x180d4 |
| 35 | `FileReadRawChar` | 0x18110 |
| 36 | `FileReadRawInt` | 0x1812c |
| 38 | `FileWriteInt` | 0x18084 |
| 39 | `FlipScreen` | 0x175fc |
| 40 | `FollowCharacter` | 0x17e50 |
| 41 | `FollowCharacterEx` | 0x17dbc |
| 42 | `GetBackgroundFrame` | 0x1a73c |
| 43 | `GetCurrentMusic` | 0x179a8 |
| 45 | `GetGameSpeed` | 0x18ee8 |
| 47 | `GetHotspotAt` | 0x193bc |
| 51 | `GetLocationType` | 0x1943c |
| 52 | `GetObjectAt` | 0x16108 |
| 53 | `GetObjectX` | 0x168e8 |
| 54 | `GetObjectY` | 0x1694c |
| 56 | `GetSaveSlotDescription` | 0x6eb8 |
| 57 | `GetSliderValue` | 0x18844 |
| 58 | `GetTime` | 0x14d34 |
| 59 | `GetViewportX` | 0x1a668 |
| 60 | `GetViewportY` | 0x1a68c |
| 62 | `InputBox` | 0x17f60 |
| 67 | `IsMusicPlaying` | 0x176e4 |
| 68 | `IsObjectAnimating` | 0x169b4 |
| 69 | `IsSoundPlaying` | 0x15230 |
| 70 | `LoseInventory` | 0x153f4 |
| 71 | `MergeObject` | 0x13fc0 |
| 73 | `MoveCharacterBlocking` | 0x1a528 |
| 74 | `MoveCharacterDirect` | 0x19990 |
| 75 | `MoveCharacterStraight` | 0x19a24 |
| 79 | `MoveObjectDirect` | 0x19b20 |
| 80 | `MoveOverlay` | 0x11920 |
| 85 | `PauseGame` | 0x184ec |
| 94 | `ReleaseViewport` | 0x1a658 |
| 95 | `RemoveOverlay` | 0x11630 |
| 96 | `RemoveWalkableArea` | 0x173c8 |
| 97 | `ResetRoom` | 0x18d00 |
| 100 | `RestoreGameSlot` | 0x6e7c |
| 101 | `RestoreWalkableArea` | 0x17448 |
| 104 | `SaveGameSlot` | 0x1c454 |
| 106 | `SeekMODPattern` | 0x17768 |
| 107 | `SetActiveInventory` | 0xae30 |
| 109 | `SetButtonPic` | 0x18994 |
| 110 | `SetCharacterClickable` | 0x1a104 |
| 111 | `SetCharacterIdle` | 0x17e98 |
| 112 | `SetCharacterSpeed` | 0x19bd8 |
| 113 | `SetCharacterTransparency` | 0x13a10 |
| 120 | `SetGUIPosition` | 0x18410 |
| 121 | `SetInvItemPic` | 0xa71c |
| 122 | `SetLabelText` | 0x18598 |
| 124 | `SetMusicMasterVolume` | 0x178f8 |
| 125 | `SetMusicRepeat` | 0x179bc |
| 126 | `SetMusicVolume` | 0x17890 |
| 129 | `SetObjectTransparency` | 0x138a0 |
| 133 | `SetScreenTransition` | 0x12ba0 |
| 134 | `SetSkipSpeech` | 0x12c00 |
| 135 | `SetSliderValue` | 0x18710 |
| 136 | `SetSoundVolume` | 0x1796c |
| 137 | `SetTalkingColor` | 0x19cb8 |
| 138 | `SetTextOverlay` | 0x1187c |
| 139 | `SetViewport` | 0x1a62c |
| 140 | `SetVoiceMode` | 0x11cf8 |
| 141 | `SetWalkBehindBase` | 0x17590 |
| 142 | `ShakeScreen` | 0x191d0 |
| 143 | `StopDialog` | 0x18f20 |
| 148 | `StrFormat` | 0x1ac58 |
| 149 | `StringToInt` | 0x14cf4 |
| 151 | `UnPauseGame` | 0x184f8 |
| 152 | `UpdatePalette` | 0x6bcc |
| 158 | `palette` | 0xc5714 |

Note on the order: 2.20 registers the script-visible functions alphabetically
(uppercase ASCII, so `AreCharactersColliding` < `CallGlobalScript` < `ChangeCharacterView`),
and then the six script data objects at the end (`interface`, `game`, `gs_globals`,
`mouse`, `palette`, `system`) at 0x1fe09..0x1fe6d. 2.06 used the same style;
the ordering itself therefore carries no additional information beyond the names.

### 3.4 Bodies of the 77 new exports

For every name new since 2.07: implementation address, the full annotated disassembly
(strings, `quit()` targets and known callees annotated), and a C transcription.
Conventions used in the transcriptions:
* `[ebp+0x8]` is the first argument (plain cdecl, return value in eax).
* `play` = 0xc52ac, `game` = 0xb2c28, `game.chars` = `*(CharacterInfo**)0xb5264`,
  `game.numcharacters` = `*(int*)0xb5260`, CharacterInfo stride **0x140** (identical to
  2.06 — see below).
* `scalex` = 0xaf204, `scaley` = 0xaf208 (the two coordinate multipliers that
  `multiply_up_coordinates` uses in 3.2.1).
* Tables: `views` 0xbff88, `spritewidth[]` 0xc5b2c, `spriteheight[]` 0xca94c,
  `palette[]` 0xc5714, `guis` 0xbff78 / `numguis` 0xbd414, `guibuts`? per-GUI control
  array at `guis[g].controls` ([guis+g*0x1c1? see notes], control ptr table at +0x94),
  objects 0xcf76c (stride 0x20), `playerchar` 0xcf770, screen overlays 0xe5690
  (stride 0x14), `roominst` 0xbff80, `inside_script` 0xc0328, `curscript` 0xc0240,
  `displayed_room` 0xc0290, `abuf` 0xc03f4, `virtual_screen` 0xc5294, `scrnwid` 0xc5298,
  `scrnheight` 0xc529c, `frames_per_second` 0xc031c, `crover_id` 0xc0390,
  `pause` 0xbff58, `viewport x/y` 0xbff60/0xbff64, `interrupted_script` 0xc0324.
* Callees identified from the transferred 2.20 symbol list where it is reliable:
  `scAdd_External_Symbol` 0x2d9e0, `quit` 0xfb30, `is_valid_character` 0x2403c,
  `is_valid_object` 0x24004, `walk_character` 0x16b98, `can_see_from` 0x3f854,
  `do_main_cycle` 0x20480, `update_music_volume` 0x17790, `stopmusic` 0x17630,
  `update_invorder` 0xd468, `update_screen` 0xf3c0, `setpal` 0x6bcc,
  `remove_screen_overlay` 0x76b8, `run_text_script_2iparam` 0x7604,
  `setup_for_dialog` 0x6e30, `restore_after_dialog` 0x6e58,
  `set_cursor_mode` 0xa674, `set_mouse_cursor` 0xa534, `_display_at` 0x11070,
  `wputblock` 0x23c8, `wsetscreen` 0x1668, `wnewblock` 0x17d0,
  `process_event` 0x9ec4, `processallevents` 0xa3d8, `run_event_block` 0x15650,
  `MoveCharacter` 0x19970, `poll_mp3` 0x10614.

**CharacterInfo is byte-for-byte the 2.06 layout** (size 0x140): the offsets used by the
new exports are `+0x00 defview`, `+0x08 view`, `+0x0C room`, `+0x14 x`, `+0x18 y`,
`+0x1C wait`, `+0x20 flags`, `+0x28 idleview`, `+0x2C idletime`, `+0x2E idleleft`,
`+0x30 transparency`, `+0x34 activeinv`, `+0x38 loop`, `+0x3A frame`, `+0x3C walking`,
`+0x3E animating`, `+0x40 walkspeed`, `+0x44 inv[100]`. Offsets 0x28..0x30 are
`reserved[]` in 2.06 (3.2.1 calls them idleview/idletime/idleleft/transparency), and
0x20 `flags` packs the talk colour into the top byte (see SetTalkingColor).
### 3.4.1 `AreCharactersColliding` @0x149f0

- export index: **3**
- implementation address: **0x149f0**
- disassembly: 227 instructions (annotated)

```asm
0149f0: push   ebp
0149f1: mov    ebp,esp
0149f3: sub    esp,0x1c
0149f6: push   edi
0149f7: push   esi
0149f8: push   ebx
0149f9: mov    eax,DWORD PTR [ebp+0x8]
0149fc: push   eax
0149fd: call   0x2403c   ; is_valid_character
014a02: add    esp,0x4
014a05: mov    eax,eax
014a07: test   eax,eax
014a09: jne    0x14a18
014a0b: push   0x149a0   ; "!AreCharactersColliding: invalid char1"
014a10: call   0xfb30   ; quit
014a15: add    esp,0x4
014a18: mov    eax,DWORD PTR [ebp+0xc]
014a1b: push   eax
014a1c: call   0x2403c   ; is_valid_character
014a21: add    esp,0x4
014a24: mov    eax,eax
014a26: test   eax,eax
014a28: jne    0x14a37
014a2a: push   0x149c7   ; "!AreCharactersColliding: invalid char2"
014a2f: call   0xfb30   ; quit
014a34: add    esp,0x4
014a37: mov    edx,DWORD PTR [ebp+0x8]
014a3a: mov    eax,edx
014a3c: shl    eax,0x2
014a3f: add    eax,edx
014a41: mov    edx,eax
014a43: shl    edx,0x6
014a46: mov    edi,DWORD PTR ds:0xb5264
014a4c: add    edi,edx
014a4e: mov    DWORD PTR [ebp-0xc],edi
014a51: mov    edx,DWORD PTR [ebp+0xc]
014a54: mov    eax,edx
014a56: shl    eax,0x2
014a59: add    eax,edx
014a5b: mov    edx,eax
014a5d: shl    edx,0x6
014a60: mov    edi,DWORD PTR ds:0xb5264
014a66: add    edi,edx
014a68: mov    DWORD PTR [ebp-0x10],edi
014a6b: mov    eax,DWORD PTR [ebp-0xc]
014a6e: mov    edx,DWORD PTR [ebp-0x10]
014a71: mov    eax,DWORD PTR [eax+0xc]
014a74: cmp    DWORD PTR [edx+0xc],eax
014a77: je     0x14a80
014a79: xor    eax,eax
014a7b: jmp    0x14cd0
014a80: mov    eax,DWORD PTR [ebp-0xc]
014a83: mov    edx,DWORD PTR [ebp-0x10]
014a86: mov    ecx,DWORD PTR [edx+0x18]
014a89: add    ecx,0xfffffffb
014a8c: cmp    DWORD PTR [eax+0x18],ecx
014a8f: jle    0x14aa4
014a91: mov    eax,DWORD PTR [ebp-0xc]
014a94: mov    edx,DWORD PTR [ebp-0x10]
014a97: mov    ecx,DWORD PTR [edx+0x18]
014a9a: add    ecx,0x5
014a9d: cmp    DWORD PTR [eax+0x18],ecx
014aa0: jge    0x14aa4
014aa2: jmp    0x14aac
014aa4: xor    eax,eax
014aa6: jmp    0x14cd0
014aab: nop
014aac: mov    eax,DWORD PTR [ebp+0x8]
014aaf: mov    edx,eax
014ab1: lea    eax,[edx*2+0x0]
014ab8: mov    edx,0xc52ac
014abd: cmp    WORD PTR [eax+edx*1+0x374],0x0
014ac6: jne    0x14b58
014acc: mov    edx,DWORD PTR [ebp-0xc]
014acf: mov    eax,DWORD PTR [edx+0x8]
014ad2: mov    edx,eax
014ad4: lea    ecx,[edx*8+0x0]
014adb: sub    ecx,eax
014add: mov    edx,ecx
014adf: shl    edx,0x4
014ae2: add    edx,eax
014ae4: lea    eax,[edx*4+0x0]
014aeb: add    edx,eax
014aed: lea    eax,[edx*4+0x0]
014af4: mov    edx,DWORD PTR ds:0xbff88
014afa: mov    ebx,DWORD PTR [ebp-0xc]
014afd: movsx  ecx,WORD PTR [ebx+0x3a]
014b01: mov    esi,ecx
014b03: lea    ebx,[esi*8+0x0]
014b0a: sub    ebx,ecx
014b0c: lea    ecx,[ebx*4+0x0]
014b13: mov    esi,DWORD PTR [ebp-0xc]
014b16: movsx  ebx,WORD PTR [esi+0x38]
014b1a: mov    esi,ebx
014b1c: shl    esi,0x3
014b1f: add    esi,ebx
014b21: lea    edi,[esi*4+0x0]
014b28: mov    DWORD PTR [ebp-0x1c],edi
014b2b: sub    DWORD PTR [ebp-0x1c],ebx
014b2e: mov    edi,DWORD PTR [ebp-0x1c]
014b31: lea    ebx,[edi*8+0x0]
014b38: add    ecx,ebx
014b3a: add    eax,edx
014b3c: mov    edx,DWORD PTR [ecx+eax*1+0x14]
014b40: mov    eax,edx
014b42: lea    edx,[eax*4+0x0]
014b49: mov    eax,0xc5b2c
014b4e: mov    edx,DWORD PTR [edx+eax*1]
014b51: mov    DWORD PTR [ebp-0x4],edx
014b54: jmp    0x14b74
014b56: mov    esi,esi
014b58: mov    eax,DWORD PTR [ebp+0x8]
014b5b: mov    edx,eax
014b5d: lea    eax,[edx*2+0x0]
014b64: mov    edx,0xc52ac
014b69: movsx  eax,WORD PTR [eax+edx*1+0x374]
014b71: mov    DWORD PTR [ebp-0x4],eax
014b74: mov    eax,DWORD PTR [ebp+0xc]
014b77: mov    edx,eax
014b79: lea    eax,[edx*2+0x0]
014b80: mov    edx,0xc52ac
014b85: cmp    WORD PTR [eax+edx*1+0x374],0x0
014b8e: jne    0x14c20
014b94: mov    edx,DWORD PTR [ebp-0x10]
014b97: mov    eax,DWORD PTR [edx+0x8]
014b9a: mov    edx,eax
014b9c: lea    ecx,[edx*8+0x0]
014ba3: sub    ecx,eax
014ba5: mov    edx,ecx
014ba7: shl    edx,0x4
014baa: add    edx,eax
014bac: lea    eax,[edx*4+0x0]
014bb3: add    edx,eax
014bb5: lea    eax,[edx*4+0x0]
014bbc: mov    edx,DWORD PTR ds:0xbff88
014bc2: mov    ebx,DWORD PTR [ebp-0x10]
014bc5: movsx  ecx,WORD PTR [ebx+0x3a]
014bc9: mov    esi,ecx
014bcb: lea    ebx,[esi*8+0x0]
014bd2: sub    ebx,ecx
014bd4: lea    ecx,[ebx*4+0x0]
014bdb: mov    esi,DWORD PTR [ebp-0x10]
014bde: movsx  ebx,WORD PTR [esi+0x38]
014be2: mov    esi,ebx
014be4: shl    esi,0x3
014be7: add    esi,ebx
014be9: lea    edi,[esi*4+0x0]
014bf0: mov    DWORD PTR [ebp-0x1c],edi
014bf3: sub    DWORD PTR [ebp-0x1c],ebx
014bf6: mov    edi,DWORD PTR [ebp-0x1c]
014bf9: lea    ebx,[edi*8+0x0]
014c00: add    ecx,ebx
014c02: add    eax,edx
014c04: mov    edx,DWORD PTR [ecx+eax*1+0x14]
014c08: mov    eax,edx
014c0a: lea    edx,[eax*4+0x0]
014c11: mov    eax,0xc5b2c
014c16: mov    edx,DWORD PTR [edx+eax*1]
014c19: mov    DWORD PTR [ebp-0x8],edx
014c1c: jmp    0x14c3c
014c1e: mov    esi,esi
014c20: mov    eax,DWORD PTR [ebp+0xc]
014c23: mov    edx,eax
014c25: lea    eax,[edx*2+0x0]
014c2c: mov    edx,0xc52ac
014c31: movsx  eax,WORD PTR [eax+edx*1+0x374]
014c39: mov    DWORD PTR [ebp-0x8],eax
014c3c: mov    ecx,DWORD PTR [ebp-0x4]
014c3f: mov    eax,ecx
014c41: cdq
014c42: idiv   DWORD PTR ds:0xaf204
014c48: mov    DWORD PTR [ebp-0x4],eax
014c4b: mov    ecx,DWORD PTR [ebp-0x8]
014c4e: mov    eax,ecx
014c50: cdq
014c51: idiv   DWORD PTR ds:0xaf204
014c57: mov    DWORD PTR [ebp-0x8],eax
014c5a: mov    eax,DWORD PTR [ebp-0xc]
014c5d: mov    edx,DWORD PTR [ebp-0x4]
014c60: mov    ecx,edx
014c62: sar    ecx,0x1f
014c65: mov    ebx,ecx
014c67: shr    ebx,0x1f
014c6a: lea    ecx,[ebx+edx*1]
014c6d: mov    edx,ecx
014c6f: sar    edx,0x1
014c72: mov    edi,DWORD PTR [eax+0x14]
014c75: sub    edi,edx
014c77: mov    DWORD PTR [ebp-0x14],edi
014c7a: mov    eax,DWORD PTR [ebp-0x10]
014c7d: mov    edx,DWORD PTR [ebp-0x8]
014c80: mov    ecx,edx
014c82: sar    ecx,0x1f
014c85: mov    ebx,ecx
014c87: shr    ebx,0x1f
014c8a: lea    ecx,[ebx+edx*1]
014c8d: mov    edx,ecx
014c8f: sar    edx,0x1
014c92: mov    edi,DWORD PTR [eax+0x14]
014c95: sub    edi,edx
014c97: mov    DWORD PTR [ebp-0x18],edi
014c9a: mov    eax,DWORD PTR [ebp-0x18]
014c9d: mov    edx,DWORD PTR [ebp-0x4]
014ca0: sub    eax,edx
014ca2: cmp    DWORD PTR [ebp-0x14],eax
014ca5: setge  dl
014ca8: movzx  eax,dl
014cab: mov    edx,DWORD PTR [ebp-0x18]
014cae: mov    ecx,DWORD PTR [ebp-0x8]
014cb1: add    edx,ecx
014cb3: cmp    DWORD PTR [ebp-0x14],edx
014cb6: setle  cl
014cb9: movzx  edx,cl
014cbc: and    al,dl
014cbe: test   al,al
014cc0: je     0x14ccc
014cc2: mov    eax,0x1
014cc7: jmp    0x14cd0
014cc9: lea    esi,[esi+0x0]
014ccc: xor    eax,eax
014cce: jmp    0x14cd0
014cd0: lea    esp,[ebp-0x28]
014cd3: pop    ebx
014cd4: pop    esi
014cd5: pop    edi
014cd6: leave
014cd7: ret
```

```c
/* 0x149f0 */
int AreCharactersColliding(int cchar1, int cchar2) {
  if (!is_valid_character(cchar1)) quit("!AreCharactersColliding: invalid char1");
  if (!is_valid_character(cchar2)) quit("!AreCharactersColliding: invalid char2");

  CharacterInfo *chi1 = &game.chars[cchar1];      /* 0xb5264, stride 0x140 */
  CharacterInfo *chi2 = &game.chars[cchar2];

  if (chi1->room != chi2->room) return 0;                 /* +0x0c */
  if (chi1->y <= chi2->y - 5) return 0;                   /* +0x18 */
  if (chi1->y >= chi2->y + 5) return 0;

  int w1;
  if (play.char_sprwidth[cchar1] == 0) {                  /* play+0x374 (short) */
    int pic = views[chi1->view].loops[chi1->loop].frames[chi1->frame].pic;
    /* views base 0xbff88; strides: view 2260, loop 280, frame 28; pic at +0x14 */
    w1 = spritewidth[pic];                                /* 0xc5b2c */
  } else
    w1 = play.char_sprwidth[cchar1];

  int w2;
  if (play.char_sprwidth[cchar2] == 0) {
    int pic = views[chi2->view].loops[chi2->loop].frames[chi2->frame].pic;
    w2 = spritewidth[pic];
  } else
    w2 = play.char_sprwidth[cchar2];

  w1 /= scalex;                                           /* 0xaf204 */
  w2 /= scalex;

  int cx1 = chi1->x - w1 / 2;                             /* +0x14 */
  int cx2 = chi2->x - w2 / 2;
  return (cx1 >= cx2 - w1) && (cx1 <= cx2 + w2);
}
```

### 3.4.2 `CallGlobalScript` @0x18e6c

- export index: **6**
- implementation address: **0x18e6c**
- disassembly: 24 instructions (annotated)

```asm
018e6c: push   ebp
018e6d: mov    ebp,esp
018e6f: cmp    DWORD PTR ds:0xc0328,0x0
018e76: je     0x18ea0
018e78: push   0x18e56   ; "gscript_request"
018e7d: push   0x18e66   ; "!%s"
018e82: mov    eax,ds:0xc0240
018e87: add    eax,0x14
018e8a: push   eax
018e8b: call   0x94fb8
018e90: add    esp,0xc
018e93: mov    eax,ds:0xc0240
018e98: mov    edx,DWORD PTR [ebp+0x8]
018e9b: mov    DWORD PTR [eax+0x34],edx
018e9e: jmp    0x18eb7
018ea0: mov    eax,DWORD PTR [ebp+0x8]
018ea3: push   eax
018ea4: push   0x18e56   ; "gscript_request"
018ea9: mov    eax,ds:0xbff80
018eae: push   eax
018eaf: call   0x7604
018eb4: add    esp,0xc
018eb7: leave
018eb8: ret
```

```c
/* 0x18e6c */
void CallGlobalScript(char *scriptname) {
  if (inside_script) {                       /* *(int*)0xc0328 */
    /* inside a script: queue the request, to be executed after the current
       script finishes */
    sprintf(curscript->scriptname, "!%s", "gscript_request");   /* curscript 0xc0240, name at +0x14 */
    *(char **)(curscript + 0x34) = scriptname;                  /* deferred argument */
  } else
    run_text_script_2iparam(gameinst /*0xbff80*/, "gscript_request", scriptname);
}
```

### 3.4.3 `ChangeCharacterView` @0x1a014

- export index: **10**
- implementation address: **0x1a014**
- disassembly: 59 instructions (annotated)

```asm
01a014: push   ebp
01a015: mov    ebp,esp
01a017: sub    esp,0x4
01a01a: push   esi
01a01b: push   ebx
01a01c: mov    eax,DWORD PTR [ebp+0x8]
01a01f: push   eax
01a020: call   0x2403c   ; is_valid_character
01a025: add    esp,0x4
01a028: mov    eax,eax
01a02a: test   eax,eax
01a02c: jne    0x1a03b
01a02e: push   0x19fe2   ; "!ChangeCharacterView: invalid character specified"
01a033: call   0xfb30   ; quit
01a038: add    esp,0x4
01a03b: dec    DWORD PTR [ebp+0xc]
01a03e: mov    edx,DWORD PTR [ebp+0x8]
01a041: mov    eax,edx
01a043: shl    eax,0x2
01a046: add    eax,edx
01a048: mov    edx,eax
01a04a: shl    edx,0x6
01a04d: mov    esi,DWORD PTR ds:0xb5264
01a053: add    esi,edx
01a055: mov    DWORD PTR [ebp-0x4],esi
01a058: mov    eax,DWORD PTR [ebp-0x4]
01a05b: mov    edx,DWORD PTR [ebp+0xc]
01a05e: mov    DWORD PTR [eax],edx
01a060: mov    eax,DWORD PTR [ebp-0x4]
01a063: mov    edx,DWORD PTR [ebp+0xc]
01a066: mov    DWORD PTR [eax+0x8],edx
01a069: mov    eax,DWORD PTR [ebp-0x4]
01a06c: mov    WORD PTR [eax+0x3e],0x0
01a072: mov    eax,DWORD PTR [ebp-0x4]
01a075: mov    WORD PTR [eax+0x3a],0x0
01a07b: mov    eax,DWORD PTR [ebp-0x4]
01a07e: mov    DWORD PTR [eax+0x1c],0x0
01a085: mov    eax,DWORD PTR [ebp-0x4]
01a088: mov    edx,DWORD PTR [ebp+0xc]
01a08b: mov    ecx,edx
01a08d: lea    ebx,[ecx*8+0x0]
01a094: sub    ebx,edx
01a096: mov    ecx,ebx
01a098: shl    ecx,0x4
01a09b: add    ecx,edx
01a09d: lea    edx,[ecx*4+0x0]
01a0a4: add    ecx,edx
01a0a6: lea    edx,[ecx*4+0x0]
01a0ad: mov    ecx,DWORD PTR ds:0xbff88
01a0b3: mov    ax,WORD PTR [eax+0x38]
01a0b7: cmp    WORD PTR [ecx+edx*1],ax
01a0bb: jg     0x1a0c6
01a0bd: mov    eax,DWORD PTR [ebp-0x4]
01a0c0: mov    WORD PTR [eax+0x38],0x0
01a0c6: lea    esp,[ebp-0xc]
01a0c9: pop    ebx
01a0ca: pop    esi
01a0cb: leave
01a0cc: ret
```

```c
/* 0x1a014 */
void ChangeCharacterView(int charid, int viewnum) {
  if (!is_valid_character(charid))
    quit("!ChangeCharacterView: invalid character specified");
  viewnum--;                                    /* script views are 1-based */
  CharacterInfo *chi = &game.chars[charid];
  chi->defview   = viewnum;      /* +0x00 */
  chi->view      = viewnum;      /* +0x08 */
  chi->animating = 0;            /* +0x3e (short) */
  chi->frame     = 0;            /* +0x3a (short) */
  chi->wait      = 0;            /* +0x1c */
  if (views[viewnum].numLoops /* WORD at +0 */ <= chi->loop)   /* chi->loop = +0x38 */
    chi->loop = 0;
}
```

### 3.4.4 `CreateGraphicOverlay` @0x11660

- export index: **11**
- implementation address: **0x11660**
- disassembly: 71 instructions (annotated)

```asm
011660: push   ebp
011661: mov    ebp,esp
011663: sub    esp,0x8
011666: mov    eax,DWORD PTR [ebp+0x10]
011669: mov    edx,eax
01166b: lea    eax,[edx*4+0x0]
011672: mov    edx,0xca94c
011677: mov    eax,DWORD PTR [eax+edx*1]
01167a: push   eax
01167b: mov    eax,DWORD PTR [ebp+0x10]
01167e: mov    edx,eax
011680: lea    eax,[edx*4+0x0]
011687: mov    edx,0xc5b2c
01168c: mov    eax,DWORD PTR [eax+edx*1]
01168f: push   eax
011690: call   0x482b4
011695: add    esp,0x8
011698: mov    eax,eax
01169a: mov    DWORD PTR [ebp-0x4],eax
01169d: mov    eax,DWORD PTR [ebp-0x4]
0116a0: push   eax
0116a1: call   0x1668
0116a6: add    esp,0x4
0116a9: mov    eax,DWORD PTR [ebp-0x4]
0116ac: push   eax
0116ad: call   0x25498
0116b2: add    esp,0x4
0116b5: mov    eax,eax
0116b7: push   eax
0116b8: mov    eax,DWORD PTR [ebp-0x4]
0116bb: push   eax
0116bc: call   0x250fc
0116c1: add    esp,0x8
0116c4: mov    eax,DWORD PTR [ebp+0x14]
0116c7: push   eax
0116c8: mov    eax,DWORD PTR [ebp+0x10]
0116cb: mov    edx,eax
0116cd: lea    eax,[edx*4+0x0]
0116d4: mov    edx,0xc0448
0116d9: mov    eax,DWORD PTR [eax+edx*1]
0116dc: push   eax
0116dd: push   0x0
0116df: push   0x0
0116e1: call   0x23c8
0116e6: add    esp,0x10
0116e9: mov    eax,DWORD PTR [ebp-0x4]
0116ec: push   eax
0116ed: push   0x64
0116ef: mov    eax,DWORD PTR [ebp+0xc]
0116f2: push   eax
0116f3: mov    eax,DWORD PTR [ebp+0x8]
0116f6: push   eax
0116f7: call   0x78a0
0116fc: add    esp,0x10
0116ff: mov    eax,eax
011701: mov    DWORD PTR [ebp-0x8],eax
011704: mov    eax,ds:0xc5294
011709: push   eax
01170a: call   0x1668
01170f: add    esp,0x4
011712: mov    edx,DWORD PTR [ebp-0x8]
011715: mov    eax,edx
011717: shl    eax,0x2
01171a: add    eax,edx
01171c: lea    edx,[eax*4+0x0]
011723: mov    eax,0xe5690
011728: mov    edx,DWORD PTR [edx+eax*1+0x4]
01172c: mov    eax,edx
01172e: jmp    0x11730
011730: leave
011731: ret
```

```c
/* 0x11660 */
int CreateGraphicOverlay(int xx, int yy, int slot, int trans) {
  int bmp = create_bitmap(spritewidth[slot] /*0xc5b2c*/, spriteheight[slot] /*0xca94c*/); /* 0x482b4 */
  wsetscreen(bmp);                                              /* 0x1668 */
  clear_to_color(bmp, bitmap_mask_color(bmp));                  /* 0x250fc(bmp, 0x25498(bmp)) */
  wputblock(0, 0, spritebitmaps[slot] /* 0xc0448 + slot*4 */, trans);   /* 0x23c8 */
  int id = add_screen_overlay(xx, yy, 100 /*OVER_CUSTOM*/, bmp);        /* 0x78a0 -> index */
  wsetscreen(abuf /*0xc5294*/);
  return screenover[id].type;                                   /* 0xe5690 + id*0x14, +0x04 */
}
```

### 3.4.5 `CreateTextOverlay` @0x11734

- export index: **12**
- implementation address: **0x11734**
- disassembly: 89 instructions (annotated)

```asm
011734: push   ebp
011735: mov    ebp,esp
011737: sub    esp,0x1fc
01173d: push   esi
01173e: push   ebx
01173f: lea    eax,[ebp+0x20]
011742: mov    DWORD PTR [ebp-0x1f8],eax
011748: mov    eax,DWORD PTR [ebp-0x1f8]
01174e: push   eax
01174f: mov    eax,DWORD PTR [ebp+0x1c]
011752: push   eax
011753: lea    eax,[ebp-0x1f4]
011759: push   eax
01175a: call   0x94c04
01175f: add    esp,0xc
011762: cmp    DWORD PTR [ebp+0x8],0x7530
011769: je     0x11792
01176b: mov    eax,DWORD PTR [ebp+0x8]
01176e: imul   eax,DWORD PTR ds:0xaf204
011775: mov    DWORD PTR [ebp+0x8],eax
011778: mov    eax,DWORD PTR [ebp+0xc]
01177b: imul   eax,DWORD PTR ds:0xaf208
011782: mov    DWORD PTR [ebp+0xc],eax
011785: mov    eax,DWORD PTR [ebp+0x10]
011788: imul   eax,DWORD PTR ds:0xaf204
01178f: mov    DWORD PTR [ebp+0x10],eax
011792: cmp    DWORD PTR [ebp+0x10],0x7
011796: jg     0x117b2
011798: mov    eax,ds:0xc5298
01179d: mov    edx,eax
01179f: sar    edx,0x1f
0117a2: mov    ecx,edx
0117a4: shr    ecx,0x1f
0117a7: lea    edx,[ecx+eax*1]
0117aa: mov    eax,edx
0117ac: sar    eax,0x1
0117af: mov    DWORD PTR [ebp+0x10],eax
0117b2: cmp    DWORD PTR [ebp+0x8],0x0
0117b6: jge    0x117eb
0117b8: mov    eax,ds:0xc5298
0117bd: mov    edx,eax
0117bf: sar    edx,0x1f
0117c2: mov    ecx,edx
0117c4: shr    ecx,0x1f
0117c7: lea    edx,[ecx+eax*1]
0117ca: mov    eax,edx
0117cc: sar    eax,0x1
0117cf: mov    edx,DWORD PTR [ebp+0x10]
0117d2: mov    ecx,edx
0117d4: sar    ecx,0x1f
0117d7: mov    ebx,ecx
0117d9: shr    ebx,0x1f
0117dc: lea    ecx,[ebx+edx*1]
0117df: mov    edx,ecx
0117e1: sar    edx,0x1
0117e4: mov    esi,eax
0117e6: sub    esi,edx
0117e8: mov    DWORD PTR [ebp+0x8],esi
0117eb: cmp    DWORD PTR [ebp+0x18],0x0
0117ef: jne    0x117f8
0117f1: mov    DWORD PTR [ebp+0x18],0x10
0117f8: mov    eax,ds:0xc0390
0117fd: mov    DWORD PTR [ebp-0x1fc],eax
011803: mov    DWORD PTR ds:0xc0390,0x2
01180d: mov    eax,DWORD PTR [ebp+0x18]
011810: neg    eax
011812: push   eax
011813: mov    eax,DWORD PTR [ebp+0x14]
011816: push   eax
011817: mov    eax,DWORD PTR [ebp-0x1fc]
01181d: push   eax
01181e: mov    eax,DWORD PTR [ebp+0x1c]
011821: push   eax
011822: mov    eax,DWORD PTR [ebp+0x10]
011825: push   eax
011826: mov    eax,DWORD PTR [ebp+0xc]
011829: push   eax
01182a: mov    eax,DWORD PTR [ebp+0x8]
01182d: push   eax
01182e: call   0x11070
011833: add    esp,0x1c
011836: mov    edx,eax
011838: mov    eax,edx
01183a: jmp    0x1183c
01183c: lea    esp,[ebp-0x204]
011842: pop    ebx
011843: pop    esi
011844: leave
011845: ret
```

```c
/* 0x11734 */
int CreateTextOverlay(int xx, int yy, int wii, int fontid, int clr, char *texx, ...) {
  char buf[/* -0x1f4, 0x1fc bytes */];
  va_list ap; va_start(ap, texx);
  helper_0x94c04(buf, texx, ap);   /* varargs formatting helper -- body computes a length via
                                      0x9c8e0 and writes buf[0]=0; see UNRESOLVED */
  va_end(ap);
  if (xx != 0x7530 /*OVR_AUTOPLACE*/) {
    xx  *= scalex;                 /* 0xaf204 */
    yy  *= scaley;                 /* 0xaf208 */
    wii *= scalex;
  }
  if (wii <= 7) wii = scrnwid / 2;                 /* 0xc5298 */
  if (xx < 0)   xx = scrnwid / 2 - wii / 2;
  if (clr == 0) clr = 0x10;
  int saved = crover_id /*0xc0390*/;
  crover_id = 2;
  return _display_at(xx, yy, wii, texx, saved, fontid, -clr);   /* 0x11070 */
}
```

### 3.4.6 `DisableHotspot` @0x174b4

- export index: **16**
- implementation address: **0x174b4**
- disassembly: 19 instructions (annotated)

```asm
0174b4: push   ebp
0174b5: mov    ebp,esp
0174b7: cmp    DWORD PTR [ebp+0x8],0x0
0174bb: setle  dl
0174be: movzx  eax,dl
0174c1: cmp    DWORD PTR [ebp+0x8],0x13
0174c5: setg   cl
0174c8: movzx  edx,cl
0174cb: or     al,dl
0174cd: test   al,al
0174cf: je     0x174de
0174d1: push   0x17489   ; "!DisableHotspot: invalid hotspot specified"
0174d6: call   0xfb30   ; quit
0174db: add    esp,0x4
0174de: mov    eax,ds:0xbff74
0174e3: mov    edx,DWORD PTR [ebp+0x8]
0174e6: mov    BYTE PTR [edx+eax*1+0x135c],0x0
0174ee: leave
0174ef: ret
```

```c
/* 0x174b4 */
void DisableHotspot(int hotspot) {
  if ((hotspot <= 0) || (hotspot > 0x13 /*19*/))
    quit("!DisableHotspot: invalid hotspot specified");
  /* *(char**)(0xbff74) = the loaded room struct */
  *(char *)(room + 0x135c + hotspot) = 0;     /* per-hotspot "enabled" byte */
}
```

### 3.4.7 `DisplaySpeechBackground` @0x119a0

- export index: **22**
- implementation address: **0x119a0**
- disassembly: 70 instructions (annotated)

```asm
0119a0: push   ebp
0119a1: mov    ebp,esp
0119a3: sub    esp,0x4
0119a6: push   edi
0119a7: push   esi
0119a8: push   ebx
0119a9: mov    eax,DWORD PTR [ebp+0xc]
0119ac: push   eax
0119ad: mov    edx,DWORD PTR [ebp+0x8]
0119b0: mov    eax,edx
0119b2: shl    eax,0x2
0119b5: add    eax,edx
0119b7: mov    edx,eax
0119b9: shl    edx,0x6
0119bc: mov    eax,ds:0xb5264
0119c1: mov    edx,DWORD PTR [eax+edx*1+0x20]
0119c5: and    edx,0xff000000
0119cb: mov    eax,edx
0119cd: shr    eax,0x18
0119d0: mov    edx,eax
0119d2: movzx  edx,dl
0119d5: mov    eax,edx
0119d7: neg    eax
0119d9: push   eax
0119da: push   0x1
0119dc: mov    eax,ds:0xc5298
0119e1: mov    edx,eax
0119e3: sar    edx,0x1f
0119e6: mov    ecx,edx
0119e8: shr    ecx,0x1f
0119eb: lea    edx,[ecx+eax*1]
0119ee: mov    eax,edx
0119f0: sar    eax,0x1
0119f3: push   eax
0119f4: mov    eax,DWORD PTR [ebp+0x8]
0119f7: push   eax
0119f8: push   0x7530
0119fd: call   0x11734   ; CreateTextOverlay
011a02: add    esp,0x18
011a05: mov    eax,eax
011a07: mov    DWORD PTR [ebp-0x4],eax
011a0a: mov    eax,DWORD PTR [ebp-0x4]
011a0d: push   eax
011a0e: call   0x7828
011a13: add    esp,0x4
011a16: mov    eax,eax
011a18: mov    ebx,eax
011a1a: mov    eax,ebx
011a1c: shl    eax,0x2
011a1f: add    eax,ebx
011a21: lea    esi,[eax*4+0x0]
011a28: mov    edi,0xe5690
011a2d: mov    eax,DWORD PTR [ebp+0xc]
011a30: push   eax
011a31: call   0x94be0   ; StrLen
011a36: add    esp,0x4
011a39: mov    ecx,eax
011a3b: mov    eax,ecx
011a3d: xor    edx,edx
011a3f: div    DWORD PTR ds:0xc53a0
011a45: lea    ecx,[eax+0x1]
011a48: mov    eax,ecx
011a4a: imul   eax,DWORD PTR ds:0xc031c   ; "("
011a51: mov    DWORD PTR [esi+edi*1+0x10],eax
011a55: lea    esp,[ebp-0x10]
011a58: pop    ebx
011a59: pop    esi
011a5a: pop    edi
011a5b: leave
011a5c: ret
```

```c
/* 0x119a0 */
int DisplaySpeechBackground(int charid, char *text) {
  int talkcolour = (game.chars[charid].flags /* +0x20 */ & 0xff000000) >> 24;
  int ovrl = CreateTextOverlay(0x7530 /*OVR_AUTOPLACE*/, charid, scrnwid / 2, 1 /*FONT_SPEECH*/,
                               -talkcolour, text);
  int idx = find_overlay_of_type(ovrl);            /* 0x7828 */
  screenover[idx].timeout /* +0x10 */ =
      (strlen(text) / play.text_speed + 1) * frames_per_second;   /* play+0xf4, 0xc031c */
  return ovrl;
}
```

### 3.4.8 `EnableHotspot` @0x1751c

- export index: **24**
- implementation address: **0x1751c**
- disassembly: 19 instructions (annotated)

```asm
01751c: push   ebp
01751d: mov    ebp,esp
01751f: cmp    DWORD PTR [ebp+0x8],0x0
017523: setle  dl
017526: movzx  eax,dl
017529: cmp    DWORD PTR [ebp+0x8],0x13
01752d: setg   cl
017530: movzx  edx,cl
017533: or     al,dl
017535: test   al,al
017537: je     0x17546
017539: push   0x174f0   ; "!EnableHotspot: invalid hotspot specified"
01753e: call   0xfb30   ; quit
017543: add    esp,0x4
017546: mov    eax,ds:0xbff74
01754b: mov    edx,DWORD PTR [ebp+0x8]
01754e: mov    BYTE PTR [edx+eax*1+0x135c],0x1
017556: leave
017557: ret
```

```c
/* 0x1751c */
void EnableHotspot(int hotspot) {
  if ((hotspot <= 0) || (hotspot > 0x13 /*19*/))
    quit("!EnableHotspot: invalid hotspot specified");
  *(char *)(room + 0x135c + hotspot) = 1;
}
```

### 3.4.9 `FileReadInt` @0x180d4

- export index: **34**
- implementation address: **0x180d4**
- disassembly: 22 instructions (annotated)

```asm
0180d4: push   ebp
0180d5: mov    ebp,esp
0180d7: mov    eax,DWORD PTR [ebp+0x8]
0180da: push   eax
0180db: call   0x94e54
0180e0: add    esp,0x4
0180e3: mov    eax,eax
0180e5: cmp    eax,0x49
0180e8: je     0x180f7
0180ea: push   0x180a7   ; "!FileReadInt: File read back in wrong order"
0180ef: call   0xfb30   ; quit
0180f4: add    esp,0x4
0180f7: mov    eax,DWORD PTR [ebp+0x8]
0180fa: push   eax
0180fb: call   0x94f38
018100: add    esp,0x4
018103: mov    edx,eax
018105: mov    eax,edx
018107: jmp    0x1810c
018109: lea    esi,[esi+0x0]
01810c: leave
01810d: ret
```

```c
/* 0x180d4 */
int FileReadInt(FILE *f) {
  int ch = fgetc(f);                              /* 0x94e54 */
  if (ch != 'I') quit("!FileReadInt: File read back in wrong order");
  return get_int(f);                              /* 0x94f38 */
}
```

### 3.4.10 `FileReadRawChar` @0x18110

- export index: **35**
- implementation address: **0x18110**
- disassembly: 12 instructions (annotated)

```asm
018110: push   ebp
018111: mov    ebp,esp
018113: mov    eax,DWORD PTR [ebp+0x8]
018116: push   eax
018117: call   0x94e54
01811c: add    esp,0x4
01811f: mov    edx,eax
018121: mov    eax,edx
018123: jmp    0x18128
018125: lea    esi,[esi+0x0]
018128: leave
018129: ret
```

```c
/* 0x18110 */
int FileReadRawChar(FILE *f) { return fgetc(f); }   /* 0x94e54 */
```

### 3.4.11 `FileReadRawInt` @0x1812c

- export index: **36**
- implementation address: **0x1812c**
- disassembly: 12 instructions (annotated)

```asm
01812c: push   ebp
01812d: mov    ebp,esp
01812f: mov    eax,DWORD PTR [ebp+0x8]
018132: push   eax
018133: call   0x94f38
018138: add    esp,0x4
01813b: mov    edx,eax
01813d: mov    eax,edx
01813f: jmp    0x18144
018141: lea    esi,[esi+0x0]
018144: leave
018145: ret
```

```c
/* 0x1812c */
int FileReadRawInt(FILE *f) { return get_int(f); }  /* 0x94f38 */
```

### 3.4.12 `FileWriteInt` @0x18084

- export index: **38**
- implementation address: **0x18084**
- disassembly: 15 instructions (annotated)

```asm
018084: push   ebp
018085: mov    ebp,esp
018087: mov    eax,DWORD PTR [ebp+0x8]
01808a: push   eax
01808b: push   0x49
01808d: call   0x94c3c
018092: add    esp,0x8
018095: mov    eax,DWORD PTR [ebp+0x8]
018098: push   eax
018099: mov    eax,DWORD PTR [ebp+0xc]
01809c: push   eax
01809d: call   0x94edc
0180a2: add    esp,0x8
0180a5: leave
0180a6: ret
```

```c
/* 0x18084 */
void FileWriteInt(FILE *f, int valuetoWrite) {
  fputc('I', f);                                  /* 0x94c3c(0x49, f) */
  putw(valuetoWrite, f);                          /* 0x94edc */
}
```

### 3.4.13 `FlipScreen` @0x175fc

- export index: **39**
- implementation address: **0x175fc**
- disassembly: 17 instructions (annotated)

```asm
0175fc: push   ebp
0175fd: mov    ebp,esp
0175ff: mov    eax,DWORD PTR [ebp+0x8]
017602: shr    eax,0x1f
017605: cmp    DWORD PTR [ebp+0x8],0x3
017609: setg   cl
01760c: movzx  edx,cl
01760f: or     al,dl
017611: test   al,al
017613: je     0x17622
017615: push   0x175d8   ; "!FlipScreen: invalid argument (0-3)"
01761a: call   0xfb30   ; quit
01761f: add    esp,0x4
017622: mov    eax,DWORD PTR [ebp+0x8]
017625: mov    ds:0xc56fc,ax
01762b: leave
01762c: ret
```

```c
/* 0x175fc */
void FlipScreen(int way) {
  if ((way < 0) || (way > 3)) quit("!FlipScreen: invalid argument (0-3)");
  play.screen_flipped = (short)way;               /* play+0x450 */
}
```

### 3.4.14 `FollowCharacter` @0x17e50

- export index: **40**
- implementation address: **0x17e50**
- disassembly: 12 instructions (annotated)

```asm
017e50: push   ebp
017e51: mov    ebp,esp
017e53: push   0x61
017e55: push   0xa
017e57: mov    eax,DWORD PTR [ebp+0xc]
017e5a: push   eax
017e5b: mov    eax,DWORD PTR [ebp+0x8]
017e5e: push   eax
017e5f: call   0x17dbc   ; FollowCharacterEx
017e64: add    esp,0x10
017e67: leave
017e68: ret
```

```c
/* 0x17e50 */
void FollowCharacter(int cchar, int follow) {
  FollowCharacterEx(cchar, follow, 0x0a, 0x61);   /* distance 10, flags 0x61 */
}
```

### 3.4.15 `FollowCharacterEx` @0x17dbc

- export index: **41**
- implementation address: **0x17dbc**
- disassembly: 51 instructions (annotated)

```asm
017dbc: push   ebp
017dbd: mov    ebp,esp
017dbf: push   esi
017dc0: push   ebx
017dc1: mov    eax,DWORD PTR [ebp+0x8]
017dc4: shr    eax,0x1f
017dc7: mov    edx,DWORD PTR [ebp+0x8]
017dca: cmp    DWORD PTR ds:0xb5260,edx
017dd0: setle  cl
017dd3: movzx  edx,cl
017dd6: or     eax,edx
017dd8: cmp    DWORD PTR [ebp+0xc],0xffffffff
017ddc: setl   cl
017ddf: movzx  edx,cl
017de2: mov    ecx,DWORD PTR [ebp+0xc]
017de5: cmp    DWORD PTR ds:0xb5260,ecx
017deb: setle  bl
017dee: movzx  ecx,bl
017df1: or     edx,ecx
017df3: or     al,dl
017df5: test   al,al
017df7: je     0x17e06
017df9: push   0x17d8b   ; "!FollowCharacter: Invalid character specified"
017dfe: call   0xfb30   ; quit
017e03: add    esp,0x4
017e06: mov    edx,DWORD PTR [ebp+0x8]
017e09: mov    eax,edx
017e0b: shl    eax,0x2
017e0e: add    eax,edx
017e10: mov    edx,eax
017e12: shl    edx,0x6
017e15: mov    eax,ds:0xb5264
017e1a: mov    ecx,DWORD PTR [ebp+0xc]
017e1d: mov    WORD PTR [eax+edx*1+0x24],cx
017e22: mov    edx,DWORD PTR [ebp+0x8]
017e25: mov    eax,edx
017e27: shl    eax,0x2
017e2a: add    eax,edx
017e2c: mov    edx,eax
017e2e: shl    edx,0x6
017e31: mov    eax,ds:0xb5264
017e36: mov    ecx,DWORD PTR [ebp+0x10]
017e39: shl    cx,0x8
017e3d: mov    esi,DWORD PTR [ebp+0x14]
017e40: or     esi,ecx
017e42: mov    WORD PTR [eax+edx*1+0x26],si
017e47: lea    esp,[ebp-0x8]
017e4a: pop    ebx
017e4b: pop    esi
017e4c: leave
017e4d: ret
```

```c
/* 0x17dbc */
void FollowCharacterEx(int cchar, int follow, int dist, int info) {
  if ((cchar < 0) || (cchar >= game.numcharacters /*0xb5260*/) ||
      (follow < -1) || (follow >= game.numcharacters))
    quit("!FollowCharacter: Invalid character specified");
  game.chars[cchar].following /* +0x24 (short) */ = (short)follow;
  game.chars[cchar].followinfo /* +0x26 (short) */ = (short)((dist << 8) | info);
}
```

### 3.4.16 `GetBackgroundFrame` @0x1a73c

- export index: **42**
- implementation address: **0x1a73c**
- disassembly: 8 instructions (annotated)

```asm
01a73c: push   ebp
01a73d: mov    ebp,esp
01a73f: mov    edx,DWORD PTR ds:0xc53ac
01a745: mov    eax,edx
01a747: jmp    0x1a74c
01a749: lea    esi,[esi+0x0]
01a74c: leave
01a74d: ret
```

```c
/* 0x1a73c */
int GetBackgroundFrame(void) { return play.bg_frame; }     /* play+0x100 */
```

### 3.4.17 `GetCurrentMusic` @0x179a8

- export index: **43**
- implementation address: **0x179a8**
- disassembly: 8 instructions (annotated)

```asm
0179a8: push   ebp
0179a9: mov    ebp,esp
0179ab: mov    edx,DWORD PTR ds:0xc5550
0179b1: mov    eax,edx
0179b3: jmp    0x179b8
0179b5: lea    esi,[esi+0x0]
0179b8: leave
0179b9: ret
```

```c
/* 0x179a8 */
int GetCurrentMusic(void) { return play.cur_music_number; }   /* play+0x2a4 */
```

### 3.4.18 `GetGameSpeed` @0x18ee8

- export index: **45**
- implementation address: **0x18ee8**
- disassembly: 8 instructions (annotated)

```asm
018ee8: push   ebp
018ee9: mov    ebp,esp
018eeb: mov    edx,DWORD PTR ds:0xc031c   ; "("
018ef1: mov    eax,edx
018ef3: jmp    0x18ef8
018ef5: lea    esi,[esi+0x0]
018ef8: leave
018ef9: ret
```

```c
/* 0x18ee8 */
int GetGameSpeed(void) { return frames_per_second; }   /* 0xc031c */
```

### 3.4.19 `GetHotspotAt` @0x193bc

- export index: **47**
- implementation address: **0x193bc**
- disassembly: 44 instructions (annotated)

```asm
0193bc: push   ebp
0193bd: mov    ebp,esp
0193bf: mov    ecx,DWORD PTR ds:0xbff60
0193c5: mov    eax,ecx
0193c7: cdq
0193c8: idiv   DWORD PTR ds:0xaf204
0193ce: add    DWORD PTR [ebp+0x8],eax
0193d1: mov    ecx,DWORD PTR ds:0xbff64
0193d7: mov    eax,ecx
0193d9: cdq
0193da: idiv   DWORD PTR ds:0xaf208
0193e0: add    DWORD PTR [ebp+0xc],eax
0193e3: movsx  eax,WORD PTR ds:0xb2a8c
0193ea: cmp    DWORD PTR [ebp+0x8],eax
0193ed: setge  dl
0193f0: movzx  eax,dl
0193f3: mov    edx,DWORD PTR [ebp+0x8]
0193f6: shr    edx,0x1f
0193f9: or     eax,edx
0193fb: mov    edx,DWORD PTR [ebp+0xc]
0193fe: shr    edx,0x1f
019401: or     eax,edx
019403: movsx  edx,WORD PTR ds:0xb2a8e
01940a: cmp    DWORD PTR [ebp+0xc],edx
01940d: setge  cl
019410: movzx  edx,cl
019413: or     al,dl
019415: test   al,al
019417: je     0x19420
019419: xor    eax,eax
01941b: jmp    0x19438
01941d: lea    esi,[esi+0x0]
019420: mov    eax,DWORD PTR [ebp+0xc]
019423: push   eax
019424: mov    eax,DWORD PTR [ebp+0x8]
019427: push   eax
019428: call   0xf370
01942d: add    esp,0x8
019430: mov    edx,eax
019432: mov    eax,edx
019434: jmp    0x19438
019436: mov    esi,esi
019438: leave
019439: ret
```

```c
/* 0x193bc */
int GetHotspotAt(int x, int y) {
  x += viewport_x /*0xbff60*/ / scalex;     /* 0xaf204 */
  y += viewport_y /*0xbff64*/ / scaley;     /* 0xaf208 */
  if ((x >= *(short *)0xb2a8c /*room width*/) || (x < 0) || (y < 0) ||
      (y >= *(short *)0xb2a8e /*room height*/))
    return 0;
  return get_hotspot_at(x, y);              /* 0xf370 */
}
```

### 3.4.20 `GetLocationType` @0x1943c

- export index: **51**
- implementation address: **0x1943c**
- disassembly: 87 instructions (annotated)

```asm
01943c: push   ebp
01943d: mov    ebp,esp
01943f: cmp    DWORD PTR ds:0xc0298,0x0
019446: jl     0x19450
019448: xor    eax,eax
01944a: jmp    0x19538
01944f: nop
019450: mov    ecx,DWORD PTR ds:0xbff60
019456: mov    eax,ecx
019458: cdq
019459: idiv   DWORD PTR ds:0xaf204
01945f: add    DWORD PTR [ebp+0x8],eax
019462: mov    ecx,DWORD PTR ds:0xbff64
019468: mov    eax,ecx
01946a: cdq
01946b: idiv   DWORD PTR ds:0xaf208
019471: add    DWORD PTR [ebp+0xc],eax
019474: movsx  eax,WORD PTR ds:0xb2a8c
01947b: cmp    DWORD PTR [ebp+0x8],eax
01947e: setge  dl
019481: movzx  eax,dl
019484: mov    edx,DWORD PTR [ebp+0x8]
019487: shr    edx,0x1f
01948a: or     eax,edx
01948c: mov    edx,DWORD PTR [ebp+0xc]
01948f: shr    edx,0x1f
019492: or     eax,edx
019494: movsx  edx,WORD PTR ds:0xb2a8e
01949b: cmp    DWORD PTR [ebp+0xc],edx
01949e: setge  cl
0194a1: movzx  edx,cl
0194a4: or     al,dl
0194a6: test   al,al
0194a8: je     0x194b4
0194aa: xor    eax,eax
0194ac: jmp    0x19538
0194b1: lea    esi,[esi+0x0]
0194b4: mov    eax,DWORD PTR [ebp+0xc]
0194b7: push   eax
0194b8: mov    eax,DWORD PTR [ebp+0x8]
0194bb: push   eax
0194bc: call   0x163c0
0194c1: add    esp,0x8
0194c4: mov    eax,eax
0194c6: test   eax,eax
0194c8: jl     0x194d4
0194ca: mov    eax,0x2
0194cf: jmp    0x19538
0194d1: lea    esi,[esi+0x0]
0194d4: mov    ecx,DWORD PTR ds:0xbff64
0194da: mov    eax,ecx
0194dc: cdq
0194dd: idiv   DWORD PTR ds:0xaf208
0194e3: mov    ecx,DWORD PTR [ebp+0xc]
0194e6: sub    ecx,eax
0194e8: push   ecx
0194e9: mov    ecx,DWORD PTR ds:0xbff60
0194ef: mov    eax,ecx
0194f1: cdq
0194f2: idiv   DWORD PTR ds:0xaf204
0194f8: mov    ecx,DWORD PTR [ebp+0x8]
0194fb: sub    ecx,eax
0194fd: push   ecx
0194fe: call   0x16108   ; GetObjectAt
019503: add    esp,0x8
019506: mov    eax,eax
019508: test   eax,eax
01950a: jl     0x19514
01950c: mov    eax,0x3
019511: jmp    0x19538
019513: nop
019514: mov    eax,DWORD PTR [ebp+0xc]
019517: push   eax
019518: mov    eax,DWORD PTR [ebp+0x8]
01951b: push   eax
01951c: call   0xf370
019521: add    esp,0x8
019524: mov    eax,eax
019526: test   eax,eax
019528: jle    0x19534
01952a: mov    eax,0x1
01952f: jmp    0x19538
019531: lea    esi,[esi+0x0]
019534: xor    eax,eax
019536: jmp    0x19538
019538: leave
019539: ret
```

```c
/* 0x1943c */
int GetLocationType(int x, int y) {
  if (*(int *)0xc0298 >= 0) return 0;        /* guard: "room is (still) changing" - see UNRESOLVED */
  x += viewport_x / scalex;
  y += viewport_y / scaley;
  if ((x >= room_width) || (x < 0) || (y < 0) || (y >= room_height)) return 0;

  if (get_region_at(x, y) /* 0x163c0 */ >= 0) return 2;      /* on a region */
  /* the call re-subtracts the viewport offset (the callee adds it again) */
  if (GetObjectAt(x - viewport_x / scalex, y - viewport_y / scaley) >= 0) return 3;
  if (get_hotspot_at(x, y) /* 0xf370 */ > 0) return 1;
  return 0;
}
```

### 3.4.21 `GetObjectAt` @0x16108

- export index: **52**
- implementation address: **0x16108**
- disassembly: 114 instructions (annotated)

```asm
016108: push   ebp
016109: mov    ebp,esp
01610b: sub    esp,0x18
01610e: mov    DWORD PTR [ebp-0x8],0xffffffff
016115: mov    DWORD PTR [ebp-0xc],0xffffffff
01611c: mov    ecx,DWORD PTR ds:0xbff60
016122: mov    eax,ecx
016124: cdq
016125: idiv   DWORD PTR ds:0xaf204
01612b: add    DWORD PTR [ebp+0x8],eax
01612e: mov    ecx,DWORD PTR ds:0xbff64
016134: mov    eax,ecx
016136: cdq
016137: idiv   DWORD PTR ds:0xaf208
01613d: add    DWORD PTR [ebp+0xc],eax
016140: mov    DWORD PTR [ebp-0x4],0x0
016147: mov    eax,ds:0xbff74
01614c: mov    edx,DWORD PTR [ebp-0x4]
01614f: cmp    DWORD PTR [eax+0x4],edx
016152: jg     0x1615c
016154: jmp    0x16264
016159: lea    esi,[esi+0x0]
01615c: mov    eax,DWORD PTR [ebp-0x4]
01615f: mov    edx,eax
016161: mov    eax,edx
016163: shl    eax,0x5
016166: mov    edx,DWORD PTR ds:0xcf76c
01616c: cmp    BYTE PTR [edx+eax*1+0x1c],0x1
016171: je     0x16178
016173: jmp    0x1625c
016178: mov    eax,DWORD PTR [ebp-0x4]
01617b: mov    edx,eax
01617d: mov    eax,edx
01617f: shl    eax,0x5
016182: mov    edx,DWORD PTR ds:0xcf76c
016188: mov    eax,DWORD PTR [edx+eax*1]
01618b: mov    DWORD PTR [ebp-0x10],eax
01618e: mov    eax,DWORD PTR [ebp-0x4]
016191: mov    edx,eax
016193: mov    eax,edx
016195: shl    eax,0x5
016198: mov    edx,DWORD PTR ds:0xcf76c
01619e: mov    eax,DWORD PTR [edx+eax*1+0x4]
0161a2: mov    DWORD PTR [ebp-0x14],eax
0161a5: push   0x0
0161a7: push   0x0
0161a9: push   0x0
0161ab: mov    eax,DWORD PTR [ebp-0x4]
0161ae: mov    edx,eax
0161b0: mov    eax,edx
0161b2: shl    eax,0x5
0161b5: mov    edx,DWORD PTR ds:0xcf76c
0161bb: movsx  eax,WORD PTR [edx+eax*1+0xc]
0161c0: push   eax
0161c1: mov    eax,DWORD PTR [ebp-0x4]
0161c4: mov    edx,eax
0161c6: mov    eax,edx
0161c8: shl    eax,0x5
0161cb: mov    edx,DWORD PTR ds:0xcf76c
0161d1: movsx  eax,WORD PTR [edx+eax*1+0xc]
0161d6: lea    edx,[eax*4+0x0]
0161dd: mov    eax,0xca94c
0161e2: mov    ecx,DWORD PTR [edx+eax*1]
0161e5: mov    eax,ecx
0161e7: cdq
0161e8: idiv   DWORD PTR ds:0xaf208
0161ee: mov    ecx,DWORD PTR [ebp-0x14]
0161f1: sub    ecx,eax
0161f3: push   ecx
0161f4: mov    eax,DWORD PTR [ebp-0x10]
0161f7: push   eax
0161f8: mov    eax,DWORD PTR [ebp+0xc]
0161fb: push   eax
0161fc: mov    eax,DWORD PTR [ebp+0x8]
0161ff: push   eax
016200: call   0x15fe4
016205: add    esp,0x20
016208: mov    eax,eax
01620a: test   eax,eax
01620c: jne    0x16210
01620e: jmp    0x1625c
016210: mov    eax,DWORD PTR [ebp-0x4]
016213: mov    edx,eax
016215: mov    eax,edx
016217: shl    eax,0x5
01621a: mov    edx,DWORD PTR ds:0xcf76c
016220: movsx  eax,WORD PTR [edx+eax*1+0xe]
016225: mov    DWORD PTR [ebp-0x18],eax
016228: cmp    DWORD PTR [ebp-0x18],0x0
01622c: jg     0x16245
01622e: mov    eax,DWORD PTR [ebp-0x4]
016231: mov    edx,eax
016233: mov    eax,edx
016235: shl    eax,0x5
016238: mov    edx,DWORD PTR ds:0xcf76c
01623e: mov    eax,DWORD PTR [edx+eax*1+0x4]
016242: mov    DWORD PTR [ebp-0x18],eax
016245: mov    eax,DWORD PTR [ebp-0x18]
016248: cmp    DWORD PTR [ebp-0x8],eax
01624b: jle    0x16250
01624d: jmp    0x1625c
01624f: nop
016250: mov    eax,DWORD PTR [ebp-0x4]
016253: mov    DWORD PTR [ebp-0xc],eax
016256: mov    eax,DWORD PTR [ebp-0x18]
016259: mov    DWORD PTR [ebp-0x8],eax
01625c: inc    DWORD PTR [ebp-0x4]
01625f: jmp    0x16147
016264: mov    edx,DWORD PTR [ebp-0xc]
016267: mov    eax,edx
016269: jmp    0x1626c
01626b: nop
01626c: leave
01626d: ret
```

```c
/* 0x16108 */
int GetObjectAt(int x, int y) {
  int best = -1, bestbase = -1;
  x += viewport_x / scalex;
  y += viewport_y / scaley;
  for (int i = 0; i < *(int *)(room /*0xbff74*/ + 4) /*numobj*/; i++) {
    if (objects[i].on /* 0xcf76c + i*0x20, byte +0x1c */ != 1) continue;
    int ox = objects[i].x;                        /* +0x00 */
    int oy = objects[i].y;                        /* +0x04 */
    int pic = *(short *)((char *)&objects[i] + 0x0c);
    if (!is_pos_in_sprite(x, y, ox, oy - spriteheight[pic] /*0xca94c*/ / scaley,
                          pic, 0, 0, 0) /* 0x15fe4 */)
      continue;
    int base = *(short *)((char *)&objects[i] + 0x0e);
    if (base <= 0) base = objects[i].y;
    if (bestbase > base) continue;
    best = i; bestbase = base;
  }
  return best;
}
```

### 3.4.22 `GetObjectX` @0x168e8

- export index: **53**
- implementation address: **0x168e8**
- disassembly: 23 instructions (annotated)

```asm
0168e8: push   ebp
0168e9: mov    ebp,esp
0168eb: mov    eax,DWORD PTR [ebp+0x8]
0168ee: push   eax
0168ef: call   0x24004
0168f4: add    esp,0x4
0168f7: mov    eax,eax
0168f9: test   eax,eax
0168fb: jne    0x1690a
0168fd: push   0x168c2   ; "!GetObjectX: invalid object number"
016902: call   0xfb30   ; quit
016907: add    esp,0x4
01690a: mov    eax,DWORD PTR [ebp+0x8]
01690d: mov    edx,eax
01690f: mov    eax,edx
016911: shl    eax,0x5
016914: mov    edx,DWORD PTR ds:0xcf76c
01691a: mov    ecx,DWORD PTR [edx+eax*1]
01691d: mov    eax,ecx
01691f: jmp    0x16924
016921: lea    esi,[esi+0x0]
016924: leave
016925: ret
```

```c
/* 0x168e8 */
int GetObjectX(int object) {
  if (!is_valid_object(object)) quit("!GetObjectX: invalid object number");
  return objects[object].x;                 /* 0xcf76c + object*0x20 */
}
```

### 3.4.23 `GetObjectY` @0x1694c

- export index: **54**
- implementation address: **0x1694c**
- disassembly: 23 instructions (annotated)

```asm
01694c: push   ebp
01694d: mov    ebp,esp
01694f: mov    eax,DWORD PTR [ebp+0x8]
016952: push   eax
016953: call   0x24004
016958: add    esp,0x4
01695b: mov    eax,eax
01695d: test   eax,eax
01695f: jne    0x1696e
016961: push   0x16926   ; "!GetObjectY: invalid object number"
016966: call   0xfb30   ; quit
01696b: add    esp,0x4
01696e: mov    eax,DWORD PTR [ebp+0x8]
016971: mov    edx,eax
016973: mov    eax,edx
016975: shl    eax,0x5
016978: mov    edx,DWORD PTR ds:0xcf76c
01697e: mov    ecx,DWORD PTR [edx+eax*1+0x4]
016982: mov    eax,ecx
016984: jmp    0x16988
016986: mov    esi,esi
016988: leave
016989: ret
```

```c
/* 0x1694c */
int GetObjectY(int object) {
  if (!is_valid_object(object)) quit("!GetObjectY: invalid object number");
  return objects[object].y;                 /* +0x04 */
}
```

### 3.4.24 `GetSaveSlotDescription` @0x6eb8

- export index: **56**
- implementation address: **0x6eb8**
- disassembly: 23 instructions (annotated)

```asm
006eb8: push   ebp
006eb9: mov    ebp,esp
006ebb: mov    eax,DWORD PTR [ebp+0xc]
006ebe: push   eax
006ebf: mov    eax,DWORD PTR [ebp+0x8]
006ec2: push   eax
006ec3: call   0x1cb60
006ec8: add    esp,0x8
006ecb: mov    eax,eax
006ecd: test   eax,eax
006ecf: jne    0x6ed8
006ed1: mov    eax,0x1
006ed6: jmp    0x6ef0
006ed8: push   0x6ea8   ; "INVALID SLOT"
006edd: mov    eax,DWORD PTR [ebp+0xc]
006ee0: push   eax
006ee1: call   0x94ff0
006ee6: add    esp,0x8
006ee9: xor    eax,eax
006eeb: jmp    0x6ef0
006eed: lea    esi,[esi+0x0]
006ef0: leave
006ef1: ret
```

```c
/* 0x6eb8 */
int GetSaveSlotDescription(int slnum, char *description) {
  if (!read_save_slot_description(slnum, description) /* 0x1cb60 */) {
    strcpy(description, "INVALID SLOT");
    return 0;
  }
  return 1;
}
```

### 3.4.25 `GetSliderValue` @0x18844

- export index: **57**
- implementation address: **0x18844**
- disassembly: 60 instructions (annotated)

```asm
018844: push   ebp
018845: mov    ebp,esp
018847: sub    esp,0x4
01884a: push   ebx
01884b: mov    eax,DWORD PTR [ebp+0x8]
01884e: shr    eax,0x1f
018851: mov    edx,DWORD PTR [ebp+0x8]
018854: cmp    DWORD PTR ds:0xbd414,edx
01885a: setle  cl
01885d: movzx  edx,cl
018860: or     al,dl
018862: test   al,al
018864: je     0x18873
018866: push   0x187ea   ; "!GetSliderValue: invalid GUI number"
01886b: call   0xfb30   ; quit
018870: add    esp,0x4
018873: mov    eax,DWORD PTR [ebp+0xc]
018876: push   eax
018877: mov    eax,DWORD PTR [ebp+0x8]
01887a: mov    edx,eax
01887c: add    edx,edx
01887e: add    edx,eax
018880: mov    ecx,edx
018882: shl    ecx,0x5
018885: add    ecx,eax
018887: lea    eax,[ecx*4+0x0]
01888e: mov    edx,eax
018890: add    edx,DWORD PTR ds:0xbff78
018896: push   edx
018897: call   0x248c0
01889c: add    esp,0x8
01889f: mov    eax,eax
0188a1: cmp    eax,0x4
0188a4: je     0x188b3
0188a6: push   0x1880e   ; "!GetSliderValue: specified control is not a slider"
0188ab: call   0xfb30   ; quit
0188b0: add    esp,0x4
0188b3: mov    eax,DWORD PTR [ebp+0x8]
0188b6: mov    edx,eax
0188b8: add    edx,edx
0188ba: add    edx,eax
0188bc: mov    ecx,edx
0188be: shl    ecx,0x5
0188c1: add    ecx,eax
0188c3: lea    eax,[ecx*4+0x0]
0188ca: mov    edx,DWORD PTR ds:0xbff78
0188d0: mov    ecx,DWORD PTR [ebp+0xc]
0188d3: mov    ebx,ecx
0188d5: lea    ecx,[ebx*4+0x0]
0188dc: add    eax,edx
0188de: mov    edx,DWORD PTR [ecx+eax*1+0x94]
0188e5: mov    DWORD PTR [ebp-0x4],edx
0188e8: mov    eax,DWORD PTR [ebp-0x4]
0188eb: mov    edx,DWORD PTR [eax+0x28]
0188ee: mov    eax,edx
0188f0: jmp    0x188f4
0188f2: mov    esi,esi
0188f4: mov    ebx,DWORD PTR [ebp-0x8]
0188f7: leave
0188f8: ret
```

```c
/* 0x18844 */
int GetSliderValue(int guin, int objn) {
  if ((guin < 0) || (guin >= numguis /*0xbd414*/)) quit("!GetSliderValue: invalid GUI number");
  if (get_control_type(&guis[guin], objn) /* 0x248c0 */ != 4 /*kButtonSlider*/)
    quit("!GetSliderValue: specified control is not a slider");
  /* guis base 0xbff78, stride 0x1c1? -> guis[guin] address = 0xbff78 + guin*0x1c4-ish,
     control pointer table at +0x94 */
  Control *ctl = guis[guin].controls[objn];
  return ctl->value;                        /* +0x28 */
}
```

### 3.4.26 `GetTime` @0x14d34

- export index: **58**
- implementation address: **0x14d34**
- disassembly: 48 instructions (annotated)

```asm
014d34: push   ebp
014d35: mov    ebp,esp
014d37: sub    esp,0x8
014d3a: lea    eax,[ebp-0x4]
014d3d: push   eax
014d3e: call   0x9641c
014d43: add    esp,0x4
014d46: lea    eax,[ebp-0x8]
014d49: push   eax
014d4a: call   0x96454
014d4f: add    esp,0x4
014d52: cmp    DWORD PTR [ebp+0x8],0x1
014d56: jne    0x14d60
014d58: movzx  edx,BYTE PTR [ebp-0x3]
014d5c: mov    eax,edx
014d5e: jmp    0x14db4
014d60: cmp    DWORD PTR [ebp+0x8],0x2
014d64: jne    0x14d70
014d66: movzx  edx,BYTE PTR [ebp-0x4]
014d6a: mov    eax,edx
014d6c: jmp    0x14db4
014d6e: mov    esi,esi
014d70: cmp    DWORD PTR [ebp+0x8],0x3
014d74: jne    0x14d80
014d76: movzx  edx,BYTE PTR [ebp-0x1]
014d7a: mov    eax,edx
014d7c: jmp    0x14db4
014d7e: mov    esi,esi
014d80: cmp    DWORD PTR [ebp+0x8],0x4
014d84: jne    0x14d90
014d86: movsx  edx,BYTE PTR [ebp-0x6]
014d8a: mov    eax,edx
014d8c: jmp    0x14db4
014d8e: mov    esi,esi
014d90: cmp    DWORD PTR [ebp+0x8],0x5
014d94: jne    0x14da0
014d96: movsx  edx,BYTE PTR [ebp-0x5]
014d9a: mov    eax,edx
014d9c: jmp    0x14db4
014d9e: mov    esi,esi
014da0: push   0x14d0e   ; "!GetTime: invalid parameter passed"
014da5: call   0xfb30   ; quit
014daa: add    esp,0x4
014dad: xor    eax,eax
014daf: jmp    0x14db4
014db1: lea    esi,[esi+0x0]
014db4: leave
014db5: ret
```

```c
/* 0x14d34 */
int GetTime(int what) {
  struct time t;   /* MSVC/DOS: ti_min(+0) ti_hour(+1) ti_hund(+2) ti_sec(+3) -- buffer at ebp-4 */
  struct date d;   /* MSVC/DOS: da_year(+0..+1) da_day(+2) da_mon(+3)          -- buffer at ebp-8 */
  gettime(&t);     /* 0x9641c */
  getdate(&d);     /* 0x96454 */
  switch (what) {
    case 1: return (unsigned char)t.ti_hour;    /* [ebp-0x3], movzx */
    case 2: return (unsigned char)t.ti_min;     /* [ebp-0x4], movzx */
    case 3: return (unsigned char)t.ti_sec;     /* [ebp-0x1], movzx */
    case 4: return (signed char)  d.da_day;     /* [ebp-0x6], movsx */
    case 5: return (signed char)  d.da_mon;     /* [ebp-0x5], movsx */
    default: quit("!GetTime: invalid parameter passed");
  }
  return 0;
}
```
(The exact field names of the two DOS structs are inferred from the MSVC 6 headers; what is
measured is the byte offsets: 1 -> ebp-3, 2 -> ebp-4, 3 -> ebp-1 (all 4 bytes above ebp-8),
4 -> ebp-6, 5 -> ebp-5.)

### 3.4.27 `GetViewportX` @0x1a668

- export index: **59**
- implementation address: **0x1a668**
- disassembly: 14 instructions (annotated)

```asm
01a668: push   ebp
01a669: mov    ebp,esp
01a66b: sub    esp,0x4
01a66e: mov    eax,ds:0xbff60
01a673: mov    DWORD PTR [ebp-0x4],eax
01a676: mov    eax,DWORD PTR [ebp-0x4]
01a679: cdq
01a67a: idiv   DWORD PTR ds:0xaf204
01a680: mov    ecx,eax
01a682: mov    eax,ecx
01a684: jmp    0x1a688
01a686: mov    esi,esi
01a688: leave
01a689: ret
```

```c
/* 0x1a668 */
int GetViewportX(void) { return viewport_x /*0xbff60*/ / scalex; }   /* 0xaf204 */
```

### 3.4.28 `GetViewportY` @0x1a68c

- export index: **60**
- implementation address: **0x1a68c**
- disassembly: 14 instructions (annotated)

```asm
01a68c: push   ebp
01a68d: mov    ebp,esp
01a68f: sub    esp,0x4
01a692: mov    eax,ds:0xbff64
01a697: mov    DWORD PTR [ebp-0x4],eax
01a69a: mov    eax,DWORD PTR [ebp-0x4]
01a69d: cdq
01a69e: idiv   DWORD PTR ds:0xaf208
01a6a4: mov    ecx,eax
01a6a6: mov    eax,ecx
01a6a8: jmp    0x1a6ac
01a6aa: mov    esi,esi
01a6ac: leave
01a6ad: ret
```

```c
/* 0x1a68c */
int GetViewportY(void) { return viewport_y /*0xbff64*/ / scaley; }   /* 0xaf208 */
```

### 3.4.29 `InputBox` @0x17f60

- export index: **62**
- implementation address: **0x17f60**
- disassembly: 12 instructions (annotated)

```asm
017f60: push   ebp
017f61: mov    ebp,esp
017f63: call   0x6e30
017f68: mov    eax,DWORD PTR [ebp+0xc]
017f6b: push   eax
017f6c: mov    eax,DWORD PTR [ebp+0x8]
017f6f: push   eax
017f70: call   0x278d8
017f75: add    esp,0x8
017f78: call   0x6e58
017f7d: leave
017f7e: ret
```

```c
/* 0x17f60 */
void InputBox(char *prompt, char *buffer) {
  setup_for_dialog();              /* 0x6e30 */
  do_input_box(prompt, buffer);    /* 0x278d8 */
  restore_after_dialog();          /* 0x6e58 */
}
```

### 3.4.30 `IsMusicPlaying` @0x176e4

- export index: **67**
- implementation address: **0x176e4**
- disassembly: 42 instructions (annotated)

```asm
0176e4: push   ebp
0176e5: mov    ebp,esp
0176e7: cmp    DWORD PTR ds:0xc0348,0x0
0176ee: je     0x176f8
0176f0: mov    eax,0x1
0176f5: jmp    0x17764
0176f7: nop
0176f8: cmp    DWORD PTR ds:0xc0310,0x0
0176ff: je     0x17714
017701: mov    eax,ds:0xfadc0
017706: test   eax,eax
017708: jl     0x17714
01770a: mov    eax,0x1
01770f: jmp    0x17764
017711: lea    esi,[esi+0x0]
017714: cmp    DWORD PTR ds:0xbff48,0x0
01771b: je     0x17730
01771d: call   0x890c0
017722: mov    eax,eax
017724: test   eax,eax
017726: je     0x17730
017728: mov    eax,0x1
01772d: jmp    0x17764
01772f: nop
017730: cmp    DWORD PTR ds:0xc03a8,0x0
017737: je     0x17760
017739: cmp    DWORD PTR ds:0xc03ac,0x0
017740: jl     0x17760
017742: mov    eax,ds:0xc03a4
017747: push   eax
017748: call   0x54c8c
01774d: add    esp,0x4
017750: mov    eax,eax
017752: test   eax,eax
017754: jl     0x17760
017756: mov    eax,0x1
01775b: jmp    0x17764
01775d: lea    esi,[esi+0x0]
017760: xor    eax,eax
017762: jmp    0x17764
017764: leave
017765: ret
```

```c
/* 0x176e4 */
int IsMusicPlaying(void) {
  if (*(int *)0xc0348) return 1;                    /* CD-audio channel active */
  if (*(int *)0xc0310 && *(int *)0xfadc0 >= 0) return 1;      /* MOD/stream channel */
  if (*(int *)0xbff48 && poll_mp3() /*0x890c0*/) return 1;
  if (*(int *)0xc03a8 && *(int *)0xc03ac >= 0 &&
      audio_clip_is_playing(*(int *)0xc03a4) /*0x54c8c*/ >= 0) return 1;
  return 0;
}
```

### 3.4.31 `IsObjectAnimating` @0x169b4

- export index: **68**
- implementation address: **0x169b4**
- disassembly: 25 instructions (annotated)

```asm
0169b4: push   ebp
0169b5: mov    ebp,esp
0169b7: mov    eax,DWORD PTR [ebp+0x8]
0169ba: push   eax
0169bb: call   0x24004
0169c0: add    esp,0x4
0169c3: mov    eax,eax
0169c5: test   eax,eax
0169c7: jne    0x169d6
0169c9: push   0x1698a   ; "!IsObjectAnimating: invalid object number"
0169ce: call   0xfb30   ; quit
0169d3: add    esp,0x4
0169d6: mov    eax,DWORD PTR [ebp+0x8]
0169d9: mov    edx,eax
0169db: mov    eax,edx
0169dd: shl    eax,0x5
0169e0: mov    edx,DWORD PTR ds:0xcf76c
0169e6: cmp    BYTE PTR [edx+eax*1+0x1a],0x0
0169eb: setne  al
0169ee: movzx  edx,al
0169f1: mov    eax,edx
0169f3: jmp    0x169f8
0169f5: lea    esi,[esi+0x0]
0169f8: leave
0169f9: ret
```

```c
/* 0x169b4 */
int IsObjectAnimating(int object) {
  if (!is_valid_object(object)) quit("!IsObjectAnimating: invalid object number");
  return objects[object].animating /* byte +0x1a */ != 0;
}
```

### 3.4.32 `IsSoundPlaying` @0x15230

- export index: **69**
- implementation address: **0x15230**
- disassembly: 20 instructions (annotated)

```asm
015230: push   ebp
015231: mov    ebp,esp
015233: cmp    DWORD PTR ds:0xc03a4,0x0
01523a: jl     0x1525c
01523c: mov    eax,ds:0xc03a4
015241: push   eax
015242: call   0x54c8c
015247: add    esp,0x4
01524a: mov    eax,eax
01524c: test   eax,eax
01524e: jge    0x15254
015250: xor    eax,eax
015252: jmp    0x15260
015254: mov    eax,0x1
015259: jmp    0x15260
01525b: nop
01525c: xor    eax,eax
01525e: jmp    0x15260
015260: leave
015261: ret
```

```c
/* 0x15230 */
int IsSoundPlaying(void) {
  if (*(int *)0xc03a4 /*current sound clip*/ < 0) return 0;
  return audio_clip_is_playing(*(int *)0xc03a4) /*0x54c8c*/ >= 0;
}
```

### 3.4.33 `LoseInventory` @0x153f4

- export index: **70**
- implementation address: **0x153f4**
- disassembly: 53 instructions (annotated)

```asm
0153f4: push   ebp
0153f5: mov    ebp,esp
0153f7: push   ebx
0153f8: mov    eax,DWORD PTR [ebp+0x8]
0153fb: shr    eax,0x1f
0153fe: cmp    DWORD PTR [ebp+0x8],0x63
015402: setg   cl
015405: movzx  edx,cl
015408: or     al,dl
01540a: test   al,al
01540c: je     0x1541b
01540e: push   0x153cb   ; "!LoseInventory: invalid inventory number"
015413: call   0xfb30   ; quit
015418: add    esp,0x4
01541b: mov    eax,ds:0xcf770
015420: mov    edx,DWORD PTR [ebp+0x8]
015423: mov    ecx,edx
015425: lea    edx,[ecx*2+0x0]
01542c: cmp    WORD PTR [edx+eax*1+0x44],0x0
015432: jle    0x1544a
015434: mov    eax,ds:0xcf770
015439: mov    edx,DWORD PTR [ebp+0x8]
01543c: mov    ecx,edx
01543e: lea    edx,[ecx*2+0x0]
015445: dec    WORD PTR [edx+eax*1+0x44]
01544a: mov    eax,ds:0xcf770
01544f: mov    edx,DWORD PTR [eax+0x34]
015452: cmp    DWORD PTR [ebp+0x8],edx
015455: sete   dl
015458: movzx  eax,dl
01545b: mov    edx,DWORD PTR ds:0xcf770
015461: mov    ecx,DWORD PTR [ebp+0x8]
015464: mov    ebx,ecx
015466: lea    ecx,[ebx*2+0x0]
01546d: cmp    WORD PTR [ecx+edx*1+0x44],0x0
015473: setle  cl
015476: movzx  edx,cl
015479: and    al,dl
01547b: test   al,al
01547d: je     0x154a1
01547f: mov    eax,ds:0xcf770
015484: mov    DWORD PTR [eax+0x34],0xffffffff
01548b: call   0x19378   ; GetCursorMode
015490: mov    eax,eax
015492: cmp    eax,0x4
015495: jne    0x154a1
015497: push   0x0
015499: call   0xa674   ; SetCursorMode
01549e: add    esp,0x4
0154a1: call   0xd468
0154a6: mov    ebx,DWORD PTR [ebp-0x4]
0154a9: leave
0154aa: ret
```

```c
/* 0x153f4 */
void LoseInventory(int item) {
  if ((item < 0) || (item > 0x63 /*99*/)) quit("!LoseInventory: invalid inventory number");
  if (playerchar /*0xcf770*/->inv[item] /* +0x44, short */ > 0)
    playerchar->inv[item]--;
  if (item == playerchar->activeinv /* +0x34 */ && playerchar->inv[item] <= 0) {
    playerchar->activeinv = -1;
    if (GetCursorMode() /*0x19378*/ == 4 /*MODE_USE*/)
      set_cursor_mode(0);              /* 0xa674 */
  }
  update_invorder();                   /* 0xd468 */
}
```

### 3.4.34 `MergeObject` @0x13fc0

- export index: **71**
- implementation address: **0x13fc0**
- disassembly: 91 instructions (annotated)

```asm
013fc0: push   ebp
013fc1: mov    ebp,esp
013fc3: sub    esp,0x4
013fc6: push   ebx
013fc7: mov    eax,DWORD PTR [ebp+0x8]
013fca: push   eax
013fcb: call   0x24004
013fd0: add    esp,0x4
013fd3: mov    eax,eax
013fd5: test   eax,eax
013fd7: jne    0x13fe6
013fd9: push   0x13f53   ; "!MergeObject: invalid object specified"
013fde: call   0xfb30   ; quit
013fe3: add    esp,0x4
013fe6: mov    eax,DWORD PTR [ebp+0x8]
013fe9: push   eax
013fea: call   0xdc48
013fef: add    esp,0x4
013ff2: mov    eax,ds:0xc03f4
013ff7: mov    DWORD PTR [ebp-0x4],eax
013ffa: mov    eax,ds:0xc53ac
013fff: mov    edx,eax
014001: lea    eax,[edx*4+0x0]
014008: mov    edx,0xaf20c
01400d: mov    eax,DWORD PTR [eax+edx*1+0x3a08]
014014: mov    ds:0xc03f4,eax
014019: mov    eax,ds:0xc03f4
01401e: push   eax
01401f: call   0x254ac
014024: add    esp,0x4
014027: mov    ebx,eax
014029: mov    eax,DWORD PTR [ebp+0x8]
01402c: mov    edx,eax
01402e: lea    eax,[edx*4+0x0]
014035: mov    edx,0xe5be0
01403a: mov    eax,DWORD PTR [eax+edx*1]
01403d: push   eax
01403e: call   0x254ac
014043: add    esp,0x4
014046: mov    eax,eax
014048: cmp    ebx,eax
01404a: setne  al
01404d: test   al,al
01404f: je     0x1405e
014051: push   0x13f7a   ; "!MergeObject: unable to merge object due to color depth differences"
014056: call   0xfb30   ; quit
01405b: add    esp,0x4
01405e: mov    eax,DWORD PTR [ebp+0x8]
014061: mov    edx,eax
014063: lea    eax,[edx*4+0x0]
01406a: mov    edx,0xe5be0
01406f: mov    eax,DWORD PTR [eax+edx*1]
014072: push   eax
014073: mov    eax,DWORD PTR [ebp+0x8]
014076: mov    edx,eax
014078: mov    eax,edx
01407a: shl    eax,0x5
01407d: mov    edx,DWORD PTR ds:0xcf76c
014083: mov    eax,DWORD PTR [edx+eax*1+0x4]
014087: imul   eax,DWORD PTR ds:0xaf208
01408e: mov    edx,DWORD PTR [ebp+0x8]
014091: mov    ecx,edx
014093: mov    edx,ecx
014095: shl    edx,0x5
014098: mov    ecx,DWORD PTR ds:0xcf76c
01409e: movsx  edx,WORD PTR [ecx+edx*1+0xc]
0140a3: lea    ecx,[edx*4+0x0]
0140aa: mov    edx,0xca94c
0140af: sub    eax,DWORD PTR [ecx+edx*1]
0140b2: push   eax
0140b3: mov    eax,DWORD PTR [ebp+0x8]
0140b6: mov    edx,eax
0140b8: mov    eax,edx
0140ba: shl    eax,0x5
0140bd: mov    edx,DWORD PTR ds:0xcf76c
0140c3: mov    eax,DWORD PTR [edx+eax*1]
0140c6: imul   eax,DWORD PTR ds:0xaf204
0140cd: push   eax
0140ce: call   0xd92c
0140d3: add    esp,0xc
0140d6: mov    eax,DWORD PTR [ebp-0x4]
0140d9: mov    ds:0xc03f4,eax
0140de: mov    eax,DWORD PTR [ebp+0x8]
0140e1: mov    edx,eax
0140e3: mov    eax,edx
0140e5: shl    eax,0x5
0140e8: mov    edx,DWORD PTR ds:0xcf76c
0140ee: mov    BYTE PTR [edx+eax*1+0x1c],0x2
0140f3: mov    ebx,DWORD PTR [ebp-0x8]
0140f6: leave
0140f7: ret
```

```c
/* 0x13fc0 */
void MergeObject(int object) {
  if (!is_valid_object(object)) quit("!MergeObject: invalid object specified");
  helper_0xdc48(object);                       /* per-object pre-step (unidentified, see UNRESOLVED) */
  int oldabuf = abuf;                          /* 0xc03f4 */
  abuf = thisroom.ebscene[play.bg_frame];      /* ebscene[] array base 0xb2c14, play.bg_frame = play+0x100 */
  if (bitmap_color_depth(abuf) /*0x254ac*/ !=
      bitmap_color_depth(spritebitmaps[object] /* 0xe5be0 + object*4 */))
    quit("!MergeObject: unable to merge object due to color depth differences");
  blit_sprite(objects[object].x /*+0*/ * scalex,
              objects[object].y /*+4*/ * scaley - spriteheight[pic /* +0x0c */] /*0xca94c*/ / 1,
              spritebitmaps[object]);      /* 0xd92c(x, y, bmp) */
  abuf = oldabuf;
  objects[object].on /* +0x1c */ = 2;          /* merged into the background */
}
```

### 3.4.35 `MoveCharacterBlocking` @0x1a528

- export index: **73**
- implementation address: **0x1a528**
- disassembly: 37 instructions (annotated)

```asm
01a528: push   ebp
01a529: mov    ebp,esp
01a52b: cmp    DWORD PTR [ebp+0x14],0x0
01a52f: je     0x1a548
01a531: mov    eax,DWORD PTR [ebp+0x10]
01a534: push   eax
01a535: mov    eax,DWORD PTR [ebp+0xc]
01a538: push   eax
01a539: mov    eax,DWORD PTR [ebp+0x8]
01a53c: push   eax
01a53d: call   0x19990   ; MoveCharacterDirect
01a542: add    esp,0xc
01a545: jmp    0x1a55c
01a547: nop
01a548: mov    eax,DWORD PTR [ebp+0x10]
01a54b: push   eax
01a54c: mov    eax,DWORD PTR [ebp+0xc]
01a54f: push   eax
01a550: mov    eax,DWORD PTR [ebp+0x8]
01a553: push   eax
01a554: call   0x19970   ; MoveCharacter
01a559: add    esp,0xc
01a55c: mov    edx,DWORD PTR [ebp+0x8]
01a55f: mov    eax,edx
01a561: shl    eax,0x2
01a564: add    eax,edx
01a566: mov    edx,eax
01a568: shl    edx,0x6
01a56b: mov    eax,edx
01a56d: add    eax,DWORD PTR ds:0xb5264
01a573: lea    edx,[eax+0x3c]
01a576: push   edx
01a577: push   0x2
01a579: call   0x20480
01a57e: add    esp,0x8
01a581: leave
01a582: ret
```

```c
/* 0x1a528 */
void MoveCharacterBlocking(int cchar, int x, int y, int direct) {
  if (direct) MoveCharacterDirect(cchar, x, y);     /* 0x19990 */
  else        MoveCharacter(cchar, x, y);           /* 0x19970 */
  do_main_cycle(2, &game.chars[cchar].walking /* +0x3c */);     /* 0x20480 */
}
```

### 3.4.36 `MoveCharacterDirect` @0x19990

- export index: **74**
- implementation address: **0x19990**
- disassembly: 14 instructions (annotated)

```asm
019990: push   ebp
019991: mov    ebp,esp
019993: push   0x0
019995: push   0x1
019997: mov    eax,DWORD PTR [ebp+0x10]
01999a: push   eax
01999b: mov    eax,DWORD PTR [ebp+0xc]
01999e: push   eax
01999f: mov    eax,DWORD PTR [ebp+0x8]
0199a2: push   eax
0199a3: call   0x16b98
0199a8: add    esp,0x14
0199ab: leave
0199ac: ret
```

```c
/* 0x19990 */
void MoveCharacterDirect(int cchar, int x, int y) {
  walk_character(cchar, x, y, 1, 0);                /* 0x16b98 */
}
```

### 3.4.37 `MoveCharacterStraight` @0x19a24

- export index: **75**
- implementation address: **0x19a24**
- disassembly: 75 instructions (annotated)

```asm
019a24: push   ebp
019a25: mov    ebp,esp
019a27: sub    esp,0x8
019a2a: mov    eax,DWORD PTR [ebp+0x8]
019a2d: push   eax
019a2e: call   0x2403c   ; is_valid_character
019a33: add    esp,0x4
019a36: mov    eax,eax
019a38: test   eax,eax
019a3a: jne    0x19a49
019a3c: push   0x199ad   ; "!MoveCharacterStraight: invalid character specified"
019a41: call   0xfb30   ; quit
019a46: add    esp,0x4
019a49: mov    edx,DWORD PTR [ebp+0x8]
019a4c: mov    eax,edx
019a4e: shl    eax,0x2
019a51: add    eax,edx
019a53: mov    edx,eax
019a55: shl    edx,0x6
019a58: mov    eax,ds:0xb5264
019a5d: mov    edx,DWORD PTR [eax+edx*1+0xc]
019a61: cmp    DWORD PTR ds:0xc0290,edx
019a67: je     0x19a76
019a69: push   0x199e1   ; "!MoveCharacterStraight: specified character not in current room"
019a6e: call   0xfb30   ; quit
019a73: add    esp,0x4
019a76: mov    eax,DWORD PTR [ebp+0xc]
019a79: mov    DWORD PTR [ebp-0x4],eax
019a7c: mov    eax,DWORD PTR [ebp+0x10]
019a7f: mov    DWORD PTR [ebp-0x8],eax
019a82: mov    eax,ds:0xaf210
019a87: mov    ds:0xf8c14,eax
019a8c: mov    eax,DWORD PTR [ebp+0x10]
019a8f: push   eax
019a90: mov    eax,DWORD PTR [ebp+0xc]
019a93: push   eax
019a94: mov    edx,DWORD PTR [ebp+0x8]
019a97: mov    eax,edx
019a99: shl    eax,0x2
019a9c: add    eax,edx
019a9e: mov    edx,eax
019aa0: shl    edx,0x6
019aa3: mov    eax,ds:0xb5264
019aa8: mov    edx,DWORD PTR [eax+edx*1+0x18]
019aac: push   edx
019aad: mov    edx,DWORD PTR [ebp+0x8]
019ab0: mov    eax,edx
019ab2: shl    eax,0x2
019ab5: add    eax,edx
019ab7: mov    edx,eax
019ab9: shl    edx,0x6
019abc: mov    eax,ds:0xb5264
019ac1: mov    edx,DWORD PTR [eax+edx*1+0x14]
019ac5: push   edx
019ac6: call   0x3f854
019acb: add    esp,0x10
019ace: mov    eax,eax
019ad0: test   eax,eax
019ad2: jne    0x19ae4   ; "j"
019ad4: mov    eax,ds:0xf8c18
019ad9: mov    DWORD PTR [ebp-0x4],eax
019adc: mov    eax,ds:0xf8c1c
019ae1: mov    DWORD PTR [ebp-0x8],eax
019ae4: push   0x0
019ae6: push   0x1
019ae8: mov    eax,DWORD PTR [ebp-0x8]
019aeb: push   eax
019aec: mov    eax,DWORD PTR [ebp-0x4]
019aef: push   eax
019af0: mov    eax,DWORD PTR [ebp+0x8]
019af3: push   eax
019af4: call   0x16b98
019af9: add    esp,0x14
019afc: leave
019afd: ret
```

```c
/* 0x19a24 */
void MoveCharacterStraight(int cchar, int x, int y) {
  if (!is_valid_character(cchar)) quit("!MoveCharacterStraight: invalid character specified");
  if (game.chars[cchar].room /* +0x0c */ != displayed_room /*0xc0290*/)
    quit("!MoveCharacterStraight: specified character not in current room");
  int x1 = x, y1 = y;
  move_speed_global /*0xf8c14*/ = walking_speed;          /* 0xaf210 */
  if (!can_see_from(game.chars[cchar].x, game.chars[cchar].y, x, y) /* 0x3f854 */) {
    x1 = *(int *)0xf8c18;       /* "straight line" endpoint set by the pathfinder */
    y1 = *(int *)0xf8c1c;
  }
  walk_character(cchar, x1, y1, 1, 0);
}
```

### 3.4.38 `MoveObjectDirect` @0x19b20

- export index: **79**
- implementation address: **0x19b20**
- disassembly: 15 instructions (annotated)

```asm
019b20: push   ebp
019b21: mov    ebp,esp
019b23: push   0x1
019b25: mov    eax,DWORD PTR [ebp+0x14]
019b28: push   eax
019b29: mov    eax,DWORD PTR [ebp+0x10]
019b2c: push   eax
019b2d: mov    eax,DWORD PTR [ebp+0xc]
019b30: push   eax
019b31: mov    eax,DWORD PTR [ebp+0x8]
019b34: push   eax
019b35: call   0x16a4c
019b3a: add    esp,0x14
019b3d: leave
019b3e: ret
```

```c
/* 0x19b20 */
void MoveObjectDirect(int object, int x, int y, int blocking) {
  move_object(object, x, y, blocking, 1);        /* 0x16a4c(object, x, y, arg4, 1) */
}
```

### 3.4.39 `MoveOverlay` @0x11920

- export index: **80**
- implementation address: **0x11920**
- disassembly: 38 instructions (annotated)

```asm
011920: push   ebp
011921: mov    ebp,esp
011923: sub    esp,0x4
011926: mov    eax,DWORD PTR [ebp+0xc]
011929: imul   eax,DWORD PTR ds:0xaf204
011930: mov    DWORD PTR [ebp+0xc],eax
011933: mov    eax,DWORD PTR [ebp+0x10]
011936: imul   eax,DWORD PTR ds:0xaf208
01193d: mov    DWORD PTR [ebp+0x10],eax
011940: mov    eax,DWORD PTR [ebp+0x8]
011943: push   eax
011944: call   0x7828
011949: add    esp,0x4
01194c: mov    eax,eax
01194e: mov    DWORD PTR [ebp-0x4],eax
011951: cmp    DWORD PTR [ebp-0x4],0x0
011955: jge    0x11964
011957: push   0x118f5   ; "!MoveOverlay: invalid overlay ID specified"
01195c: call   0xfb30   ; quit
011961: add    esp,0x4
011964: mov    edx,DWORD PTR [ebp-0x4]
011967: mov    eax,edx
011969: shl    eax,0x2
01196c: add    eax,edx
01196e: lea    edx,[eax*4+0x0]
011975: mov    eax,0xe5690
01197a: mov    ecx,DWORD PTR [ebp+0xc]
01197d: mov    DWORD PTR [edx+eax*1+0x8],ecx
011981: mov    edx,DWORD PTR [ebp-0x4]
011984: mov    eax,edx
011986: shl    eax,0x2
011989: add    eax,edx
01198b: lea    edx,[eax*4+0x0]
011992: mov    eax,0xe5690
011997: mov    ecx,DWORD PTR [ebp+0x10]
01199a: mov    DWORD PTR [edx+eax*1+0xc],ecx
01199e: leave
01199f: ret
```

```c
/* 0x11920 */
void MoveOverlay(int id, int x, int y) {
  x *= scalex;
  y *= scaley;
  int idx = find_overlay_of_type(id);            /* 0x7828 */
  if (idx < 0) quit("!MoveOverlay: invalid overlay ID specified");
  screenover[idx].x /* +0x08 */ = x;
  screenover[idx].y /* +0x0c */ = y;
}
```

### 3.4.40 `PauseGame` @0x184ec

- export index: **85**
- implementation address: **0x184ec**
- disassembly: 5 instructions (annotated)

```asm
0184ec: push   ebp
0184ed: mov    ebp,esp
0184ef: inc    DWORD PTR ds:0xbff58
0184f5: leave
0184f6: ret
```

```c
/* 0x184ec */
void PauseGame(void) { pause_count /*0xbff58*/++; }      /* IsGamePaused (0x184d0) tests it */
```

### 3.4.41 `ReleaseViewport` @0x1a658

- export index: **94**
- implementation address: **0x1a658**
- disassembly: 5 instructions (annotated)

```asm
01a658: push   ebp
01a659: mov    ebp,esp
01a65b: mov    WORD PTR ds:0xc56fe,0x0
01a664: leave
01a665: ret
```

```c
/* 0x1a658 */
void ReleaseViewport(void) { play.offsets_locked = 0; }   /* play+0x452 (short) */
```

### 3.4.42 `RemoveOverlay` @0x11630

- export index: **95**
- implementation address: **0x11630**
- disassembly: 18 instructions (annotated)

```asm
011630: push   ebp
011631: mov    ebp,esp
011633: mov    eax,DWORD PTR [ebp+0x8]
011636: push   eax
011637: call   0x7828
01163c: add    esp,0x4
01163f: mov    eax,eax
011641: test   eax,eax
011643: jge    0x11652
011645: push   0x11606   ; "!RemoveOverlay: invalid overlay id passed"
01164a: call   0xfb30   ; quit
01164f: add    esp,0x4
011652: mov    eax,DWORD PTR [ebp+0x8]
011655: push   eax
011656: call   0x76b8
01165b: add    esp,0x4
01165e: leave
01165f: ret
```

```c
/* 0x11630 */
void RemoveOverlay(int id) {
  if (find_overlay_of_type(id) /*0x7828*/ < 0) quit("!RemoveOverlay: invalid overlay id passed");
  remove_screen_overlay(id);                     /* 0x76b8 */
}
```

### 3.4.43 `RemoveWalkableArea` @0x173c8

- export index: **96**
- implementation address: **0x173c8**
- disassembly: 20 instructions (annotated)

```asm
0173c8: push   ebp
0173c9: mov    ebp,esp
0173cb: cmp    DWORD PTR [ebp+0x8],0x0
0173cf: setle  dl
0173d2: movzx  eax,dl
0173d5: cmp    DWORD PTR [ebp+0x8],0xf
0173d9: setg   cl
0173dc: movzx  edx,cl
0173df: or     al,dl
0173e1: test   al,al
0173e3: je     0x173f2
0173e5: push   0x1738d   ; "!RemoveWalkableArea: invalid area number specified (1-15)."
0173ea: call   0xfb30   ; quit
0173ef: add    esp,0x4
0173f2: mov    eax,DWORD PTR [ebp+0x8]
0173f5: mov    edx,0xc52ac
0173fa: mov    BYTE PTR [eax+edx*1+0x440],0x0
017402: call   0x8060
017407: leave
017408: ret
```

```c
/* 0x173c8 */
void RemoveWalkableArea(int area) {
  if ((area <= 0) || (area > 0xf)) quit("!RemoveWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[area] = 0;              /* play+0x440 */
  helper_0x8060();                               /* recalculation hook (see UNRESOLVED) */
}
```

### 3.4.44 `ResetRoom` @0x18d00

- export index: **97**
- implementation address: **0x18d00**
- disassembly: 98 instructions (annotated)

```asm
018d00: push   ebp
018d01: mov    ebp,esp
018d03: mov    eax,DWORD PTR [ebp+0x8]
018d06: cmp    DWORD PTR ds:0xc0290,eax
018d0c: jne    0x18d1b
018d0e: push   0x18cb9   ; "!ResetRoom: cannot reset current room"
018d13: call   0xfb30   ; quit
018d18: add    esp,0x4
018d1b: mov    eax,DWORD PTR [ebp+0x8]
018d1e: shr    eax,0x1f
018d21: cmp    DWORD PTR [ebp+0x8],0x12b
018d28: setg   cl
018d2b: movzx  edx,cl
018d2e: or     al,dl
018d30: test   al,al
018d32: je     0x18d41
018d34: push   0x18cdf   ; "!ResetRoom: invalid room number"
018d39: call   0xfb30   ; quit
018d3e: add    esp,0x4
018d41: mov    eax,DWORD PTR [ebp+0x8]
018d44: mov    ecx,eax
018d46: shl    ecx,0x2
018d49: add    ecx,eax
018d4b: lea    edx,[ecx*8+0x0]
018d52: sub    edx,eax
018d54: shl    edx,0x3
018d57: add    edx,eax
018d59: mov    eax,edx
018d5b: shl    eax,0x4
018d5e: mov    edx,DWORD PTR ds:0xc52a8
018d64: cmp    DWORD PTR [edx+eax*1],0x0
018d68: je     0x18e2a
018d6e: mov    eax,DWORD PTR [ebp+0x8]
018d71: mov    ecx,eax
018d73: shl    ecx,0x2
018d76: add    ecx,eax
018d78: lea    edx,[ecx*8+0x0]
018d7f: sub    edx,eax
018d81: shl    edx,0x3
018d84: add    edx,eax
018d86: mov    eax,edx
018d88: shl    eax,0x4
018d8b: mov    edx,DWORD PTR ds:0xc52a8
018d91: cmp    DWORD PTR [edx+eax*1+0x16c],0x0
018d99: je     0x18dce
018d9b: mov    eax,DWORD PTR [ebp+0x8]
018d9e: mov    ecx,eax
018da0: shl    ecx,0x2
018da3: add    ecx,eax
018da5: lea    edx,[ecx*8+0x0]
018dac: sub    edx,eax
018dae: shl    edx,0x3
018db1: add    edx,eax
018db3: mov    eax,edx
018db5: shl    eax,0x4
018db8: mov    edx,DWORD PTR ds:0xc52a8
018dbe: mov    eax,DWORD PTR [edx+eax*1+0x16c]
018dc5: push   eax
018dc6: call   0x94af0
018dcb: add    esp,0x4
018dce: mov    eax,DWORD PTR [ebp+0x8]
018dd1: mov    ecx,eax
018dd3: shl    ecx,0x2
018dd6: add    ecx,eax
018dd8: lea    edx,[ecx*8+0x0]
018ddf: sub    edx,eax
018de1: shl    edx,0x3
018de4: add    edx,eax
018de6: mov    eax,edx
018de8: shl    eax,0x4
018deb: mov    edx,DWORD PTR ds:0xc52a8
018df1: mov    DWORD PTR [edx+eax*1+0x16c],0x0
018dfc: mov    eax,DWORD PTR [ebp+0x8]
018dff: mov    ecx,eax
018e01: shl    ecx,0x2
018e04: add    ecx,eax
018e06: lea    edx,[ecx*8+0x0]
018e0d: sub    edx,eax
018e0f: shl    edx,0x3
018e12: add    edx,eax
018e14: mov    eax,edx
018e16: shl    eax,0x4
018e19: mov    edx,DWORD PTR ds:0xc52a8
018e1f: mov    DWORD PTR [edx+eax*1+0x168],0x0
018e2a: mov    eax,DWORD PTR [ebp+0x8]
018e2d: mov    ecx,eax
018e2f: shl    ecx,0x2
018e32: add    ecx,eax
018e34: lea    edx,[ecx*8+0x0]
018e3b: sub    edx,eax
018e3d: shl    edx,0x3
018e40: add    edx,eax
018e42: mov    eax,edx
018e44: shl    eax,0x4
018e47: mov    edx,DWORD PTR ds:0xc52a8
018e4d: mov    DWORD PTR [edx+eax*1],0x0
018e54: leave
018e55: ret
```

```c
/* 0x18d00 */
void ResetRoom(int roomnum) {
  if (roomnum == displayed_room) quit("!ResetRoom: cannot reset current room");
  if ((roomnum < 0) || (roomnum > 0x12b /*299*/)) quit("!ResetRoom: invalid room number");
  RoomStatus *rs = &roomstats[roomnum];          /* roomstats 0xc52a8, stride 0x1390 */
  if (rs->beenhere /* +0x000 */ != 0) {
    if (rs->tsdata /* +0x16c */ != NULL) free(rs->tsdata);       /* 0x94af0 */
    rs->tsdata = NULL;
    rs->tsdatasize /* +0x168 */ = 0;
  }
  rs->beenhere = 0;
}
```

### 3.4.45 `RestoreGameSlot` @0x6e7c

- export index: **100**
- implementation address: **0x6e7c**
- disassembly: 16 instructions (annotated)

```asm
006e7c: push   ebp
006e7d: mov    ebp,esp
006e7f: cmp    DWORD PTR ds:0xc0328,0x0
006e86: je     0x6e98   ; "j"
006e88: mov    eax,ds:0xc0240
006e8d: mov    edx,DWORD PTR [ebp+0x8]
006e90: mov    DWORD PTR [eax+0xc],edx
006e93: jmp    0x6ea6
006e95: lea    esi,[esi+0x0]
006e98: push   0x0
006e9a: mov    eax,DWORD PTR [ebp+0x8]
006e9d: push   eax
006e9e: call   0x1cb60
006ea3: add    esp,0x8
006ea6: leave
006ea7: ret
```

```c
/* 0x6e7c */
void RestoreGameSlot(int slot) {
  if (inside_script)                       /* *(int*)0xc0328 */
    *(int *)(curscript /*0xc0240*/ + 0x0c) = slot;    /* defer until the script ends */
  else
    restore_game(0, slot);                 /* 0x1cb60(0, slot) */
}
```

### 3.4.46 `RestoreWalkableArea` @0x17448

- export index: **101**
- implementation address: **0x17448**
- disassembly: 20 instructions (annotated)

```asm
017448: push   ebp
017449: mov    ebp,esp
01744b: cmp    DWORD PTR [ebp+0x8],0x0
01744f: setle  dl
017452: movzx  eax,dl
017455: cmp    DWORD PTR [ebp+0x8],0xf
017459: setg   cl
01745c: movzx  edx,cl
01745f: or     al,dl
017461: test   al,al
017463: je     0x17472
017465: push   0x17409   ; "!RestoreWalkableArea: invalid area number specified (1-15)."
01746a: call   0xfb30   ; quit
01746f: add    esp,0x4
017472: mov    eax,DWORD PTR [ebp+0x8]
017475: mov    edx,0xc52ac
01747a: mov    BYTE PTR [eax+edx*1+0x440],0x1
017482: call   0x8060
017487: leave
017488: ret
```

```c
/* 0x17448 */
void RestoreWalkableArea(int area) {
  if ((area <= 0) || (area > 0xf)) quit("!RestoreWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[area] = 1;              /* play+0x440 */
  helper_0x8060();
}
```

### 3.4.47 `SaveGameSlot` @0x1c454

- export index: **104**
- implementation address: **0x1c454**
- disassembly: 459 instructions (annotated)

```asm
01c454: push   ebp
01c455: mov    ebp,esp
01c457: sub    esp,0x28
01c45a: push   ebx
01c45b: mov    eax,DWORD PTR [ebp+0x8]
01c45e: push   eax
01c45f: mov    eax,ds:0xc03b0
01c464: push   eax
01c465: lea    eax,[ebp-0x14]
01c468: push   eax
01c469: call   0x94fb8
01c46e: add    esp,0xc
01c471: push   0x1c62   ; "wb"
01c476: lea    eax,[ebp-0x14]
01c479: push   eax
01c47a: call   0x94cbc
01c47f: add    esp,0x8
01c482: mov    eax,eax
01c484: mov    DWORD PTR [ebp-0x20],eax
01c487: mov    eax,DWORD PTR [ebp-0x20]
01c48a: push   eax
01c48b: push   0x1
01c48d: mov    eax,ds:0xc03b8   ; " "
01c492: push   eax
01c493: mov    eax,ds:0xc03b4
01c498: push   eax
01c499: call   0x94754
01c49e: add    esp,0x10
01c4a1: mov    eax,DWORD PTR [ebp-0x20]
01c4a4: push   eax
01c4a5: mov    eax,DWORD PTR [ebp+0xc]
01c4a8: push   eax
01c4a9: call   0x2fec
01c4ae: add    esp,0x8
01c4b1: mov    eax,DWORD PTR [ebp-0x20]
01c4b4: push   eax
01c4b5: push   0x7
01c4b7: call   0x94edc
01c4bc: add    esp,0x8
01c4bf: mov    eax,DWORD PTR [ebp-0x20]
01c4c2: push   eax
01c4c3: push   0x1
01c4c5: push   0x8
01c4c7: push   0x1c44a   ; "2.20.154"
01c4cc: call   0x94754
01c4d1: add    esp,0x10
01c4d4: mov    eax,DWORD PTR [ebp-0x20]
01c4d7: push   eax
01c4d8: mov    eax,ds:0xc529c
01c4dd: push   eax
01c4de: call   0x94edc
01c4e3: add    esp,0x8
01c4e6: mov    eax,DWORD PTR [ebp-0x20]
01c4e9: push   eax
01c4ea: mov    eax,ds:0xc031c   ; "("
01c4ef: push   eax
01c4f0: call   0x94edc
01c4f5: add    esp,0x8
01c4f8: mov    eax,DWORD PTR [ebp-0x20]
01c4fb: push   eax
01c4fc: mov    eax,ds:0xc5b1c
01c501: push   eax
01c502: call   0x94edc
01c507: add    esp,0x8
01c50a: mov    eax,DWORD PTR [ebp-0x20]
01c50d: push   eax
01c50e: mov    eax,ds:0xc5b20
01c513: push   eax
01c514: call   0x94edc
01c519: add    esp,0x8
01c51c: mov    eax,DWORD PTR [ebp-0x20]
01c51f: push   eax
01c520: mov    eax,ds:0xbff60
01c525: push   eax
01c526: call   0x94edc
01c52b: add    esp,0x8
01c52e: mov    eax,DWORD PTR [ebp-0x20]
01c531: push   eax
01c532: mov    eax,ds:0xbff64
01c537: push   eax
01c538: call   0x94edc
01c53d: add    esp,0x8
01c540: mov    eax,DWORD PTR [ebp-0x20]
01c543: push   eax
01c544: mov    eax,ds:0xbff6c
01c549: push   eax
01c54a: call   0x94edc
01c54f: add    esp,0x8
01c552: mov    eax,ds:0xbff80
01c557: mov    edx,DWORD PTR [eax+0x8]
01c55a: mov    DWORD PTR [ebp-0x24],edx
01c55d: mov    eax,DWORD PTR [ebp-0x20]
01c560: push   eax
01c561: mov    eax,DWORD PTR [ebp-0x24]
01c564: push   eax
01c565: call   0x94edc
01c56a: add    esp,0x8
01c56d: mov    eax,DWORD PTR [ebp-0x20]
01c570: push   eax
01c571: push   0x1
01c573: mov    eax,DWORD PTR [ebp-0x24]
01c576: push   eax
01c577: mov    eax,ds:0xbff80
01c57c: mov    edx,DWORD PTR [eax+0x4]
01c57f: push   edx
01c580: call   0x94754
01c585: add    esp,0x10
01c588: cmp    DWORD PTR ds:0xbff84,0x0
01c58f: je     0x1c619
01c595: mov    eax,ds:0xbff74
01c59a: mov    edx,DWORD PTR ds:0xbff84
01c5a0: mov    ecx,DWORD PTR [edx+0x8]
01c5a3: mov    DWORD PTR [eax+0x168],ecx
01c5a9: mov    eax,ds:0xbff74
01c5ae: cmp    DWORD PTR [eax+0x16c],0x0
01c5b5: je     0x1c5cb
01c5b7: mov    eax,ds:0xbff74
01c5bc: mov    edx,DWORD PTR [eax+0x16c]
01c5c2: push   edx
01c5c3: call   0x94af0
01c5c8: add    esp,0x4
01c5cb: mov    eax,ds:0xbff74
01c5d0: mov    edx,DWORD PTR [eax+0x168]
01c5d6: add    edx,0xa
01c5d9: push   edx
01c5da: call   0x949ac
01c5df: add    esp,0x4
01c5e2: mov    eax,eax
01c5e4: mov    edx,DWORD PTR ds:0xbff74
01c5ea: mov    DWORD PTR [edx+0x16c],eax
01c5f0: mov    eax,ds:0xbff74
01c5f5: mov    edx,DWORD PTR [eax+0x168]
01c5fb: push   edx
01c5fc: mov    eax,ds:0xbff84
01c601: mov    edx,DWORD PTR [eax+0x4]
01c604: push   edx
01c605: mov    eax,ds:0xbff74
01c60a: mov    edx,DWORD PTR [eax+0x16c]
01c610: push   edx
01c611: call   0x94f1c
01c616: add    esp,0xc
01c619: call   0x1c3d8
01c61e: mov    eax,eax
01c620: lea    ebx,[eax+0x1]
01c623: mov    DWORD PTR [ebp-0x28],ebx
01c626: cmp    DWORD PTR [ebp-0x28],0x0
01c62a: jge    0x1c633
01c62c: mov    DWORD PTR [ebp-0x28],0x0
01c633: mov    eax,DWORD PTR [ebp-0x20]
01c636: push   eax
01c637: mov    eax,DWORD PTR [ebp-0x28]
01c63a: push   eax
01c63b: call   0x94edc
01c640: add    esp,0x8
01c643: mov    eax,DWORD PTR [ebp-0x20]
01c646: push   eax
01c647: mov    eax,DWORD PTR [ebp-0x28]
01c64a: push   eax
01c64b: push   0x1390
01c650: mov    eax,ds:0xc52a8
01c655: push   eax
01c656: call   0x94754
01c65b: add    esp,0x10
01c65e: mov    DWORD PTR [ebp-0x18],0x0
01c665: mov    eax,DWORD PTR [ebp-0x18]
01c668: cmp    DWORD PTR [ebp-0x28],eax
01c66b: jg     0x1c674
01c66d: jmp    0x1c710
01c672: mov    esi,esi
01c674: mov    eax,DWORD PTR [ebp-0x18]
01c677: mov    ecx,eax
01c679: shl    ecx,0x2
01c67c: add    ecx,eax
01c67e: lea    edx,[ecx*8+0x0]
01c685: sub    edx,eax
01c687: shl    edx,0x3
01c68a: add    edx,eax
01c68c: mov    eax,edx
01c68e: shl    eax,0x4
01c691: mov    edx,DWORD PTR ds:0xc52a8
01c697: cmp    DWORD PTR [edx+eax*1+0x168],0x0
01c69f: jle    0x1c705
01c6a1: mov    eax,DWORD PTR [ebp-0x20]
01c6a4: push   eax
01c6a5: push   0x1
01c6a7: mov    eax,DWORD PTR [ebp-0x18]
01c6aa: mov    ecx,eax
01c6ac: shl    ecx,0x2
01c6af: add    ecx,eax
01c6b1: lea    edx,[ecx*8+0x0]
01c6b8: sub    edx,eax
01c6ba: shl    edx,0x3
01c6bd: add    edx,eax
01c6bf: mov    eax,edx
01c6c1: shl    eax,0x4
01c6c4: mov    edx,DWORD PTR ds:0xc52a8
01c6ca: mov    eax,DWORD PTR [edx+eax*1+0x168]
01c6d1: push   eax
01c6d2: mov    eax,DWORD PTR [ebp-0x18]
01c6d5: mov    ecx,eax
01c6d7: shl    ecx,0x2
01c6da: add    ecx,eax
01c6dc: lea    edx,[ecx*8+0x0]
01c6e3: sub    edx,eax
01c6e5: shl    edx,0x3
01c6e8: add    edx,eax
01c6ea: mov    eax,edx
01c6ec: shl    eax,0x4
01c6ef: mov    edx,DWORD PTR ds:0xc52a8
01c6f5: mov    eax,DWORD PTR [edx+eax*1+0x16c]
01c6fc: push   eax
01c6fd: call   0x94754
01c702: add    esp,0x10
01c705: inc    DWORD PTR [ebp-0x18]
01c708: jmp    0x1c665
01c70d: lea    esi,[esi+0x0]
01c710: mov    eax,DWORD PTR [ebp-0x20]
01c713: push   eax
01c714: push   0x1
01c716: push   0x468
01c71b: push   0xc52ac
01c720: call   0x94754
01c725: add    esp,0x10
01c728: mov    eax,DWORD PTR [ebp-0x20]
01c72b: push   eax
01c72c: push   0x3c
01c72e: push   0x110
01c733: push   0xdf78c
01c738: call   0x94754
01c73d: add    esp,0x10
01c740: mov    eax,DWORD PTR [ebp-0x20]
01c743: push   eax
01c744: push   0x1
01c746: push   0xbf84
01c74b: push   0xb2c28
01c750: call   0x94754
01c755: add    esp,0x10
01c758: mov    eax,DWORD PTR [ebp-0x20]
01c75b: push   eax
01c75c: mov    eax,ds:0xb5260
01c761: push   eax
01c762: push   0x140
01c767: mov    eax,ds:0xb5264
01c76c: push   eax
01c76d: call   0x94754
01c772: add    esp,0x10
01c775: mov    eax,DWORD PTR [ebp-0x20]
01c778: push   eax
01c779: mov    eax,ds:0xc0290
01c77e: push   eax
01c77f: call   0x94edc
01c784: add    esp,0x8
01c787: mov    eax,DWORD PTR [ebp-0x20]
01c78a: push   eax
01c78b: push   0x100
01c790: push   0x4
01c792: push   0xc5714
01c797: call   0x94754
01c79c: add    esp,0x10
01c79f: mov    DWORD PTR [ebp-0x18],0x0
01c7a6: mov    eax,DWORD PTR [ebp-0x18]
01c7a9: cmp    DWORD PTR ds:0xbcbf4,eax
01c7af: jg     0x1c7b4
01c7b1: jmp    0x1c7f0
01c7b3: nop
01c7b4: mov    eax,DWORD PTR [ebp-0x20]
01c7b7: push   eax
01c7b8: push   0xf
01c7ba: push   0x4
01c7bc: mov    eax,DWORD PTR [ebp-0x18]
01c7bf: mov    edx,eax
01c7c1: shl    edx,0x3
01c7c4: add    edx,eax
01c7c6: mov    ecx,edx
01c7c8: shl    ecx,0x5
01c7cb: add    ecx,eax
01c7cd: lea    eax,[ecx*4+0x0]
01c7d4: mov    edx,eax
01c7d6: add    edx,DWORD PTR ds:0xe374c
01c7dc: lea    eax,[edx+0x41c]
01c7e2: push   eax
01c7e3: call   0x94754
01c7e8: add    esp,0x10
01c7eb: inc    DWORD PTR [ebp-0x18]
01c7ee: jmp    0x1c7a6
01c7f0: mov    eax,DWORD PTR [ebp-0x20]
01c7f3: push   eax
01c7f4: mov    eax,ds:0xc0298
01c7f9: push   eax
01c7fa: call   0x94edc
01c7ff: add    esp,0x8
01c802: mov    eax,DWORD PTR [ebp-0x20]
01c805: push   eax
01c806: mov    eax,ds:0xc029c
01c80b: push   eax
01c80c: call   0x94edc
01c811: add    esp,0x8
01c814: mov    eax,DWORD PTR [ebp-0x20]
01c817: push   eax
01c818: mov    eax,ds:0xc02a0
01c81d: push   eax
01c81e: call   0x94edc
01c823: add    esp,0x8
01c826: mov    eax,DWORD PTR [ebp-0x20]
01c829: push   eax
01c82a: mov    eax,ds:0xbff58
01c82f: push   eax
01c830: call   0x94edc
01c835: add    esp,0x8
01c838: mov    eax,DWORD PTR [ebp-0x20]
01c83b: push   eax
01c83c: mov    eax,ds:0x131158
01c841: push   eax
01c842: call   0x94edc
01c847: add    esp,0x8
01c84a: push   0xb2c28
01c84f: mov    eax,ds:0xbff78
01c854: push   eax
01c855: mov    eax,DWORD PTR [ebp-0x20]
01c858: push   eax
01c859: call   0x683c
01c85e: add    esp,0xc
01c861: mov    eax,DWORD PTR [ebp-0x20]
01c864: push   eax
01c865: mov    eax,ds:0xc0288
01c86a: push   eax
01c86b: call   0x94edc
01c870: add    esp,0x8
01c873: mov    eax,DWORD PTR [ebp-0x20]
01c876: push   eax
01c877: mov    eax,ds:0xc0288
01c87c: push   eax
01c87d: push   0x14
01c87f: push   0xe5690
01c884: call   0x94754
01c889: add    esp,0x10
01c88c: mov    DWORD PTR [ebp-0x18],0x0
01c893: mov    eax,DWORD PTR [ebp-0x18]
01c896: cmp    DWORD PTR ds:0xc0288,eax
01c89c: jg     0x1c8a4
01c89e: jmp    0x1ca08
01c8a3: nop
01c8a4: mov    edx,DWORD PTR [ebp-0x18]
01c8a7: mov    eax,edx
01c8a9: shl    eax,0x2
01c8ac: add    eax,edx
01c8ae: lea    edx,[eax*4+0x0]
01c8b5: mov    eax,0xe5690
01c8ba: cmp    DWORD PTR [edx+eax*1],0x0
01c8be: je     0x1ca00
01c8c4: mov    eax,DWORD PTR [ebp-0x20]
01c8c7: push   eax
01c8c8: mov    edx,DWORD PTR [ebp-0x18]
01c8cb: mov    eax,edx
01c8cd: shl    eax,0x2
01c8d0: add    eax,edx
01c8d2: lea    edx,[eax*4+0x0]
01c8d9: mov    eax,0xe5690
01c8de: mov    edx,DWORD PTR [edx+eax*1]
01c8e1: mov    eax,DWORD PTR [edx]
01c8e3: push   eax
01c8e4: call   0x94edc
01c8e9: add    esp,0x8
01c8ec: mov    eax,DWORD PTR [ebp-0x20]
01c8ef: push   eax
01c8f0: mov    edx,DWORD PTR [ebp-0x18]
01c8f3: mov    eax,edx
01c8f5: shl    eax,0x2
01c8f8: add    eax,edx
01c8fa: lea    edx,[eax*4+0x0]
01c901: mov    eax,0xe5690
01c906: mov    edx,DWORD PTR [edx+eax*1]
01c909: mov    eax,DWORD PTR [edx+0x4]
01c90c: push   eax
01c90d: call   0x94edc
01c912: add    esp,0x8
01c915: mov    eax,DWORD PTR [ebp-0x20]
01c918: push   eax
01c919: mov    edx,DWORD PTR [ebp-0x18]
01c91c: mov    eax,edx
01c91e: shl    eax,0x2
01c921: add    eax,edx
01c923: lea    edx,[eax*4+0x0]
01c92a: mov    eax,0xe5690
01c92f: mov    edx,DWORD PTR [edx+eax*1]
01c932: push   edx
01c933: call   0x254ac
01c938: add    esp,0x4
01c93b: mov    eax,eax
01c93d: push   eax
01c93e: call   0x94edc
01c943: add    esp,0x8
01c946: mov    DWORD PTR [ebp-0x1c],0x0
01c94d: mov    edx,DWORD PTR [ebp-0x18]
01c950: mov    eax,edx
01c952: shl    eax,0x2
01c955: add    eax,edx
01c957: lea    edx,[eax*4+0x0]
01c95e: mov    eax,0xe5690
01c963: mov    edx,DWORD PTR [edx+eax*1]
01c966: mov    eax,DWORD PTR [ebp-0x1c]
01c969: cmp    DWORD PTR [edx+0x4],eax
01c96c: jg     0x1c974
01c96e: jmp    0x1ca00
01c973: nop
01c974: mov    eax,DWORD PTR [ebp-0x20]
01c977: push   eax
01c978: mov    edx,DWORD PTR [ebp-0x18]
01c97b: mov    eax,edx
01c97d: shl    eax,0x2
01c980: add    eax,edx
01c982: lea    edx,[eax*4+0x0]
01c989: mov    eax,0xe5690
01c98e: mov    edx,DWORD PTR [edx+eax*1]
01c991: push   edx
01c992: call   0x254ac
01c997: add    esp,0x4
01c99a: mov    edx,eax
01c99c: mov    eax,edx
01c99e: test   eax,eax
01c9a0: jge    0x1c9a5
01c9a2: add    eax,0x7
01c9a5: sar    eax,0x3
01c9a8: push   eax
01c9a9: mov    edx,DWORD PTR [ebp-0x18]
01c9ac: mov    eax,edx
01c9ae: shl    eax,0x2
01c9b1: add    eax,edx
01c9b3: lea    edx,[eax*4+0x0]
01c9ba: mov    eax,0xe5690
01c9bf: mov    edx,DWORD PTR [edx+eax*1]
01c9c2: mov    eax,DWORD PTR [edx]
01c9c4: push   eax
01c9c5: mov    edx,DWORD PTR [ebp-0x18]
01c9c8: mov    eax,edx
01c9ca: shl    eax,0x2
01c9cd: add    eax,edx
01c9cf: lea    edx,[eax*4+0x0]
01c9d6: mov    ecx,0xe5690
01c9db: mov    eax,DWORD PTR [edx+ecx*1]
01c9de: mov    edx,DWORD PTR [ebp-0x1c]
01c9e1: mov    ecx,edx
01c9e3: lea    edx,[ecx*4+0x0]
01c9ea: mov    eax,DWORD PTR [edx+eax*1+0x40]
01c9ee: push   eax
01c9ef: call   0x94754
01c9f4: add    esp,0x10
01c9f7: inc    DWORD PTR [ebp-0x1c]
01c9fa: jmp    0x1c94d
01c9ff: nop
01ca00: inc    DWORD PTR [ebp-0x18]
01ca03: jmp    0x1c893
01ca08: mov    eax,DWORD PTR [ebp-0x20]
01ca0b: push   eax
01ca0c: call   0x945a8
01ca11: add    esp,0x4
01ca14: mov    ebx,DWORD PTR [ebp-0x2c]
01ca17: leave
01ca18: ret
```

```c
/* 0x1c454 -- full save writer (the script export wrapper; 459 instructions) */
void SaveGameSlot(int slot, char *descript) {
  char nametouse[20];
  sprintf(nametouse, "agssave.%03d", slot);      /* template at 0xc03b0 */
  FILE *f = fopen(nametouse, "wb");              /* 0x94cbc */
  fwrite(sgsig /*0xc03b4*/, sgsiglen /*0xc03b8 = 32*/, 1, f);      /* 0x94754 */
  fputstring(descript, f);                       /* 0x2fec */
  putw(7, f);                                    /* SGVERSION, 0x94edc */
  fwrite("2.20.154", 8, 1, f);                   /* string at 0x1c44a */
  putw(scrnheight /*0xc529c*/, f);
  putw(frames_per_second /*0xc031c*/, f);
  putw(0xc5b1c /*cursor state 1*/, f);
  putw(0xc5b20 /*cur_mode*/, f);
  putw(viewport_x /*0xbff60*/, f);
  putw(viewport_y /*0xbff64*/, f);
  putw(0xbff6c /*loopcounter?*/, f);
  int gdatasize = *(int *)(gameinst + 0x08);     /* global script data segment */
  putw(gdatasize, f);
  fwrite(*(void **)(gameinst + 0x04), gdatasize, 1, f);
  if (croom /*0xbff84*/ != NULL) {               /* sync the room script's data copy */
    croom->tsdatasize /*+0x168*/ = *(int *)(croom + 0x08)?? ;
    ...
  }
  int roomnum = find_highest_room_entered() /*0x1c3d8*/ + 1;
  putw(roomnum, f);
  fwrite(roomstats /*0xc52a8*/, 0x1390, roomnum, f);
  for (int i = 0; i < roomnum; i++)
    if (roomstats[i].tsdatasize /*+0x168*/ > 0)
      fwrite(roomstats[i].tsdata /*+0x16c*/, roomstats[i].tsdatasize, 1, f);

  fwrite(&play /*0xc52ac*/, 0x468, 1, f);        /* GameState */
  fwrite(mls /*0xdf78c*/, 0x110, 0x3c /*60 MoveLists*/, f);
  fwrite(&game /*0xb2c28*/, 0xbf84, 1, f);       /* GameStruct */
  fwrite(game.chars /*0xb5264*/, 0x140, game.numcharacters /*0xb5260*/, f);
  putw(displayed_room /*0xc0290*/, f);
  fwrite(palette /*0xc5714*/, 4, 0x100, f);
  for (int i = 0; i < numdialogs /*0xbcbf4*/; i++)
    fwrite(&dialog[i].optionflags /*0xe374c + i*0x484 + 0x41c*/, 4, 0xf, f);
  putw(0xc0298, f); putw(0xc029c, f); putw(0xc02a0, f);
  putw(pause_count /*0xbff58*/, f);
  putw(0x131158, f);
  save_room_data_segment(f, guis /*0xbff78*/, &game /*0xb2c28*/);   /* 0x683c(f, guis, game) */
  putw(numscreenover /*0xc0288*/, f);
  fwrite(screenover /*0xe5690*/, 0x14, numscreenover, f);
  for (int i = 0; i < numscreenover; i++) {
    if (screenover[i].bitmap /*+0x00*/) {
      putw(screenover[i].bitmap->w, f);
      putw(screenover[i].bitmap->h, f);
      putw(bitmap_color_depth(screenover[i].bitmap) /*0x254ac*/, f);
      int bytes_per_pixel = (bitmap_color_depth(screenover[i].bitmap) + 7) / 8;
      for (int y = 0; y < screenover[i].bitmap->h; y++)
        fwrite(screenover[i].bitmap->line[y], 1, screenover[i].bitmap->w * bytes_per_pixel, f);
    }
  }
  fclose(f);                                     /* 0x945a8 */
}
```

### 3.4.48 `SeekMODPattern` @0x17768

- export index: **106**
- implementation address: **0x17768**
- disassembly: 14 instructions (annotated)

```asm
017768: push   ebp
017769: mov    ebp,esp
01776b: cmp    DWORD PTR ds:0xbff48,0x0
017772: je     0x1778b
017774: call   0x890c0
017779: mov    eax,eax
01777b: test   eax,eax
01777d: je     0x1778b
01777f: mov    eax,DWORD PTR [ebp+0x8]
017782: push   eax
017783: call   0x89008
017788: add    esp,0x4
01778b: leave
01778c: ret
```

```c
/* 0x17768 */
void SeekMODPattern(int patnum) {
  if (*(int *)0xbff48 /*MOD music in use*/ && poll_mp3() /*0x890c0*/)
    mod_seek_pattern(patnum);                    /* 0x89008 */
}
```

### 3.4.49 `SetActiveInventory` @0xae30

- export index: **107**
- implementation address: **0xae30**
- disassembly: 48 instructions (annotated)

```asm
00ae30: push   ebp
00ae31: mov    ebp,esp
00ae33: cmp    DWORD PTR [ebp+0x8],0xffffffff
00ae37: jne    0xae60
00ae39: mov    eax,ds:0xcf770
00ae3e: mov    DWORD PTR [eax+0x34],0xffffffff
00ae45: call   0x19378   ; GetCursorMode
00ae4a: mov    eax,eax
00ae4c: cmp    eax,0x4
00ae4f: jne    0xae5b
00ae51: push   0x0
00ae53: call   0xa674   ; SetCursorMode
00ae58: add    esp,0x4
00ae5b: jmp    0xaece
00ae5d: lea    esi,[esi+0x0]
00ae60: cmp    DWORD PTR [ebp+0x8],0x0
00ae64: setle  dl
00ae67: movzx  eax,dl
00ae6a: cmp    DWORD PTR [ebp+0x8],0x64
00ae6e: setg   cl
00ae71: movzx  edx,cl
00ae74: or     al,dl
00ae76: test   al,al
00ae78: je     0xae87
00ae7a: push   0xadc3   ; "!SetActiveInventory: invalid inventory number"
00ae7f: call   0xfb30   ; quit
00ae84: add    esp,0x4
00ae87: mov    eax,ds:0xcf770
00ae8c: mov    edx,DWORD PTR [ebp+0x8]
00ae8f: mov    ecx,edx
00ae91: lea    edx,[ecx*2+0x0]
00ae98: cmp    WORD PTR [edx+eax*1+0x44],0x0
00ae9e: jg     0xaead
00aea0: push   0xadf1   ; "!SetActiveInventory: player doesn't have any of that inventory"
00aea5: call   0xfb30   ; quit
00aeaa: add    esp,0x4
00aead: mov    eax,DWORD PTR [ebp+0x8]
00aeb0: push   eax
00aeb1: call   0xa464
00aeb6: add    esp,0x4
00aeb9: mov    eax,ds:0xcf770
00aebe: mov    edx,DWORD PTR [ebp+0x8]
00aec1: mov    DWORD PTR [eax+0x34],edx
00aec4: push   0x4
00aec6: call   0xa674   ; SetCursorMode
00aecb: add    esp,0x4
00aece: leave
00aecf: ret
```

```c
/* 0xae30 */
void SetActiveInventory(int ninv) {
  if (ninv == -1) {
    playerchar->activeinv /* +0x34 */ = -1;
    if (GetCursorMode() /*0x19378*/ == 4) set_cursor_mode(0);
  } else {
    if ((ninv <= 0) || (ninv > 100)) quit("!SetActiveInventory: invalid inventory number");
    if (playerchar->inv[ninv] /* +0x44 short */ <= 0)
      quit("!SetActiveInventory: player doesn't have any of that inventory");
    update_inv_cursor(ninv);                     /* 0xa464 = set_inv_item_cursor */
    playerchar->activeinv = ninv;
    set_cursor_mode(4 /*MODE_USE*/);
  }
}
```

### 3.4.50 `SetButtonPic` @0x18994

- export index: **109**
- implementation address: **0x18994**
- disassembly: 128 instructions (annotated)

```asm
018994: push   ebp
018995: mov    ebp,esp
018997: sub    esp,0x4
01899a: push   ebx
01899b: mov    eax,DWORD PTR [ebp+0x8]
01899e: shr    eax,0x1f
0189a1: mov    edx,DWORD PTR [ebp+0x8]
0189a4: cmp    DWORD PTR ds:0xbd414,edx
0189aa: setle  cl
0189ad: movzx  edx,cl
0189b0: or     al,dl
0189b2: test   al,al
0189b4: je     0x189c3
0189b6: push   0x188f9   ; "!SetButtonPic: invalid GUI number"
0189bb: call   0xfb30   ; quit
0189c0: add    esp,0x4
0189c3: mov    eax,DWORD PTR [ebp+0xc]
0189c6: shr    eax,0x1f
0189c9: mov    edx,DWORD PTR [ebp+0x8]
0189cc: mov    ecx,edx
0189ce: add    ecx,ecx
0189d0: add    ecx,edx
0189d2: mov    ebx,ecx
0189d4: shl    ebx,0x5
0189d7: add    ebx,edx
0189d9: lea    edx,[ebx*4+0x0]
0189e0: mov    ecx,DWORD PTR ds:0xbff78
0189e6: mov    ebx,DWORD PTR [ebp+0xc]
0189e9: cmp    DWORD PTR [ecx+edx*1+0x3c],ebx
0189ed: setle  cl
0189f0: movzx  edx,cl
0189f3: or     al,dl
0189f5: test   al,al
0189f7: je     0x18a06
0189f9: push   0x1891b   ; "!SetButtonPic: invalid object number"
0189fe: call   0xfb30   ; quit
018a03: add    esp,0x4
018a06: mov    eax,DWORD PTR [ebp+0xc]
018a09: push   eax
018a0a: mov    eax,DWORD PTR [ebp+0x8]
018a0d: mov    edx,eax
018a0f: add    edx,edx
018a11: add    edx,eax
018a13: mov    ecx,edx
018a15: shl    ecx,0x5
018a18: add    ecx,eax
018a1a: lea    eax,[ecx*4+0x0]
018a21: mov    edx,eax
018a23: add    edx,DWORD PTR ds:0xbff78
018a29: push   edx
018a2a: call   0x248c0
018a2f: add    esp,0x8
018a32: mov    eax,eax
018a34: cmp    eax,0x1
018a37: je     0x18a46
018a39: push   0x18940   ; "!SetButtonPic: specified control is not a button"
018a3e: call   0xfb30   ; quit
018a43: add    esp,0x4
018a46: cmp    DWORD PTR [ebp+0x10],0x0
018a4a: setle  dl
018a4d: movzx  eax,dl
018a50: cmp    DWORD PTR [ebp+0x10],0x3
018a54: setg   cl
018a57: movzx  edx,cl
018a5a: or     al,dl
018a5c: test   al,al
018a5e: je     0x18a6d
018a60: push   0x18971   ; "!SetButtonPic: invalid pic type"
018a65: call   0xfb30   ; quit
018a6a: add    esp,0x4
018a6d: mov    eax,DWORD PTR [ebp+0x8]
018a70: mov    edx,eax
018a72: add    edx,edx
018a74: add    edx,eax
018a76: mov    ecx,edx
018a78: shl    ecx,0x5
018a7b: add    ecx,eax
018a7d: lea    eax,[ecx*4+0x0]
018a84: mov    edx,DWORD PTR ds:0xbff78
018a8a: mov    ecx,DWORD PTR [ebp+0xc]
018a8d: mov    ebx,ecx
018a8f: lea    ecx,[ebx*4+0x0]
018a96: add    eax,edx
018a98: mov    edx,DWORD PTR [ecx+eax*1+0x94]
018a9f: mov    DWORD PTR [ebp-0x4],edx
018aa2: cmp    DWORD PTR [ebp+0x10],0x1
018aa6: jne    0x18ad0
018aa8: mov    eax,DWORD PTR [ebp-0x4]
018aab: cmp    DWORD PTR [eax+0x68],0x0
018aaf: jne    0x18ac3
018ab1: mov    eax,DWORD PTR [ebp-0x4]
018ab4: cmp    DWORD PTR [eax+0x64],0x0
018ab8: jne    0x18ac3
018aba: mov    eax,DWORD PTR [ebp-0x4]
018abd: mov    edx,DWORD PTR [ebp+0x14]
018ac0: mov    DWORD PTR [eax+0x60],edx
018ac3: mov    eax,DWORD PTR [ebp-0x4]
018ac6: mov    edx,DWORD PTR [ebp+0x14]
018ac9: mov    DWORD PTR [eax+0x54],edx
018acc: jmp    0x18b17
018ace: mov    esi,esi
018ad0: cmp    DWORD PTR [ebp+0x10],0x2
018ad4: jne    0x18afc
018ad6: mov    eax,DWORD PTR [ebp-0x4]
018ad9: cmp    DWORD PTR [eax+0x68],0x0
018add: je     0x18af1
018adf: mov    eax,DWORD PTR [ebp-0x4]
018ae2: cmp    DWORD PTR [eax+0x64],0x0
018ae6: jne    0x18af1
018ae8: mov    eax,DWORD PTR [ebp-0x4]
018aeb: mov    edx,DWORD PTR [ebp+0x14]
018aee: mov    DWORD PTR [eax+0x60],edx
018af1: mov    eax,DWORD PTR [ebp-0x4]
018af4: mov    edx,DWORD PTR [ebp+0x14]
018af7: mov    DWORD PTR [eax+0x58],edx
018afa: jmp    0x18b17
018afc: mov    eax,DWORD PTR [ebp-0x4]
018aff: cmp    DWORD PTR [eax+0x64],0x0
018b03: je     0x18b0e
018b05: mov    eax,DWORD PTR [ebp-0x4]
018b08: mov    edx,DWORD PTR [ebp+0x14]
018b0b: mov    DWORD PTR [eax+0x60],edx
018b0e: mov    eax,DWORD PTR [ebp-0x4]
018b11: mov    edx,DWORD PTR [ebp+0x14]
018b14: mov    DWORD PTR [eax+0x5c],edx
018b17: mov    ebx,DWORD PTR [ebp-0x8]
018b1a: leave
018b1b: ret
```

```c
/* 0x18994 */
void SetButtonPic(int guin, int objn, int pictype, int newpic) {
  if ((guin < 0) || (guin >= numguis /*0xbd414*/)) quit("!SetButtonPic: invalid GUI number");
  if ((objn < 0) || (objn >= guis[guin].numControls /* +0x3c */))
    quit("!SetButtonPic: invalid object number");
  if (get_control_type(&guis[guin], objn) /*0x248c0*/ != 1 /*kButton*/)
    quit("!SetButtonPic: specified control is not a button");
  if ((pictype <= 0) || (pictype > 3)) quit("!SetButtonPic: invalid pic type");
  Control *but = guis[guin].controls[objn];      /* guis[guin] + 0x94 + objn*4 */
  if (pictype == 1) {
    if (*(int *)((char *)but + 0x68) == 0 && *(int *)((char *)but + 0x64) == 0)
      *(int *)((char *)but + 0x60) = newpic;      /* default pic, if none set */
    *(int *)((char *)but + 0x54) = newpic;
  } else if (pictype == 2) {
    if (*(int *)((char *)but + 0x68) != 0 && *(int *)((char *)but + 0x64) == 0)
      *(int *)((char *)but + 0x60) = newpic;
    *(int *)((char *)but + 0x58) = newpic;
  } else {
    if (*(int *)((char *)but + 0x64) != 0)
      *(int *)((char *)but + 0x60) = newpic;
    *(int *)((char *)but + 0x5c) = newpic;
  }
}
```

### 3.4.51 `SetCharacterClickable` @0x1a104

- export index: **110**
- implementation address: **0x1a104**
- disassembly: 55 instructions (annotated)

```asm
01a104: push   ebp
01a105: mov    ebp,esp
01a107: push   esi
01a108: push   ebx
01a109: mov    eax,DWORD PTR [ebp+0x8]
01a10c: push   eax
01a10d: call   0x2403c   ; is_valid_character
01a112: add    esp,0x4
01a115: mov    eax,eax
01a117: test   eax,eax
01a119: jne    0x1a128
01a11b: push   0x1a0cd   ; "!SetCharacterClickable: Invalid character specified"
01a120: call   0xfb30   ; quit
01a125: add    esp,0x4
01a128: mov    eax,DWORD PTR [ebp+0x8]
01a12b: mov    edx,eax
01a12d: shl    edx,0x2
01a130: add    edx,eax
01a132: mov    eax,edx
01a134: shl    eax,0x6
01a137: mov    edx,DWORD PTR ds:0xb5264
01a13d: mov    ebx,DWORD PTR [ebp+0x8]
01a140: mov    ecx,ebx
01a142: shl    ecx,0x2
01a145: add    ecx,ebx
01a147: mov    ebx,ecx
01a149: shl    ebx,0x6
01a14c: mov    ecx,DWORD PTR ds:0xb5264
01a152: mov    esi,DWORD PTR [ecx+ebx*1+0x20]
01a156: and    esi,0xfffffffb
01a159: mov    DWORD PTR [edx+eax*1+0x20],esi
01a15d: cmp    DWORD PTR [ebp+0xc],0x0
01a161: jne    0x1a198
01a163: mov    eax,DWORD PTR [ebp+0x8]
01a166: mov    edx,eax
01a168: shl    edx,0x2
01a16b: add    edx,eax
01a16d: mov    eax,edx
01a16f: shl    eax,0x6
01a172: mov    edx,DWORD PTR ds:0xb5264
01a178: mov    ebx,DWORD PTR [ebp+0x8]
01a17b: mov    ecx,ebx
01a17d: shl    ecx,0x2
01a180: add    ecx,ebx
01a182: mov    ebx,ecx
01a184: shl    ebx,0x6
01a187: mov    ecx,DWORD PTR ds:0xb5264
01a18d: mov    esi,DWORD PTR [ecx+ebx*1+0x20]
01a191: or     esi,0x4
01a194: mov    DWORD PTR [edx+eax*1+0x20],esi
01a198: lea    esp,[ebp-0x8]
01a19b: pop    ebx
01a19c: pop    esi
01a19d: leave
01a19e: ret
```

```c
/* 0x1a104 */
void SetCharacterClickable(int charid, int clickable) {
  if (!is_valid_character(charid)) quit("!SetCharacterClickable: Invalid character specified");
  CharacterInfo *chi = &game.chars[charid];
  chi->flags /* +0x20 */ &= ~0x4;                /* bit 2 = "no clickable" */
  if (!clickable) chi->flags |= 0x4;
}
```

### 3.4.52 `SetCharacterIdle` @0x17e98

- export index: **111**
- implementation address: **0x17e98**
- disassembly: 44 instructions (annotated)

```asm
017e98: push   ebp
017e99: mov    ebp,esp
017e9b: push   ebx
017e9c: mov    eax,DWORD PTR [ebp+0x8]
017e9f: push   eax
017ea0: call   0x2403c   ; is_valid_character
017ea5: add    esp,0x4
017ea8: mov    eax,eax
017eaa: test   eax,eax
017eac: jne    0x17ebb
017eae: push   0x17e69   ; "!SetCharacterIdle: Invalid character specified"
017eb3: call   0xfb30   ; quit
017eb8: add    esp,0x4
017ebb: mov    edx,DWORD PTR [ebp+0x8]
017ebe: mov    eax,edx
017ec0: shl    eax,0x2
017ec3: add    eax,edx
017ec5: mov    edx,eax
017ec7: shl    edx,0x6
017eca: mov    eax,ds:0xb5264
017ecf: mov    ebx,DWORD PTR [ebp+0xc]
017ed2: dec    ebx
017ed3: mov    DWORD PTR [eax+edx*1+0x28],ebx
017ed7: mov    edx,DWORD PTR [ebp+0x8]
017eda: mov    eax,edx
017edc: shl    eax,0x2
017edf: add    eax,edx
017ee1: mov    edx,eax
017ee3: shl    edx,0x6
017ee6: mov    eax,ds:0xb5264
017eeb: mov    ecx,DWORD PTR [ebp+0x10]
017eee: mov    WORD PTR [eax+edx*1+0x2c],cx
017ef3: mov    edx,DWORD PTR [ebp+0x8]
017ef6: mov    eax,edx
017ef8: shl    eax,0x2
017efb: add    eax,edx
017efd: mov    edx,eax
017eff: shl    edx,0x6
017f02: mov    eax,ds:0xb5264
017f07: mov    ecx,DWORD PTR [ebp+0x10]
017f0a: mov    WORD PTR [eax+edx*1+0x2e],cx
017f0f: mov    ebx,DWORD PTR [ebp-0x4]
017f12: leave
017f13: ret
```

```c
/* 0x17e98 */
void SetCharacterIdle(int charid, int idleview, int timeout) {
  if (!is_valid_character(charid)) quit("!SetCharacterIdle: Invalid character specified");
  CharacterInfo *chi = &game.chars[charid];
  chi->idleview /* +0x28 */ = idleview - 1;      /* script views are 1-based */
  *(short *)((char *)chi + 0x2c) /* idletime */ = (short)timeout;
  *(short *)((char *)chi + 0x2e) /* idleleft */ = (short)timeout;
}
```

### 3.4.53 `SetCharacterSpeed` @0x19bd8

- export index: **112**
- implementation address: **0x19bd8**
- disassembly: 47 instructions (annotated)

```asm
019bd8: push   ebp
019bd9: mov    ebp,esp
019bdb: mov    eax,DWORD PTR [ebp+0x8]
019bde: push   eax
019bdf: call   0x2403c   ; is_valid_character
019be4: add    esp,0x4
019be7: mov    eax,eax
019be9: test   eax,eax
019beb: jne    0x19bfa
019bed: push   0x19b52   ; "!SetCharacterSpeed: invalid character"
019bf2: call   0xfb30   ; quit
019bf7: add    esp,0x4
019bfa: cmp    DWORD PTR [ebp+0xc],0x0
019bfe: setle  dl
019c01: movzx  eax,dl
019c04: cmp    DWORD PTR [ebp+0xc],0x32
019c08: setg   cl
019c0b: movzx  edx,cl
019c0e: or     al,dl
019c10: test   al,al
019c12: je     0x19c21
019c14: push   0x19b78   ; "!SetCharacterSpeed: invalid speed value"
019c19: call   0xfb30   ; quit
019c1e: add    esp,0x4
019c21: mov    edx,DWORD PTR [ebp+0x8]
019c24: mov    eax,edx
019c26: shl    eax,0x2
019c29: add    eax,edx
019c2b: mov    edx,eax
019c2d: shl    edx,0x6
019c30: mov    eax,ds:0xb5264
019c35: cmp    WORD PTR [eax+edx*1+0x3c],0x0
019c3b: je     0x19c4a
019c3d: push   0x19ba0   ; "!SetCharacterSpeed: cannot change speed while walking"
019c42: call   0xfb30   ; quit
019c47: add    esp,0x4
019c4a: mov    edx,DWORD PTR [ebp+0x8]
019c4d: mov    eax,edx
019c4f: shl    eax,0x2
019c52: add    eax,edx
019c54: mov    edx,eax
019c56: shl    edx,0x6
019c59: mov    eax,ds:0xb5264
019c5e: mov    ecx,DWORD PTR [ebp+0xc]
019c61: mov    WORD PTR [eax+edx*1+0x40],cx
019c66: leave
019c67: ret
```

```c
/* 0x19bd8 */
void SetCharacterSpeed(int charid, int speed) {
  if (!is_valid_character(charid)) quit("!SetCharacterSpeed: invalid character");
  if ((speed <= 0) || (speed > 0x32 /*50*/)) quit("!SetCharacterSpeed: invalid speed value");
  CharacterInfo *chi = &game.chars[charid];
  if (chi->walking /* +0x3c short */ != 0)
    quit("!SetCharacterSpeed: cannot change speed while walking");
  chi->walkspeed /* +0x40 short */ = (short)speed;
}
```

### 3.4.54 `SetCharacterTransparency` @0x13a10

- export index: **113**
- implementation address: **0x13a10**
- disassembly: 88 instructions (annotated)

```asm
013a10: push   ebp
013a11: mov    ebp,esp
013a13: sub    esp,0x8
013a16: push   esi
013a17: push   ebx
013a18: mov    eax,DWORD PTR [ebp+0x8]
013a1b: mov    DWORD PTR [ebp-0x4],eax
013a1e: push   DWORD PTR [ebp-0x4]
013a21: call   0x2403c   ; is_valid_character
013a26: add    esp,0x4
013a29: mov    DWORD PTR [ebp-0x4],eax
013a2c: cmp    DWORD PTR [ebp-0x4],0x0
013a30: jne    0x13a3f
013a32: push   0x13999   ; "!SetCharTransparent: invalid object number specified"
013a37: call   0xfb30   ; quit
013a3c: add    esp,0x4
013a3f: mov    edx,DWORD PTR [ebp+0xc]
013a42: shr    edx,0x1f
013a45: mov    DWORD PTR [ebp-0x4],edx
013a48: cmp    DWORD PTR [ebp+0xc],0x64
013a4c: setg   cl
013a4f: movzx  eax,cl
013a52: mov    DWORD PTR [ebp-0x8],eax
013a55: mov    dl,BYTE PTR [ebp-0x4]
013a58: or     dl,BYTE PTR [ebp-0x8]
013a5b: mov    BYTE PTR [ebp-0x4],dl
013a5e: cmp    BYTE PTR [ebp-0x4],0x0
013a62: je     0x13a71
013a64: push   0x139ce   ; "!SetCharTransparent: transparency value must be between 0 and 100"
013a69: call   0xfb30   ; quit
013a6e: add    esp,0x4
013a71: cmp    DWORD PTR [ebp+0xc],0x0
013a75: jne    0x13ab0
013a77: mov    eax,DWORD PTR [ebp+0x8]
013a7a: mov    DWORD PTR [ebp-0x8],eax
013a7d: mov    edx,DWORD PTR [ebp-0x8]
013a80: mov    DWORD PTR [ebp-0x4],edx
013a83: shl    DWORD PTR [ebp-0x4],0x2
013a87: mov    eax,DWORD PTR [ebp-0x8]
013a8a: add    DWORD PTR [ebp-0x4],eax
013a8d: mov    edx,DWORD PTR [ebp-0x4]
013a90: shl    edx,0x6
013a93: mov    DWORD PTR [ebp-0x8],edx
013a96: mov    eax,ds:0xb5264
013a9b: mov    DWORD PTR [ebp-0x4],eax
013a9e: mov    edx,DWORD PTR [ebp-0x8]
013aa1: mov    eax,DWORD PTR [ebp-0x4]
013aa4: mov    WORD PTR [eax+edx*1+0x30],0x0
013aab: jmp    0x13b16
013aad: lea    esi,[esi+0x0]
013ab0: mov    edx,DWORD PTR [ebp+0x8]
013ab3: mov    DWORD PTR [ebp-0x4],edx
013ab6: mov    eax,DWORD PTR [ebp-0x4]
013ab9: mov    DWORD PTR [ebp-0x8],eax
013abc: shl    DWORD PTR [ebp-0x8],0x2
013ac0: mov    edx,DWORD PTR [ebp-0x4]
013ac3: add    DWORD PTR [ebp-0x8],edx
013ac6: mov    eax,DWORD PTR [ebp-0x8]
013ac9: shl    eax,0x6
013acc: mov    DWORD PTR [ebp-0x4],eax
013acf: mov    edx,DWORD PTR ds:0xb5264
013ad5: mov    DWORD PTR [ebp-0x8],edx
013ad8: mov    ecx,0x64
013add: mov    ebx,ecx
013adf: sub    ebx,DWORD PTR [ebp+0xc]
013ae2: mov    ecx,ebx
013ae4: shl    ecx,0x2
013ae7: add    ecx,ebx
013ae9: lea    ebx,[ecx*4+0x0]
013af0: add    ecx,ebx
013af2: mov    esi,0x66666667
013af7: mov    eax,ecx
013af9: imul   esi
013afb: mov    ebx,edx
013afd: mov    esi,ebx
013aff: sar    esi,0x2
013b02: mov    ebx,ecx
013b04: sar    ebx,0x1f
013b07: mov    ecx,esi
013b09: sub    ecx,ebx
013b0b: mov    eax,DWORD PTR [ebp-0x4]
013b0e: mov    edx,DWORD PTR [ebp-0x8]
013b11: mov    WORD PTR [edx+eax*1+0x30],cx
013b16: lea    esp,[ebp-0x10]
013b19: pop    ebx
013b1a: pop    esi
013b1b: leave
013b1c: ret
```

```c
/* 0x13a10 */
void SetCharacterTransparency(int charid, int trans) {
  if (!is_valid_character(charid)) quit("!SetCharTransparent: invalid object number specified");
  if ((trans < 0) || (trans > 100))
    quit("!SetCharTransparent: transparency value must be between 0 and 100");
  CharacterInfo *chi = &game.chars[charid];
  if (trans == 0)
    *(short *)((char *)chi + 0x30) = 0;                 /* transparency (short) */
  else
    *(short *)((char *)chi + 0x30) = (short)((100 - trans) * 25 / 10);   /* *2.5 -> 0..250 */
}
```

### 3.4.55 `SetGUIPosition` @0x18410

- export index: **120**
- implementation address: **0x18410**
- disassembly: 58 instructions (annotated)

```asm
018410: push   ebp
018411: mov    ebp,esp
018413: mov    eax,DWORD PTR [ebp+0x8]
018416: shr    eax,0x1f
018419: mov    edx,DWORD PTR [ebp+0x8]
01841c: cmp    DWORD PTR ds:0xbd414,edx
018422: setle  cl
018425: movzx  edx,cl
018428: or     al,dl
01842a: test   al,al
01842c: je     0x1843b
01842e: push   0x183aa   ; "!SetGUIPosition: invalid GUI number"
018433: call   0xfb30   ; quit
018438: add    esp,0x4
01843b: mov    eax,DWORD PTR [ebp+0xc]
01843e: shr    eax,0x1f
018441: mov    edx,DWORD PTR [ebp+0x10]
018444: shr    edx,0x1f
018447: or     eax,edx
018449: cmp    DWORD PTR [ebp+0xc],0x13f
018450: setg   cl
018453: movzx  edx,cl
018456: or     eax,edx
018458: cmp    DWORD PTR [ebp+0x10],0xc7
01845f: setg   cl
018462: movzx  edx,cl
018465: or     al,dl
018467: test   al,al
018469: je     0x18478
01846b: push   0x183ce   ; "!SetGUIPosition: co-ordinates must lie in range (0,0) - (319,199)"
018470: call   0xfb30   ; quit
018475: add    esp,0x4
018478: mov    eax,DWORD PTR [ebp+0x8]
01847b: mov    edx,eax
01847d: add    edx,edx
01847f: add    edx,eax
018481: mov    ecx,edx
018483: shl    ecx,0x5
018486: add    ecx,eax
018488: lea    eax,[ecx*4+0x0]
01848f: mov    edx,DWORD PTR ds:0xbff78
018495: mov    ecx,DWORD PTR [ebp+0xc]
018498: imul   ecx,DWORD PTR ds:0xaf204
01849f: mov    DWORD PTR [edx+eax*1+0x28],ecx
0184a3: mov    eax,DWORD PTR [ebp+0x8]
0184a6: mov    edx,eax
0184a8: add    edx,edx
0184aa: add    edx,eax
0184ac: mov    ecx,edx
0184ae: shl    ecx,0x5
0184b1: add    ecx,eax
0184b3: lea    eax,[ecx*4+0x0]
0184ba: mov    edx,DWORD PTR ds:0xbff78
0184c0: mov    ecx,DWORD PTR [ebp+0x10]
0184c3: imul   ecx,DWORD PTR ds:0xaf208
0184ca: mov    DWORD PTR [edx+eax*1+0x2c],ecx
0184ce: leave
0184cf: ret
```

```c
/* 0x18410 */
void SetGUIPosition(int guin, int x, int y) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetGUIPosition: invalid GUI number");
  if ((x < 0) || (y < 0) || (x > 0x13f) || (y > 0xc7))
    quit("!SetGUIPosition: co-ordinates must lie in range (0,0) - (319,199)");
  guis[guin].x /* +0x28 */ = x * scalex;
  guis[guin].y /* +0x2c */ = y * scaley;
}
```

### 3.4.56 `SetInvItemPic` @0xa71c

- export index: **121**
- implementation address: **0xa71c**
- disassembly: 37 instructions (annotated)

```asm
00a71c: push   ebp
00a71d: mov    ebp,esp
00a71f: cmp    DWORD PTR [ebp+0x8],0x1
00a723: jle    0xa734
00a725: movsx  eax,WORD PTR ds:0xbb160
00a72c: cmp    DWORD PTR [ebp+0x8],eax
00a72f: jg     0xa734
00a731: jmp    0xa741
00a733: nop
00a734: push   0xa6e8   ; "!SetInvItemPic: invalid inventory item specified"
00a739: call   0xfb30   ; quit
00a73e: add    esp,0x4
00a741: mov    eax,DWORD PTR [ebp+0x8]
00a744: mov    ecx,eax
00a746: mov    edx,ecx
00a748: shl    edx,0x4
00a74b: add    edx,eax
00a74d: lea    eax,[edx*4+0x0]
00a754: mov    edx,0xb2c28
00a759: mov    ecx,DWORD PTR [ebp+0xc]
00a75c: mov    DWORD PTR [eax+edx*1+0x8558],ecx
00a763: cmp    DWORD PTR ds:0xc5b20,0x4
00a76a: jne    0xa793
00a76c: mov    eax,ds:0xcf770
00a771: mov    edx,DWORD PTR [eax+0x34]
00a774: cmp    DWORD PTR [ebp+0x8],edx
00a777: jne    0xa793
00a779: mov    eax,DWORD PTR [ebp+0x8]
00a77c: push   eax
00a77d: call   0xa464
00a782: add    esp,0x4
00a785: mov    eax,ds:0xc5b20
00a78a: push   eax
00a78b: call   0xa534   ; SetMouseCursor
00a790: add    esp,0x4
00a793: leave
00a794: ret
```

```c
/* 0xa71c */
void SetInvItemPic(int item, int newpic) {
  if ((item <= 1) || (item > *(short *)0xbb160 /*game.numinvitems*/))
    quit("!SetInvItemPic: invalid inventory item specified");
  /* game + 0x8558: inventory-item table, stride 0x14, picture at +0 */
  *(int *)(game_base /*0xb2c28*/ + 0x8558 + item * 0x14) = newpic;
  if (cur_mode /*0xc5b20*/ == 4 && playerchar->activeinv /*+0x34*/ == item) {
    update_inv_cursor(item);                     /* 0xa464 */
    set_mouse_cursor(cur_mode);                  /* 0xa534 */
  }
}
```

### 3.4.57 `SetLabelText` @0x18598

- export index: **122**
- implementation address: **0x18598**
- disassembly: 93 instructions (annotated)

```asm
018598: push   ebp
018599: mov    ebp,esp
01859b: sub    esp,0x4
01859e: push   ebx
01859f: mov    eax,DWORD PTR [ebp+0x10]
0185a2: push   eax
0185a3: call   0x94be0   ; StrLen
0185a8: add    esp,0x4
0185ab: mov    eax,eax
0185ad: cmp    eax,0xbe
0185b2: jbe    0x185c1
0185b4: push   0x18503   ; "!SetLabelText: text too long"
0185b9: call   0xfb30   ; quit
0185be: add    esp,0x4
0185c1: mov    eax,DWORD PTR [ebp+0x8]
0185c4: shr    eax,0x1f
0185c7: mov    edx,DWORD PTR [ebp+0x8]
0185ca: cmp    DWORD PTR ds:0xbd414,edx
0185d0: setle  cl
0185d3: movzx  edx,cl
0185d6: or     al,dl
0185d8: test   al,al
0185da: je     0x185e9
0185dc: push   0x18520   ; "!SetLabelText: invalid GUI number"
0185e1: call   0xfb30   ; quit
0185e6: add    esp,0x4
0185e9: mov    eax,DWORD PTR [ebp+0xc]
0185ec: shr    eax,0x1f
0185ef: mov    edx,DWORD PTR [ebp+0x8]
0185f2: mov    ecx,edx
0185f4: add    ecx,ecx
0185f6: add    ecx,edx
0185f8: mov    ebx,ecx
0185fa: shl    ebx,0x5
0185fd: add    ebx,edx
0185ff: lea    edx,[ebx*4+0x0]
018606: mov    ecx,DWORD PTR ds:0xbff78
01860c: mov    ebx,DWORD PTR [ebp+0xc]
01860f: cmp    DWORD PTR [ecx+edx*1+0x3c],ebx
018613: setle  cl
018616: movzx  edx,cl
018619: or     al,dl
01861b: test   al,al
01861d: je     0x1862c
01861f: push   0x18542   ; "!SetLabelTexT: invalid object number"
018624: call   0xfb30   ; quit
018629: add    esp,0x4
01862c: mov    eax,DWORD PTR [ebp+0xc]
01862f: push   eax
018630: mov    eax,DWORD PTR [ebp+0x8]
018633: mov    edx,eax
018635: add    edx,edx
018637: add    edx,eax
018639: mov    ecx,edx
01863b: shl    ecx,0x5
01863e: add    ecx,eax
018640: lea    eax,[ecx*4+0x0]
018647: mov    edx,eax
018649: add    edx,DWORD PTR ds:0xbff78
01864f: push   edx
018650: call   0x248c0
018655: add    esp,0x8
018658: mov    eax,eax
01865a: cmp    eax,0x2
01865d: je     0x1866c
01865f: push   0x18567   ; "!SetLabelText: specified control is not a label"
018664: call   0xfb30   ; quit
018669: add    esp,0x4
01866c: mov    eax,DWORD PTR [ebp+0x8]
01866f: mov    edx,eax
018671: add    edx,edx
018673: add    edx,eax
018675: mov    ecx,edx
018677: shl    ecx,0x5
01867a: add    ecx,eax
01867c: lea    eax,[ecx*4+0x0]
018683: mov    edx,DWORD PTR ds:0xbff78
018689: mov    ecx,DWORD PTR [ebp+0xc]
01868c: mov    ebx,ecx
01868e: lea    ecx,[ebx*4+0x0]
018695: add    eax,edx
018697: mov    edx,DWORD PTR [ecx+eax*1+0x94]
01869e: mov    DWORD PTR [ebp-0x4],edx
0186a1: mov    eax,DWORD PTR [ebp+0x10]
0186a4: push   eax
0186a5: mov    eax,DWORD PTR [ebp-0x4]
0186a8: add    eax,0x20
0186ab: push   eax
0186ac: call   0x94ff0
0186b1: add    esp,0x8
0186b4: mov    ebx,DWORD PTR [ebp-0x8]
0186b7: leave
0186b8: ret
```

```c
/* 0x18598 */
void SetLabelText(int guin, int objn, char *text) {
  if (StrLen(text) /*0x94be0*/ > 0xbe /*190*/) quit("!SetLabelText: text too long");
  if ((guin < 0) || (guin >= numguis)) quit("!SetLabelText: invalid GUI number");
  if ((objn < 0) || (objn >= guis[guin].numControls /*+0x3c*/))
    quit("!SetLabelTexT: invalid object number");        /* capital T verbatim */
  if (get_control_type(&guis[guin], objn) /*0x248c0*/ != 2 /*kLabel*/)
    quit("!SetLabelText: specified control is not a label");
  Control *lab = guis[guin].controls[objn];
  strcpy((char *)lab + 0x20, text);                      /* 0x94ff0; label text at +0x20 */
}
```

### 3.4.58 `SetMusicMasterVolume` @0x178f8

- export index: **124**
- implementation address: **0x178f8**
- disassembly: 21 instructions (annotated)

```asm
0178f8: push   ebp
0178f9: mov    ebp,esp
0178fb: push   ebx
0178fc: mov    eax,DWORD PTR [ebp+0x8]
0178ff: shr    eax,0x1f
017902: cmp    DWORD PTR [ebp+0x8],0x64
017906: setg   cl
017909: movzx  edx,cl
01790c: or     al,dl
01790e: test   al,al
017910: je     0x1791f
017912: push   0x178c1   ; "!SetSoundVolume: invalid volume - must be from 0-100"
017917: call   0xfb30   ; quit
01791c: add    esp,0x4
01791f: mov    ebx,DWORD PTR [ebp+0x8]
017922: add    ebx,0x3c
017925: mov    DWORD PTR ds:0xc56e8,ebx
01792b: call   0x17790
017930: mov    ebx,DWORD PTR [ebp-0x4]
017933: leave
017934: ret
```

```c
/* 0x178f8 */
void SetMusicMasterVolume(int vol) {
  if ((vol < 0) || (vol > 0x64 /*100*/))
    quit("!SetSoundVolume: invalid volume - must be from 0-100");  /* message says SetSoundVolume (verbatim) */
  play.music_master_volume /* play+0x43c */ = vol + 0x3c /*60*/;
  update_music_volume();                        /* 0x17790 */
}
```

### 3.4.59 `SetMusicRepeat` @0x179bc

- export index: **125**
- implementation address: **0x179bc**
- disassembly: 6 instructions (annotated)

```asm
0179bc: push   ebp
0179bd: mov    ebp,esp
0179bf: mov    eax,DWORD PTR [ebp+0x8]
0179c2: mov    ds:0xc5554,eax
0179c7: leave
0179c8: ret
```

```c
/* 0x179bc */
void SetMusicRepeat(int repeat) { play.music_repeat /* play+0x2a8 */ = repeat; }
```

### 3.4.60 `SetMusicVolume` @0x17890

- export index: **126**
- implementation address: **0x17890**
- disassembly: 16 instructions (annotated)

```asm
017890: push   ebp
017891: mov    ebp,esp
017893: cmp    DWORD PTR [ebp+0x8],0x0
017897: jle    0x178a4
017899: cmp    DWORD PTR [ebp+0x8],0x5
01789d: jg     0x178a4
01789f: jmp    0x178b1
0178a1: lea    esi,[esi+0x0]
0178a4: push   0x17853   ; "!SetMusicVolume: invalid volume number. Must be from 1 to 5."
0178a9: call   0xfb30   ; quit
0178ae: add    esp,0x4
0178b1: mov    al,BYTE PTR [ebp+0x8]
0178b4: mov    BYTE PTR ds:0xafb51,al
0178ba: call   0x17790
0178bf: leave
0178c0: ret
```

```c
/* 0x17890 */
void SetMusicVolume(int vol) {
  if ((vol <= 0) || (vol > 5))
    quit("!SetMusicVolume: invalid volume number. Must be from 1 to 5.");
  music_volume_global /* *(char*)0xafb51 */ = (char)vol;   /* 0..5 */
  update_music_volume();                        /* 0x17790: vol = master + 30*this */
}
```

### 3.4.61 `SetObjectTransparency` @0x138a0

- export index: **129**
- implementation address: **0x138a0**
- disassembly: 83 instructions (annotated)

```asm
0138a0: push   ebp
0138a1: mov    ebp,esp
0138a3: sub    esp,0x8
0138a6: push   edi
0138a7: push   esi
0138a8: push   ebx
0138a9: mov    eax,DWORD PTR [ebp+0x8]
0138ac: mov    DWORD PTR [ebp-0x4],eax
0138af: push   DWORD PTR [ebp-0x4]
0138b2: call   0x24004
0138b7: add    esp,0x4
0138ba: mov    DWORD PTR [ebp-0x4],eax
0138bd: cmp    DWORD PTR [ebp-0x4],0x0
0138c1: jne    0x138d0
0138c3: push   0x13825   ; "!SetObjectTransparent: invalid object number specified"
0138c8: call   0xfb30   ; quit
0138cd: add    esp,0x4
0138d0: mov    edx,DWORD PTR [ebp+0xc]
0138d3: shr    edx,0x1f
0138d6: mov    DWORD PTR [ebp-0x4],edx
0138d9: cmp    DWORD PTR [ebp+0xc],0x64
0138dd: setg   cl
0138e0: movzx  eax,cl
0138e3: mov    DWORD PTR [ebp-0x8],eax
0138e6: mov    dl,BYTE PTR [ebp-0x4]
0138e9: or     dl,BYTE PTR [ebp-0x8]
0138ec: mov    BYTE PTR [ebp-0x4],dl
0138ef: cmp    BYTE PTR [ebp-0x4],0x0
0138f3: je     0x13902
0138f5: push   0x1385c   ; "!SetObjectTransparent: transparency value must be between 0 and 100"
0138fa: call   0xfb30   ; quit
0138ff: add    esp,0x4
013902: cmp    DWORD PTR [ebp+0xc],0x0
013906: jne    0x13938
013908: mov    edi,DWORD PTR [ebp+0x8]
01390b: mov    DWORD PTR [ebp-0x4],edi
01390e: mov    eax,DWORD PTR [ebp-0x4]
013911: mov    DWORD PTR [ebp-0x8],eax
013914: mov    edx,DWORD PTR [ebp-0x8]
013917: shl    edx,0x5
01391a: mov    DWORD PTR [ebp-0x4],edx
01391d: mov    edi,DWORD PTR ds:0xcf76c
013923: mov    DWORD PTR [ebp-0x8],edi
013926: mov    eax,DWORD PTR [ebp-0x4]
013929: mov    edx,DWORD PTR [ebp-0x8]
01392c: mov    DWORD PTR [edx+eax*1+0x8],0x0
013934: jmp    0x13991
013936: mov    esi,esi
013938: mov    edi,DWORD PTR [ebp+0x8]
01393b: mov    DWORD PTR [ebp-0x4],edi
01393e: mov    eax,DWORD PTR [ebp-0x4]
013941: mov    DWORD PTR [ebp-0x8],eax
013944: mov    edx,DWORD PTR [ebp-0x8]
013947: shl    edx,0x5
01394a: mov    DWORD PTR [ebp-0x4],edx
01394d: mov    edi,DWORD PTR ds:0xcf76c
013953: mov    DWORD PTR [ebp-0x8],edi
013956: mov    ecx,0x64
01395b: mov    ebx,ecx
01395d: sub    ebx,DWORD PTR [ebp+0xc]
013960: mov    ecx,ebx
013962: shl    ecx,0x2
013965: add    ecx,ebx
013967: lea    ebx,[ecx*4+0x0]
01396e: add    ecx,ebx
013970: mov    esi,0x66666667
013975: mov    eax,ecx
013977: imul   esi
013979: mov    ebx,edx
01397b: mov    esi,ebx
01397d: sar    esi,0x2
013980: sar    ecx,0x1f
013983: mov    edx,esi
013985: sub    edx,ecx
013987: mov    edi,DWORD PTR [ebp-0x4]
01398a: mov    eax,DWORD PTR [ebp-0x8]
01398d: mov    DWORD PTR [eax+edi*1+0x8],edx
013991: lea    esp,[ebp-0x14]
013994: pop    ebx
013995: pop    esi
013996: pop    edi
013997: leave
013998: ret
```

```c
/* 0x138a0 */
void SetObjectTransparency(int object, int trans) {
  if (!is_valid_object(object)) quit("!SetObjectTransparent: invalid object number specified");
  if ((trans < 0) || (trans > 0x64 /*100*/))
    quit("!SetObjectTransparent: transparency value must be between 0 and 100");
  if (trans == 0)
    objects[object].transparency /* +0x08 */ = 0;
  else
    objects[object].transparency = (100 - trans) * 25 / 10;    /* same *2.5 scaling as characters */
}
```

### 3.4.62 `SetScreenTransition` @0x12ba0

- export index: **133**
- implementation address: **0x12ba0**
- disassembly: 15 instructions (annotated)

```asm
012ba0: push   ebp
012ba1: mov    ebp,esp
012ba3: cmp    DWORD PTR [ebp+0x8],0x0
012ba7: jl     0x12bb4
012ba9: cmp    DWORD PTR [ebp+0x8],0x2
012bad: jg     0x12bb4
012baf: jmp    0x12bc1
012bb1: lea    esi,[esi+0x0]
012bb4: push   0x12b72   ; "!SetScreenTransition: invalid transition type"
012bb9: call   0xfb30   ; quit
012bbe: add    esp,0x4
012bc1: mov    eax,DWORD PTR [ebp+0x8]
012bc4: mov    ds:0xc53b8,eax
012bc9: leave
012bca: ret
```

```c
/* 0x12ba0 */
void SetScreenTransition(int newtrans) {
  if ((newtrans < 0) || (newtrans > 2)) quit("!SetScreenTransition: invalid transition type");
  play.next_screen_transition /* play+0x10c */ = newtrans;
}
```

### 3.4.63 `SetSkipSpeech` @0x12c00

- export index: **134**
- implementation address: **0x12c00**
- disassembly: 15 instructions (annotated)

```asm
012c00: push   ebp
012c01: mov    ebp,esp
012c03: cmp    DWORD PTR [ebp+0x8],0x0
012c07: jl     0x12c14
012c09: cmp    DWORD PTR [ebp+0x8],0x2
012c0d: jg     0x12c14
012c0f: jmp    0x12c21
012c11: lea    esi,[esi+0x0]
012c14: push   0x12bcb   ; "!SetSkipSpeech: invalid skip mode specified (0,1,2)"
012c19: call   0xfb30   ; quit
012c1e: add    esp,0x4
012c21: mov    eax,DWORD PTR [ebp+0x8]
012c24: mov    ds:0xc570c,eax
012c29: leave
012c2a: ret
```

```c
/* 0x12c00 */
void SetSkipSpeech(int newmode) {
  if ((newmode < 0) || (newmode > 2))
    quit("!SetSkipSpeech: invalid skip mode specified (0,1,2)");
  play.skip_display /* play+0x460 */ = newmode;
}
```

### 3.4.64 `SetSliderValue` @0x18710

- export index: **135**
- implementation address: **0x18710**
- disassembly: 72 instructions (annotated)

```asm
018710: push   ebp
018711: mov    ebp,esp
018713: sub    esp,0x4
018716: push   ebx
018717: mov    eax,DWORD PTR [ebp+0x8]
01871a: shr    eax,0x1f
01871d: mov    edx,DWORD PTR [ebp+0x8]
018720: cmp    DWORD PTR ds:0xbd414,edx
018726: setle  cl
018729: movzx  edx,cl
01872c: or     al,dl
01872e: test   al,al
018730: je     0x1873f
018732: push   0x186b9   ; "!SetSliderValue: invalid GUI number"
018737: call   0xfb30   ; quit
01873c: add    esp,0x4
01873f: mov    eax,DWORD PTR [ebp+0xc]
018742: push   eax
018743: mov    eax,DWORD PTR [ebp+0x8]
018746: mov    edx,eax
018748: add    edx,edx
01874a: add    edx,eax
01874c: mov    ecx,edx
01874e: shl    ecx,0x5
018751: add    ecx,eax
018753: lea    eax,[ecx*4+0x0]
01875a: mov    edx,eax
01875c: add    edx,DWORD PTR ds:0xbff78
018762: push   edx
018763: call   0x248c0
018768: add    esp,0x8
01876b: mov    eax,eax
01876d: cmp    eax,0x4
018770: je     0x1877f
018772: push   0x186dd   ; "!SetSliderValue: specified control is not a slider"
018777: call   0xfb30   ; quit
01877c: add    esp,0x4
01877f: mov    eax,DWORD PTR [ebp+0x8]
018782: mov    edx,eax
018784: add    edx,edx
018786: add    edx,eax
018788: mov    ecx,edx
01878a: shl    ecx,0x5
01878d: add    ecx,eax
01878f: lea    eax,[ecx*4+0x0]
018796: mov    edx,DWORD PTR ds:0xbff78
01879c: mov    ecx,DWORD PTR [ebp+0xc]
01879f: mov    ebx,ecx
0187a1: lea    ecx,[ebx*4+0x0]
0187a8: add    eax,edx
0187aa: mov    edx,DWORD PTR [ecx+eax*1+0x94]
0187b1: mov    DWORD PTR [ebp-0x4],edx
0187b4: mov    eax,DWORD PTR [ebp-0x4]
0187b7: mov    edx,DWORD PTR [ebp+0x10]
0187ba: cmp    DWORD PTR [eax+0x24],edx
0187bd: jge    0x187c8
0187bf: mov    eax,DWORD PTR [ebp-0x4]
0187c2: mov    edx,DWORD PTR [eax+0x24]
0187c5: mov    DWORD PTR [ebp+0x10],edx
0187c8: mov    eax,DWORD PTR [ebp-0x4]
0187cb: mov    edx,DWORD PTR [ebp+0x10]
0187ce: cmp    DWORD PTR [eax+0x20],edx
0187d1: jle    0x187dc
0187d3: mov    eax,DWORD PTR [ebp-0x4]
0187d6: mov    edx,DWORD PTR [eax+0x20]
0187d9: mov    DWORD PTR [ebp+0x10],edx
0187dc: mov    eax,DWORD PTR [ebp-0x4]
0187df: mov    edx,DWORD PTR [ebp+0x10]
0187e2: mov    DWORD PTR [eax+0x28],edx
0187e5: mov    ebx,DWORD PTR [ebp-0x8]
0187e8: leave
0187e9: ret
```

```c
/* 0x18710 */
void SetSliderValue(int guin, int objn, int value) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetSliderValue: invalid GUI number");
  if (get_control_type(&guis[guin], objn) /*0x248c0*/ != 4 /*kButtonSlider*/)
    quit("!SetSliderValue: specified control is not a slider");
  Control *sl = guis[guin].controls[objn];
  if (value > *(int *)((char *)sl + 0x24) /*max*/) value = *(int *)((char *)sl + 0x24);
  if (value < *(int *)((char *)sl + 0x20) /*min*/) value = *(int *)((char *)sl + 0x20);
  *(int *)((char *)sl + 0x28) /*value*/ = value;
}
```

### 3.4.65 `SetSoundVolume` @0x1796c

- export index: **136**
- implementation address: **0x1796c**
- disassembly: 20 instructions (annotated)

```asm
01796c: push   ebp
01796d: mov    ebp,esp
01796f: mov    eax,DWORD PTR [ebp+0x8]
017972: shr    eax,0x1f
017975: cmp    DWORD PTR [ebp+0x8],0xff
01797c: setg   cl
01797f: movzx  edx,cl
017982: or     al,dl
017984: test   al,al
017986: je     0x17995
017988: push   0x17935   ; "!SetSoundVolume: invalid volume - must be from 0-255"
01798d: call   0xfb30   ; quit
017992: add    esp,0x4
017995: push   0xffffffff
017997: mov    eax,DWORD PTR [ebp+0x8]
01799a: push   eax
01799b: call   0x54768
0179a0: add    esp,0x8
0179a3: leave
0179a4: ret
```

```c
/* 0x1796c */
void SetSoundVolume(int vol) {
  if ((vol < 0) || (vol > 0xff)) quit("!SetSoundVolume: invalid volume - must be from 0-255");
  volume_all_channels(vol, -1);          /* 0x54768(vol, -1) */
}
```

### 3.4.66 `SetTalkingColor` @0x19cb8

- export index: **137**
- implementation address: **0x19cb8**
- disassembly: 72 instructions (annotated)

```asm
019cb8: push   ebp
019cb9: mov    ebp,esp
019cbb: sub    esp,0x4
019cbe: push   edi
019cbf: push   esi
019cc0: push   ebx
019cc1: mov    eax,DWORD PTR [ebp+0x8]
019cc4: push   eax
019cc5: call   0x2403c   ; is_valid_character
019cca: add    esp,0x4
019ccd: mov    eax,eax
019ccf: test   eax,eax
019cd1: jne    0x19ce0
019cd3: push   0x19c68   ; "!SetTalkingColor: invalid character"
019cd8: call   0xfb30   ; quit
019cdd: add    esp,0x4
019ce0: mov    eax,DWORD PTR [ebp+0xc]
019ce3: shr    eax,0x1f
019ce6: cmp    DWORD PTR [ebp+0xc],0xff
019ced: setg   cl
019cf0: movzx  edx,cl
019cf3: or     al,dl
019cf5: test   al,al
019cf7: je     0x19d06
019cf9: push   0x19c8c   ; "!SetTAlkingColor: invalid colour specified"
019cfe: call   0xfb30   ; quit
019d03: add    esp,0x4
019d06: mov    eax,DWORD PTR [ebp+0x8]
019d09: mov    edx,eax
019d0b: shl    edx,0x2
019d0e: add    edx,eax
019d10: mov    eax,edx
019d12: shl    eax,0x6
019d15: mov    edx,DWORD PTR ds:0xb5264
019d1b: mov    ebx,DWORD PTR [ebp+0x8]
019d1e: mov    ecx,ebx
019d20: shl    ecx,0x2
019d23: add    ecx,ebx
019d25: mov    ebx,ecx
019d27: shl    ebx,0x6
019d2a: mov    ecx,DWORD PTR ds:0xb5264
019d30: mov    esi,DWORD PTR [ecx+ebx*1+0x20]
019d34: and    esi,0xffffff
019d3a: mov    DWORD PTR [edx+eax*1+0x20],esi
019d3e: mov    eax,DWORD PTR [ebp+0x8]
019d41: mov    edx,eax
019d43: shl    edx,0x2
019d46: add    edx,eax
019d48: mov    eax,edx
019d4a: shl    eax,0x6
019d4d: mov    edx,DWORD PTR ds:0xb5264
019d53: mov    ecx,DWORD PTR [ebp+0x8]
019d56: mov    ebx,ecx
019d58: shl    ebx,0x2
019d5b: add    ebx,ecx
019d5d: mov    ecx,ebx
019d5f: shl    ecx,0x6
019d62: mov    ebx,DWORD PTR ds:0xb5264
019d68: mov    esi,DWORD PTR [ebp+0xc]
019d6b: shl    esi,0x18
019d6e: mov    DWORD PTR [ebp-0x4],esi
019d71: mov    edi,DWORD PTR [ebp-0x4]
019d74: and    edi,0xff000000
019d7a: mov    esi,DWORD PTR [ebx+ecx*1+0x20]
019d7e: or     esi,edi
019d80: mov    DWORD PTR [edx+eax*1+0x20],esi
019d84: lea    esp,[ebp-0x10]
019d87: pop    ebx
019d88: pop    esi
019d89: pop    edi
019d8a: leave
019d8b: ret
```

```c
/* 0x19cb8 */
void SetTalkingColor(int charid, int color) {
  if (!is_valid_character(charid)) quit("!SetTalkingColor: invalid character");
  if ((color < 0) || (color > 0xff)) quit("!SetTAlkingColor: invalid colour specified"); /* capital A verbatim */
  char *chi = (char *)&game.chars[charid];
  *(int *)(chi + 0x20) /*flags*/ =
      (*(int *)(chi + 0x20) & 0x00ffffff) | (color << 24);   /* talk colour in the flags' top byte */
}
```

### 3.4.67 `SetTextOverlay` @0x1187c

- export index: **138**
- implementation address: **0x1187c**
- disassembly: 41 instructions (annotated)

```asm
01187c: push   ebp
01187d: mov    ebp,esp
01187f: sub    esp,0x1f8
011885: lea    eax,[ebp+0x24]
011888: mov    DWORD PTR [ebp-0x1f8],eax
01188e: mov    eax,DWORD PTR [ebp-0x1f8]
011894: push   eax
011895: mov    eax,DWORD PTR [ebp+0x20]
011898: push   eax
011899: lea    eax,[ebp-0x1f4]
01189f: push   eax
0118a0: call   0x94c04
0118a5: add    esp,0xc
0118a8: mov    eax,DWORD PTR [ebp+0x8]
0118ab: push   eax
0118ac: call   0x11630   ; RemoveOverlay
0118b1: add    esp,0x4
0118b4: mov    eax,DWORD PTR [ebp+0x8]
0118b7: mov    ds:0xc0390,eax
0118bc: lea    eax,[ebp-0x1f4]
0118c2: push   eax
0118c3: mov    eax,DWORD PTR [ebp+0x1c]
0118c6: push   eax
0118c7: mov    eax,DWORD PTR [ebp+0x18]
0118ca: push   eax
0118cb: mov    eax,DWORD PTR [ebp+0x14]
0118ce: push   eax
0118cf: mov    eax,DWORD PTR [ebp+0x10]
0118d2: push   eax
0118d3: mov    eax,DWORD PTR [ebp+0xc]
0118d6: push   eax
0118d7: call   0x11734   ; CreateTextOverlay
0118dc: add    esp,0x18
0118df: mov    eax,eax
0118e1: cmp    DWORD PTR [ebp+0x8],eax
0118e4: je     0x118f3
0118e6: push   0x11846   ; "SetTextOverlay internal error: inconsistent type ids"
0118eb: call   0xfb30   ; quit
0118f0: add    esp,0x4
0118f3: leave
0118f4: ret
```

```c
/* 0x1187c */
void SetTextOverlay(int ovrid, int xx, int yy, int wii, int fontid, int clr, char *texx, ...) {
  char buf[/* -0x1f4 */];
  va_list ap; va_start(ap, texx);
  helper_0x94c04(buf, texx, ap);          /* varargs formatter (see CreateTextOverlay) */
  va_end(ap);
  RemoveOverlay(ovrid);
  crover_id /*0xc0390*/ = ovrid;          /* so CreateTextOverlay reuses this type id */
  if (CreateTextOverlay(xx, yy, wii, fontid, clr, buf) != ovrid)
    quit("SetTextOverlay internal error: inconsistent type ids");
}
```

### 3.4.68 `SetViewport` @0x1a62c

- export index: **139**
- implementation address: **0x1a62c**
- disassembly: 11 instructions (annotated)

```asm
01a62c: push   ebp
01a62d: mov    ebp,esp
01a62f: mov    eax,DWORD PTR [ebp+0x8]
01a632: imul   eax,DWORD PTR ds:0xaf204
01a639: mov    ds:0xbff60,eax
01a63e: mov    eax,DWORD PTR [ebp+0xc]
01a641: imul   eax,DWORD PTR ds:0xaf208
01a648: mov    ds:0xbff64,eax
01a64d: mov    WORD PTR ds:0xc56fe,0x1
01a656: leave
01a657: ret
```

```c
/* 0x1a62c */
void SetViewport(int x, int y) {
  viewport_x /*0xbff60*/ = x * scalex;    /* 0xaf204 */
  viewport_y /*0xbff64*/ = y * scaley;    /* 0xaf208 */
  play.offsets_locked /* play+0x452 (short) */ = 1;
}
```

### 3.4.69 `SetVoiceMode` @0x11cf8

- export index: **140**
- implementation address: **0x11cf8**
- disassembly: 21 instructions (annotated)

```asm
011cf8: push   ebp
011cf9: mov    ebp,esp
011cfb: mov    eax,DWORD PTR [ebp+0x8]
011cfe: shr    eax,0x1f
011d01: cmp    DWORD PTR [ebp+0x8],0x2
011d05: setg   cl
011d08: movzx  edx,cl
011d0b: or     al,dl
011d0d: test   al,al
011d0f: je     0x11d1e
011d11: push   0x11cc2   ; "!SetVoiceMode: invalid mode number (must be 0,1,2)"
011d16: call   0xfb30   ; quit
011d1b: add    esp,0x4
011d1e: cmp    DWORD PTR ds:0xc5708,0x0
011d25: jge    0x11d2c
011d27: jmp    0x11d34
011d29: lea    esi,[esi+0x0]
011d2c: mov    eax,DWORD PTR [ebp+0x8]
011d2f: mov    ds:0xc5708,eax
011d34: leave
011d35: ret
```

```c
/* 0x11cf8 */
void SetVoiceMode(int newmod) {
  if ((newmod < 0) || (newmod > 2))
    quit("!SetVoiceMode: invalid mode number (must be 0,1,2)");
  if (play.want_speech /* play+0x45c */ >= 0)        /* >=0: speech is available */
    play.want_speech = newmod;
}
```

### 3.4.70 `SetWalkBehindBase` @0x17590

- export index: **141**
- implementation address: **0x17590**
- disassembly: 22 instructions (annotated)

```asm
017590: push   ebp
017591: mov    ebp,esp
017593: cmp    DWORD PTR [ebp+0x8],0x0
017597: setle  dl
01759a: movzx  eax,dl
01759d: cmp    DWORD PTR [ebp+0x8],0xe
0175a1: setg   cl
0175a4: movzx  edx,cl
0175a7: or     al,dl
0175a9: test   al,al
0175ab: je     0x175ba
0175ad: push   0x17558   ; "!SetWalkBehindBase: invalid walk-behind area specified"
0175b2: call   0xfb30   ; quit
0175b7: add    esp,0x4
0175ba: mov    eax,ds:0xbff74
0175bf: mov    edx,DWORD PTR [ebp+0x8]
0175c2: mov    ecx,edx
0175c4: lea    edx,[ecx*2+0x0]
0175cb: mov    ecx,DWORD PTR [ebp+0xc]
0175ce: mov    WORD PTR [edx+eax*1+0x1370],cx
0175d6: leave
0175d7: ret
```

```c
/* 0x17590 */
void SetWalkBehindBase(int area, int baseline) {
  if ((area <= 0) || (area > 0xe)) quit("!SetWalkBehindBase: invalid walk-behind area specified");
  *(short *)(room /*0xbff74*/ + 0x1370 + area * 2) = (short)baseline;   /* per-area baseline */
}
```

### 3.4.71 `ShakeScreen` @0x191d0

- export index: **142**
- implementation address: **0x191d0**
- disassembly: 70 instructions (annotated)

```asm
0191d0: push   ebp
0191d1: mov    ebp,esp
0191d3: sub    esp,0xc
0191d6: mov    eax,ds:0xc03f4
0191db: mov    DWORD PTR [ebp-0x4],eax
0191de: mov    eax,DWORD PTR [ebp+0x8]
0191e1: imul   eax,DWORD PTR ds:0xaf208
0191e8: mov    DWORD PTR [ebp+0x8],eax
0191eb: mov    eax,ds:0xf9f9c
0191f0: mov    ds:0xc03f4,eax
0191f5: mov    eax,ds:0xc529c
0191fa: dec    eax
0191fb: push   eax
0191fc: mov    eax,ds:0xc5298
019201: dec    eax
019202: push   eax
019203: push   0x0
019205: push   0x0
019207: call   0x17d0
01920c: add    esp,0x10
01920f: mov    eax,eax
019211: mov    DWORD PTR [ebp-0x8],eax
019214: mov    DWORD PTR [ebp-0xc],0x0
01921b: cmp    DWORD PTR [ebp-0xc],0x27
01921f: jle    0x19224
019221: jmp    0x1926c   ; "j"
019223: nop
019224: push   0x32
019226: call   0x9653c
01922b: add    esp,0x4
01922e: mov    eax,DWORD PTR [ebp-0xc]
019231: mov    edx,eax
019233: and    edx,0x1
019236: test   edx,edx
019238: jne    0x19250   ; "j"
01923a: push   0x0
01923c: mov    eax,DWORD PTR [ebp-0x8]
01923f: push   eax
019240: push   0x0
019242: push   0x0
019244: call   0x23c8
019249: add    esp,0x10
01924c: jmp    0x19264
01924e: mov    esi,esi
019250: push   0x0
019252: mov    eax,DWORD PTR [ebp-0x8]
019255: push   eax
019256: mov    eax,DWORD PTR [ebp+0x8]
019259: push   eax
01925a: push   0x0
01925c: call   0x23c8
019261: add    esp,0x10
019264: inc    DWORD PTR [ebp-0xc]
019267: jmp    0x1921b
019269: lea    esi,[esi+0x0]
01926c: push   0x0
01926e: mov    eax,DWORD PTR [ebp-0x8]
019271: push   eax
019272: push   0x0
019274: push   0x0
019276: call   0x23c8
01927b: add    esp,0x10
01927e: mov    eax,DWORD PTR [ebp-0x8]
019281: push   eax
019282: call   0x482cc
019287: add    esp,0x4
01928a: mov    eax,DWORD PTR [ebp-0x4]
01928d: mov    ds:0xc03f4,eax
019292: leave
019293: ret
```

```c
/* 0x191d0 */
void ShakeScreen(int amount) {
  int oldabuf = abuf;                     /* 0xc03f4 */
  amount *= scaley;                       /* 0xaf208 */
  abuf = screen_block /*0xf9f9c*/;
  int tmp = wnewblock(0, 0, scrnwid - 1, scrnheight - 1);      /* 0x17d0 */
  for (int i = 0; i <= 0x27 /*39*/; i++) {
    delay(50);                            /* 0x9653c(0x32) */
    if ((i & 1) == 0) wputblock(0, 0, tmp, 0);                 /* 0x23c8 */
    else              wputblock(0, amount, tmp, 0);
  }
  wputblock(0, 0, tmp, 0);
  destroy_bitmap(tmp);                    /* 0x482cc */
  abuf = oldabuf;
}
```

### 3.4.72 `StopDialog` @0x18f20

- export index: **143**
- implementation address: **0x18f20**
- disassembly: 10 instructions (annotated)

```asm
018f20: push   ebp
018f21: mov    ebp,esp
018f23: cmp    BYTE PTR ds:0xc5710,0x0
018f2a: jne    0x18f39
018f2c: push   0x18efa   ; "!StopDialog: not in a dialog script"
018f31: call   0xfb30   ; quit
018f36: add    esp,0x4
018f39: mov    BYTE PTR ds:0xc5710,0x2
018f40: leave
018f41: ret
```

```c
/* 0x18f20 */
void StopDialog(void) {
  if (stop_dialog_at_end /* *(char*)0xc5710 = play+0x464 */ == 0)
    quit("!StopDialog: not in a dialog script");
  *(char *)0xc5710 = 2;                   /* DIALOG_STOP */
}
```

### 3.4.73 `StrFormat` @0x1ac58

- export index: **148**
- implementation address: **0x1ac58**
- disassembly: 25 instructions (annotated)

```asm
01ac58: push   ebp
01ac59: mov    ebp,esp
01ac5b: sub    esp,0x194
01ac61: lea    eax,[ebp+0x10]
01ac64: mov    DWORD PTR [ebp-0x194],eax
01ac6a: mov    eax,DWORD PTR [ebp-0x194]
01ac70: push   eax
01ac71: mov    eax,DWORD PTR [ebp+0xc]
01ac74: push   eax
01ac75: lea    eax,[ebp-0x190]
01ac7b: push   eax
01ac7c: call   0x94c04
01ac81: add    esp,0xc
01ac84: push   0xc8
01ac89: lea    eax,[ebp-0x190]
01ac8f: push   eax
01ac90: mov    eax,DWORD PTR [ebp+0x8]
01ac93: push   eax
01ac94: call   0x963a4
01ac99: add    esp,0xc
01ac9c: mov    eax,DWORD PTR [ebp+0x8]
01ac9f: add    eax,0xc7
01aca4: mov    BYTE PTR [eax],0x0
01aca7: leave
01aca8: ret
```

```c
/* 0x1ac58 */
void StrFormat(char *dest, char *fmt, ...) {
  char buf[0x190];
  va_list ap; va_start(ap, fmt);
  helper_0x94c04(buf, fmt, ap);           /* varargs formatter */
  va_end(ap);
  strncpy(dest, buf, 0xc8 /*200*/);       /* 0x963a4 */
  dest[0xc7 /*199*/] = 0;
}
```

### 3.4.74 `StringToInt` @0x14cf4

- export index: **149**
- implementation address: **0x14cf4**
- disassembly: 12 instructions (annotated)

```asm
014cf4: push   ebp
014cf5: mov    ebp,esp
014cf7: mov    eax,DWORD PTR [ebp+0x8]
014cfa: push   eax
014cfb: call   0x950d8
014d00: add    esp,0x4
014d03: mov    edx,eax
014d05: mov    eax,edx
014d07: jmp    0x14d0c
014d09: lea    esi,[esi+0x0]
014d0c: leave
014d0d: ret
```

```c
/* 0x14cf4 */
int StringToInt(char *s) { return atoi(s); }    /* 0x950d8 */
```

### 3.4.75 `UnPauseGame` @0x184f8

- export index: **151**
- implementation address: **0x184f8**
- disassembly: 5 instructions (annotated)

```asm
0184f8: push   ebp
0184f9: mov    ebp,esp
0184fb: dec    DWORD PTR ds:0xbff58
018501: leave
018502: ret
```

```c
/* 0x184f8 */
void UnPauseGame(void) { pause_count /*0xbff58*/--; }
```

### 3.4.76 `UpdatePalette` @0x6bcc

- export index: **152**
- implementation address: **0x6bcc**
- disassembly: 10 instructions (annotated)

```asm
006bcc: push   ebp
006bcd: mov    ebp,esp
006bcf: push   0x0
006bd1: push   0xff
006bd6: push   0x0
006bd8: push   0xc5714
006bdd: call   0x4e980
006be2: add    esp,0x10
006be5: leave
006be6: ret
```

```c
/* 0x6bcc -- the transferred symbol list names this address setpal */
void UpdatePalette(void) {
  update_palette_range(palette /*0xc5714, = play+0x468*/, 0, 0xff, 0);   /* 0x4e980(pal,0,0xff,0) */
}
```

### 3.4.77 `palette` @0xc5714

- export index: **158**
- implementation address: **0xc5714**
- disassembly: 0 instructions (annotated)

```asm

```

```c
/* data export, not a function: registered at 0x1fe5b, pointer */
int palette[256];        /* 0xc5714 == play (0xc52ac) + 0x468, i.e. immediately after GameState */
```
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
