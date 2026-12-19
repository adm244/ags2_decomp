# AGS 2.06 source delta - measured evidence

Everything here is derived from the 2.06 image (`unpacked/ags-206/ac.coff`, a DJGPP
COFF normalised from the djp-packed original). Nothing is inferred from later
versions except where explicitly marked.

## 1. Anchor addresses

| symbol | 2.05 | 2.06 | how it was found |
|---|---|---|---|
| `play` (GameState) | 0xc12e0 | **0xc24e8** | the export registration that pushes `gs_globals` pushes `play+0x14`; `globalvars[]` is at GameState+0x14 |
| `game` (GameStruct) | - | **0xb67d0** | `game.options[0]` is loaded by the game-start init (movsx from 0xb67ee) and `game.numcharacters` is 0xb8e08 |
| `game.options[]` | - | **0xb67ee** | `play.debug_mode = game.options[OPT_DEBUGMODE]` at 0x1b854 |
| `thisroom.num_bscenes` | - | 0xb67b4 | upper bound in `SetBackgroundFrame` |
| `quit` | 0xd4ac | 0xd4ac | transferred symbol |
| `set_mouse_cursor` | - | 0x94c4 | transferred symbol |
| `set_default_cursor` | - | 0x955c | transferred symbol |
| `do_main_cycle` | - | 0x18c7c | transferred symbol |
| `main_loop_until` | - | 0x8c30 | transferred symbol |
| `my_fade_in` | - | 0x7700 | transferred symbol |
| `FadeOut` | - | 0x76e8 | transferred symbol |
| `set_pallete_range` | - | 0x40cf4 | identified by body (vtable dispatch + palette range loop) |
| `black_pallete` | - | 0x107e3c | the palette argument of `FadeOut`/`my_fade_in` |
| `screen` | - | 0xc247c | xrefs from `vga256`, `printchar`, `write_screen` |

## 2. GameState

The 2.06 layout is the 2.05 layout **unchanged**, with five additions. The earlier
working assumption that `globalvars` had moved to +0x10c was wrong: `gs_globals` is
still registered at `play+0x14`.

| offset | field | evidence |
|---|---|---|
| +0x00 | `score` | unchanged from 2.05 |
| +0x04 | `usedmode` | unchanged |
| +0x08 | `disabled_user_interface` | unchanged; `DisableInterface`/`EnableInterface` |
| +0x0C | `gscript_timer` | unchanged |
| +0x10 | `debug_mode` | unchanged |
| +0x14 | `globalvars[50]` | `gs_globals` export |
| +0xDC | `messagetime` | unchanged |
| +0xE0 | `usedinv` | unchanged |
| +0xE4..+0xF0 | `inv_top,inv_numdisp,inv_numorder,inv_numinline` | unchanged |
| +0xF4 | `text_speed` | unchanged |
| +0xF8 | `bg_frame` | `SetBackgroundFrame` writes it |
| +0xFC | `bg_anim_delay` | unchanged |
| **+0x100** | **`wait_counter`** (new) | `Wait()` stores `n` here and passes `&play+0x100` to `do_main_cycle`; `mainloop` decrements it at 0x1897a |
| **+0x104** | **`no_fade`** (new) | gates the room-change fade; loaded with `movsx` from `game.options[19]` |
| **+0x108** | **`bg_frame_locked`** (new) | `SetBackgroundFrame` sets it to 0/1; `mainloop` skips the background animation when non-zero |
| **+0x10C** | **`globalscriptvars[100]`** (new) | `SetGlobalInt`/`GetGlobalInt`; bounds 0..99; the array ends exactly at +0x29C |
| **+0x29C** | `inv_order[100]` (moved from +0x100) | `draw_interface` indexes it here via a base register, the same access shape 2.05 used at +0x100 |

`MAXGSVALUES` is 100 (the `cmp dword [arg],0x63; setnle` bound in both accessors).

## 3. New script exports

Registration order is alphabetical; the seven new names slot in as follows.

| export | address | quit strings (verbatim) |
|---|---|---|
| `AreCharObjColliding` | 0x104b4 | `!AreCharObjColliding: invalid object number` / `!AreCharObjColliding: invalid character` |
| `DisableInterface` | 0x12e4c | - |
| `EnableInterface` | 0x12e64 | - |
| `GetGlobalInt` | 0x13df8 | `!GetGlobalInt: invalid index` |
| `SetBackgroundFrame` | 0x13e74 | `!SetBackgrondFrame: invalid frame number specified` (sic - AGS's own typo) |
| `SetGlobalInt` | 0x13d98 | `!SetGlobalInt: invalid index` |
| `Wait` | 0x108ac | - |

`AreCharObjColliding` occupies 0x104b4-0x108ab (1016 bytes) and is fully transcribed
in `work/ags206/AreCharObjColliding.md`. Note that 2.06 validates **objid first, then
charid** (3.2.1 does the opposite), has **no** `objs[objid].on` test and **no**
`OPT_PIXPERFECT` pixel test.

## 4. Behavioural deltas

1. `save_room_data_segment()` no longer always calls `FadeOut(5)`:
   `no_fade==0` fades, `no_fade==1` clears the screen and slams the palette to
   `black_pallete` via `set_pallete_range(black_pallete,0,255,0)`.
2. `process_event()` `EV_FADEIN`: `no_fade==0` -> `my_fade_in(palette,5)`;
   `no_fade==1` -> `set_pallete_range(palette,0,255,0)`. Both paths then reload
   `play.no_fade` from `game.options[19]`.
3. `load_new_room()` gained `play.bg_frame=0; play.bg_frame_locked=0;` before
   `displayed_room=newnum`.
4. The game-start reset gained `play.bg_frame_locked=0` and `play.wait_counter=0`.
5. `mainloop()` only advances the animating background when
   `play.bg_frame_locked==0`, and decrements `play.wait_counter` while it is > 0.

## 5. Version banner

`ACI_VERSION_TEXT` is `"2.06.054"` - read directly out of `.text` at 0x15a36 and
0x18d72. It is exactly 8 bytes, matching the `fwrite(ACI_VERSION_TEXT,8,1,ooo)`
save-game header idiom.

## 6. Unresolved

- The **spelling** of the option constant at `game.options[19]` is not recoverable
  from the binary. `OPT_INSTANTCHANGE` is a provisional name; the **index 19 is
  measured**. 2.05 only used indices 0..12.
- `play.no_fade` is also written at 0xde55, in a function the symbol transfer did
  not name. Its role is probably the game-data load path, but it is not confirmed.
- `screen` (0xc247c) is identified by its xrefs, not by a symbol.
- `AreCharObjColliding`'s `chin->y - 5` literal and the `o1y - h1` lower bound
  differ from 3.2.1 (`-8`); the reason is not determined.
