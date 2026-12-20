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
