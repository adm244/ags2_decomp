## 4. Library boundaries — third-party code NOT to reconstruct

**Standing rule (from `CLAUDE.md`, section Third-party library scope):** once a function is confirmed to belong to a statically-linked third-party library, do NOT chase that library own internal helpers (functions called only by other functions of the same library). A ScummVM-style reimplementation replaces the WHOLE library with its own equivalent or a modern port wholesale. What IS worth recording from the third-party side is only:

- the **public API surface actually called from AGS/game code** (e.g. `load_mod`, `play_mod`, `stop_midi`) — that defines what the replacement must provide;
- the **AGS-side struct fields that hold library return values, handles or parameters** (e.g. `GameState.music_repeat`, `RoomStruct.ebscene[]`) — those are AGS data.

When a function is confirmed library-internal, the instruction is to leave it unnamed (or leave its FLIRT name) and record only the boundary fact in `reversing/notes/third-party-library-identification.md`.

### 4.1 Where the libraries live (address clusters)

The code section spans `.text` virtual 0x401000, size 0xAC000 (i.e. 0x401000–0x4AD000) per `rob_blanc_1.asm` header (Section 1, line 720: `; Section 1. (virtual address 00001000)`). Libraries were linked as separate objects in object order, so each library occupies one or more **clusters**, not a single exclusive range; AGS code is interleaved in some clusters. The ranges below are the min–max addresses of **confirmed library records in `matches.json`** (address = the `sub_XXXXXX` suffix in `asm_name`); they are indicative, not a partition.

| library | confirmed records | min addr | max addr | comment |
|---|---:|---|---|---|
| FLIRT-named / unattributed library | 112 | 0x423ec0 | 0x477b80 | usually FLIRT-identified CRT/Allegro/FreeType symbols with no per-file match (fclose, malloc, install_allegro, load_wav, FT_* ...); a few unattributed sub_ functions are also here |
| Allegro | 107 | 0x40347f | 0x47d720 | Allegro 4.x (win* drivers, sound, unicode, config, fixed-point and inline wrappers) — interleaved with AGS code in the 0x42–0x43 range |
| ALMP3 | 22 | 0x47e730 | 0x4818c0 | MP3 playback — 0x47Exxx–0x47Fxxx plus its mpg123-derived decoder at 0x4818xx |
| libcda | 17 | 0x4342a2 | 0x43454f | CD audio wrapper (libcdaWin.C) — 0x4342–0x4345 |
| JGMOD | 13 | 0x47adb0 | 0x47da80 | tracker music (MOD/XM/S3M/IT/native) — linked as one block 0x477xxx–0x47Dxxx |
| alfont | 5 | 0x48af50 | 0x48b330 | TrueType font wrapper + FreeType (FT_* FLIRT names) — 0x48A–0x48Cxxx |

Plus the FLIRT-identified CRT/Allegro symbols that never had a `sub_` address in `matches.json` (106 records whose `asm_name` is already a symbol: `fclose`, `fread`, `malloc`, `bitmap_color_depth`, `install_allegro`, `load_wav`, `install_keyboard`, `FT_Outline_Decompose`, ...). These are library/CRT internals per the rule above — do not reconstruct them.

### 4.2 Library identification status (per `reversing/notes/third-party-library-identification.md`)

- **Allegro**: linked. Reference trees in the repo: `Engine/libsrc/allegro-4.2.2/` (full upstream), `Engine/libsrc/allegro-4.2.2-agspatch/` (AGS-patched Windows-only files), and `Engine/libsrc/allegro-4.0.2/` (released 2002-07-03, 18 days before the binary link date; the closest available). NOTE: `GFX_VTABLE` does not match either 4.2.2 or 4.0.2 byte-perfectly (the linked build is most likely a WIP/CVS snapshot between March–August 2002); `PACKFILE` matches 4.0.2 exactly (`hndl@0x00/flags@0x04/buf_pos@0x08/buf_size@0x0C/todo@0x10`), resolving the earlier 4.2.2 `+0x1C` mismatch. See the note own section Real source added for Allegro/JGMOD/ALMP3.
- **JGMOD**: linked (MOD/XM/S3M/IT/native tracker player; source now at `Engine/libsrc/jgmod/`). Public API called directly from AGS/game code in this build: `load_mod`, `play_mod`, `stop_mod`, `install_mod`, `remove_mod`. Formal 8-format detection cascade inside `load_mod` (JGMOD-native, IT, S3M, MOD, XM, two unidentified pairs, fallback). No source existed in the repo when first identified — its identity came from its own error strings ("JGMOD : ...").
- **ALMP3 2.0.5**: linked (MP3 via mpg123-derived decoder). Public API in the binary: `almp3_create_mp3`, `almp3_play_ex_mp3`, `almp3_stop_mp3`, `almp3_destroy_mp3`, `almp3_adjust_mp3`, `almp3_is_playing_mp3`, `almp3_poll_mp3`, `almp3_seek_abs_*`, plus the MP3STREAM family (`almp3_create_mp3stream`, `almp3_play_ex_mp3stream`, ...). One open lead: an ALMP3-namespace function called with 6 args — see note.
- **libcda 0.4**: linked (`libcdaWin.C`, 199 lines). All `cd_*` wrappers matched; `cd_play` still had no function boundary at last write-up (open).
- **alfont + FreeType**: linked (no alfont source tree in the repo; FLIRT names `FT_*` prove FreeType; `alfont_set_font_size`, `alfont_load_font_from_mem`, `alfont_text_mode`, `alfont_get_font_height`, `alfont_text_length` are matched by evidence).
- **apeg 1.2.1**: CONFIRMED NOT LINKED (ruled out; zero "mpeg"/"apeg" strings; video is DirectShow via `Engine/acwavi.cpp`). Do not look for apeg in this binary.
- **dumb-0.9.2**: CONFIRMED NOT LINKED (released 2 April 2003, seven months AFTER the binary link date — chronologically impossible; the XM cluster was JGMOD all along).
- **aastr-0.1.1 / hq2x**: no positive evidence of use; both have zero string literals so string matching can never find them; for aastr the only use-site flag ("antialias") is absent from the binary. Low priority / likely absent.

### 4.3 Confirmed library functions (the boundary list)

These `matches.json` records are library code. Keep them for identifying a call site; do NOT reconstruct their bodies. Rows are grouped by library group as above.

#### FLIRT-named / unattributed library

| name | asm | conf | source |
|---|---|---|---|
| `__alldiv` | = | high |  |
| `__allmul` | = | high |  |
| `__alloca_probe` | = | high |  |
| `__allshr` | = | high |  |
| `__aulldiv` | = | high |  |
| `__aullrem` | = | high |  |
| `__aullshr` | = | high |  |
| `__onexit` | = | high |  |
| `abs` | = | high |  |
| `allegro_exit` | = | high |  |
| `allocate_voice` | = | high |  |
| `atoi` | = | high |  |
| `bitmap_color_depth` | = | high |  |
| `bitmap_mask_color` | = | high |  |
| `blit` | = | high |  |
| `calloc` | = | high |  |
| `clear_to_color` | = | high |  |
| `create_bitmap` | = | high |  |
| `create_bitmap_ex` | = | high |  |
| `create_rgb_table` | = | high |  |
| `destroy_bitmap` | = | high |  |
| `DirectInputCreateA` | = | high |  |
| `do_arc` | = | high |  |
| `do_ellipse` | = | high |  |
| `do_line` | = | high |  |
| `exit` | = | high |  |
| `fade_interpolate` | `sub_43C8A0` | high |  |
| `fclose` | = | high |  |
| `fgetc` | = | high |  |
| `fopen` | = | high |  |
| `fputc` | = | high |  |
| `fread` | = | high |  |
| `free` | = | high |  |
| `fseek` | = | high |  |
| `ft_alloc` | = | high |  |
| `FT_Done_FreeType` | = | high |  |
| `FT_Done_Library` | = | high |  |
| `FT_Done_Memory` | = | high |  |
| `ft_free` | = | high |  |
| `FT_Init_FreeType` | = | high |  |
| `FT_New_Library` | = | high |  |
| `FT_Outline_Decompose` | = | high |  |
| `ft_realloc` | = | high |  |
| `ftell` | = | high |  |
| `fwrite` | = | high |  |
| `get_palette` | `sub_43C840` | high |  |
| `get_palette_range` | `sub_43C860` | high |  |
| `get_rle_sprite` | = | high |  |
| `getenv` | = | high |  |
| `getpixel` | `sub_423F20` | high |  |
| `install_int_ex` | = | high |  |
| `install_keyboard` | = | high |  |
| `install_mod` | `init_mod_player` | high | Engine/acsound.cpp (2011's own thin wrapper); real body is JGMOD's own install_mod() |
| `install_mouse` | = | high |  |
| `install_sound` | = | high |  |
| `install_sound_input` | = | high |  |
| `install_timer` | = | high |  |
| `isalnum` | = | high |  |
| `line` | = | high |  |
| `load_lbm` | = | high |  |
| `load_pcx` | = | high |  |
| `load_tga` | = | high |  |
| `load_voc` | = | high |  |
| `load_wav` | = | high |  |
| `longjmp` | = | high |  |
| `makecol_depth` | `sub_4395A0` | high |  |
| `malloc` | = | high |  |
| `memcpy` | = | high |  |
| `memmove` | = | high |  |
| `memset` | = | high |  |
| `midi_seek` | = | high |  |
| `poll_keyboard` | = | high |  |
| `poll_mouse` | `sub_457910` | high |  |
| `polygon` | = | high |  |
| `position_mouse` | `sub_4577C0` | high |  |
| `printf` | = | high | dumb-0.9.2/IT/XMEFFECT.C |
| `putpixel` | `sub_423EC0` | high |  |
| `qsort` | = | high |  |
| `rand` | = | high |  |
| `realloc` | = | high |  |
| `rectfill` | `sub_423EF0` | high |  |
| `remove_mod` | `sub_477B80` | high |  |
| `remove_sound` | = | high |  |
| `reserve_voices` | = | high |  |
| `save_bmp` | = | high |  |
| `save_pcx` | = | high |  |
| `save_tga` | = | high |  |
| `set_close_button_callback` | = | high |  |
| `set_config_string` | = | high |  |
| `set_gfx_mode` | = | high |  |
| `set_mouse_range` | `sub_457850` | high |  |
| `set_palette_range` | = | high |  |
| `set_uformat` | = | high |  |
| `set_volume` | = | high |  |
| `set_volume_per_voice` | = | high |  |
| `sqrt` | = | high |  |
| `srand` | = | high |  |
| `strcat` | = | high |  |
| `strchr` | = | high |  |
| `strcmp` | = | high |  |
| `strcpy` | = | high |  |
| `strlen` | = | high |  |
| `strncmp` | = | high |  |
| `strncpy` | = | high |  |
| `strpbrk` | = | high |  |
| `strrchr` | = | high |  |
| `strstr` | = | high |  |
| `tmpnam` | = | high |  |
| `toupper` | = | high |  |
| `update_sweeps` | = | high |  |
| `utolower` | = | high |  |
| `utoupper` | = | high |  |

#### Allegro

| name | asm | conf | source |
|---|---|---|---|
| `_dummy_init` | `sub_443360` | high | allegro-4.2.2/src/sound.c |
| `_get_vtable` | `sub_434F00` | medium | allegro-4.2.2 |
| `_remove_exit_func` | `sub_4345B0` | high | allegro-4.2.2/src/allegro.c |
| `_rgb_scale_5` | `dword_4BCEF8` | high | allegro-4.2.2 |
| `_rgb_scale_6` | `dword_4BCF78` | high | allegro-4.2.2 |
| `_soft_floodfill` | `sub_44C9C0` | high | allegro-4.2.2/src/flood.c |
| `_sort_out_getc` | `sub_42FC67` | medium | allegro-4.0.2/src/file.c |
| `_WinMain` | `sub_455980` | high | allegro-4.2.2/src/win/wsystem.c |
| `acquire_bitmap` | `sub_425250` | high | allegro-4.2.2/include/allegro/gfx.h |
| `adjust_sample` | `sub_444B80` | high | allegro-4.2.2/src/sound.c |
| `al_assert` | `sub_434970` | high | allegro-4.2.2/src/allegro.c |
| `al_findclose` | `sub_41A3B4` | high | allegro-4.2.2/src/win/wfile.c |
| `al_findfirst` | `sub_41A356` | high | allegro-4.2.2/src/win/wfile.c |
| `al_findnext` | `sub_41A3DA` | high | allegro-4.2.2/src/win/wfile.c |
| `al_trace` | `sub_434B20` | high | allegro-4.2.2/src/allegro.c |
| `bestfit_color` | `sub_439B40` | high | allegro-4.0.2/src/color.c |
| `bestfit_init` | `sub_439BF0` | high | allegro-4.0.2/src/color.c |
| `bmp_bpp` | `sub_40347F` | high | allegro-4.2.2/include/allegro/gfx.h |
| `circlefill` | = | high | allegro-4.2.2 (genuine public Allegro API, called from AC.CPP) |
| `clear_2` | `sub_428DE0` | high | allegro-4.2.2/include/allegro/gfx.h |
| `clear_to_color_2` | `sub_43C400` | high | allegro-4.2.2/include/allegro/gfx.h |
| `create_directx_window` | `sub_43BF20` | high | allegro-4.2.2-agspatch/win/wwnd.c |
| `create_light_table` | `sub_43AFB0` | high | allegro-4.2.2/include/allegro/color.h |
| `create_sub_bitmap` | `sub_435C10` | high | allegro-4.2.2/include/allegro/gfx.h |
| `deallocate_voice` | `sub_444F30` | medium | allegro-4.2.2 |
| `debug_exit` | `sub_434AC0` | high | allegro-4.2.2/src/allegro.c |
| `destroy_midi` | `sub_44B130` | high | allegro-4.2.2 |
| `destroy_sample` | `sub_444AC0` | high | allegro-4.2.2/src/sound.c |
| `directx_wnd_proc` | `sub_43B9B0` | high | allegro-4.2.2-agspatch/win/wwnd.c |
| `draw_256_sprite` | `sub_425680` | high | allegro-4.2.2/include/allegro/gfx.h |
| `draw_lit_sprite` | `sub_425200` | high | allegro-4.2.2/include/allegro/gfx.h |
| `draw_sprite` | `sub_423E60` | high | allegro-4.2.2/include/allegro/gfx.h |
| `draw_sprite_h_flip` | `sub_4256B0` | high | allegro-4.2.2/include/allegro/gfx.h |
| `draw_sprite_v_flip` | `sub_425650` | high | allegro-4.2.2/include/allegro/gfx.h |
| `draw_trans_sprite` | `sub_425600` | high | allegro-4.0.2/include/allegro/inline/draw.inl |
| `fix__operator_int` | `sub_433F80` | high | allegro-4.2.2/include/allegro/fix.h |
| `fix__sqrt` | `sub_433FA0` | high | allegro-4.2.2/include/allegro/inline/fix.inl |
| `fixatan` | `sub_457D60` | medium | allegro-4.2.2 |
| `fixcos` | `sub_433E80` | high | allegro-4.2.2/include/allegro/inline/fmaths.inl |
| `fixdiv` | `sub_433E20` | high | allegro-4.2.2 |
| `fixfloor` | `sub_4255D0` | high | allegro-4.2.2/include/allegro/inline/fmaths.inl |
| `fixsin` | `sub_433EA0` | high | allegro-4.2.2/include/allegro/inline/fmaths.inl |
| `fixsqrt` | `sub_45813C` | high | allegro-4.2.2/src/math.c |
| `fixtof` | `sub_425710` | high | allegro-4.2.2/include/allegro/inline/fmaths.inl |
| `fixtoi` | `sub_4255B0` | high | allegro-4.2.2/include/allegro/inline/fmaths.inl |
| `get_config_argv` | `sub_460AB0` | medium | allegro-4.2.2/src/config.c |
| `get_config_int` | `sub_460820` | high | allegro-4.2.2/src/config.c |
| `get_config_string` | `sub_460620` | medium | allegro-4.2.2/src/config.c |
| `get_config_text` | `sub_461370` | high | allegro-4.2.2/src/config.c |
| `get_dx_ver` | `sub_46AB30` | high | allegro-4.2.2/src/win/wdxver.c |
| `get_extension` | `sub_42D018` | high | allegro-4.2.2/src/file.c |
| `getr16` | `sub_425310` | high | allegro-4.2.2 |
| `gfx_directx_create_system_bitmap` | `sub_456210` | medium | allegro-4.2.2/src/win/wddbmp.c |
| `init_directx_ovl` | `sub_46E820` | high | allegro-4.2.2/src/win/wddovl.c |
| `init_directx_win` | `sub_46EF10` | high | allegro-4.2.2/src/win/wddwin.c |
| `init_directx_window` | `sub_43B890` | high | allegro-4.2.2-agspatch/win/wwnd.c |
| `install_allegro` | = | high | allegro-4.2.2 (genuine public Allegro API, called from AC.CPP) |
| `itofix` | `sub_433E10` | high | allegro-4.2.2/include/allegro/inline/fmaths.inl |
| `keyboard_needs_poll` | `sub_4464A0` | high | allegro-4.2.2/src/keyboard.c |
| `load_midi` | `sub_44AFC0` | high | allegro-4.2.2 |
| `load_sample` | `sub_4444C0` | high | allegro-4.2.2 |
| `makecol15` | `sub_4251C0` | high | allegro-4.2.2 |
| `midi_init` | `sub_44B410` | high | allegro-4.2.2/src/midi.c |
| `midi_lock_mem` | `nullsub_11` | medium | allegro-4.2.2/src/midi.c |
| `mouse_directx_init` | `sub_464A30` | high | allegro-4.2.2-agspatch/win/wmouse.c |
| `need_uconvert` | `sub_452560` | high | allegro-4.2.2/src/unicode.c |
| `pack_fclose` | `sub_42EE9A` | high | allegro-4.2.2/src/file.c |
| `pack_fopen` | `sub_408E49` | high | allegro-4.2.2/src/file.c |
| `pack_fread` | `sub_42F8FC` | high | allegro-4.2.2/src/file.c |
| `pack_fseek` | `sub_42F43B` | medium | allegro-4.0.2/src/file.c |
| `pack_getc` | `sub_47D720` | high | allegro-4.0.2/include/allegro/inline/file.inl |
| `play_audio_stream` | `sub_443050` | high | allegro-4.0.2/src/stream.c |
| `play_fli` | `sub_449B10` | high | allegro-4.2.2/include/allegro/fli.h |
| `play_midi` | `sub_44B580` | high | allegro-4.2.2 |
| `play_sample` | `sub_444AF0` | high | allegro-4.2.2 |
| `read_keyboard_config` | `sub_470340` | high | allegro-4.2.2/src/misc/pckeys.c |
| `read_sound_config` | `sub_443500` | high | allegro-4.2.2/src/sound.c |
| `register_datafile_object` | `sub_465CD0` | medium | allegro-4.2.2 |
| `release_bitmap` | `sub_425280` | high | allegro-4.2.2/include/allegro/gfx.h |
| `release_voice` | `sub_445050` | high | allegro-4.2.2/src/sound.c |
| `request_refresh_rate` | `sub_434CB0` | high | allegro-4.2.2/src/graphics.c |
| `save_bitmap` | `sub_449830` | high | allegro-4.2.2/src/readbmp.c |
| `set_clip` | `sub_4360D0` | high | allegro-4.2.2/include/allegro/gfx.h |
| `set_color_depth` | `sub_434DE0` | high | allegro-4.2.2 |
| `set_display_switch_mode` | `sub_44DB00` | high | allegro-4.2.2/src/dispsw.c |
| `set_palette` | `sub_43C460` | high | allegro-4.2.2/src/gfx.c |
| `set_trans_blender` | `sub_4492D0` | high | allegro-4.2.2/include/allegro/color.h |
| `shutdown_gfx` | `sub_435610` | high | allegro-4.2.2/src/graphics.c |
| `stop_audio_stream` | `sub_4431A0` | high | allegro-4.0.2/src/stream.c |
| `stop_midi` | `sub_44C610` | high | allegro-4.2.2 |
| `stop_sample` | `sub_444C00` | high | allegro-4.2.2/src/sound.c |
| `stretch_blit` | `sub_43E860` | medium-high | allegro-4.2.2/include/allegro/gfx.h |
| `sys_directx_init` | `sub_455490` | high | allegro-4.2.2/src/win/wsystem.c |
| `triangle` | `sub_43E7D0` | high | allegro-4.2.2 |
| `uconvert` | `sub_452700` | high | allegro-4.2.2/src/unicode.c |
| `ugetat` | `sub_4527D0` | high | allegro-4.2.2/src/unicode.c |
| `uoffset` | `sub_452770` | high | allegro-4.2.2/src/unicode.c |
| `ustrlen` | `sub_453DA0` | high | allegro-4.2.2/src/unicode.c |
| `ustrsize` | `sub_453C60` | high | allegro-4.2.2/src/unicode.c |
| `ustrtol` | `sub_4543D0` | medium | allegro-4.2.2/src/unicode.c |
| `voice_get_position` | `sub_445140` | high | allegro-4.2.2/src/sound.c |
| `voice_set_pan` | `sub_445560` | high | allegro-4.2.2/src/sound.c |
| `voice_set_playmode` | `sub_4451A0` | high | allegro-4.2.2/src/sound.c |
| `voice_set_volume` | `sub_445260` | high | allegro-4.2.2/src/sound.c |
| `voice_start` | `sub_445070` | high | allegro-4.2.2/src/sound.c |
| `wnd_thread_proc` | `StartAddress` | high | allegro-4.2.2-agspatch/win/wwnd.c |
| `yield_timeslice` | `sub_425720` | high | allegro-4.2.2/include/allegro/alcompat.h |

#### ALMP3

| name | asm | conf | source |
|---|---|---|---|
| `almp3_adjust_mp3` | `sub_47EC70` | high | almp3-2.0.5/src/almp3.c |
| `almp3_adjust_mp3stream` | `sub_47F650` | high | almp3-2.0.5/include/almp3.h |
| `almp3_create_mp3stream` | `sub_47ED10` | high | almp3-2.0.5 |
| `almp3_destroy_mp3` | `sub_47E760` | high | almp3-2.0.5/src/almp3.c |
| `almp3_destroy_mp3stream` | `sub_47F0D0` | high | almp3-2.0.5/include/almp3.h |
| `almp3_free_mp3stream_buffer` | `sub_47F5E0` | high | almp3-2.0.5/include/almp3.h |
| `almp3_get_big_endian` | `sub_47E730` | high | almp3-2.0.5/src/almp3.c |
| `almp3_get_mp3stream_buffer` | `sub_47F5B0` | high | almp3-2.0.5/include/almp3.h |
| `almp3_get_msecs_per_frame_mp3` | `sub_47EC30` | high | almp3-2.0.5/src/almp3.c |
| `almp3_is_playing_mp3` | `sub_47ECC0` | high | almp3-2.0.5/src/almp3.c |
| `almp3_is_playing_mp3stream` | `sub_47F690` | high | almp3-2.0.5/src/almp3.c |
| `almp3_play_ex_mp3` | `sub_47E7A0` | high | almp3-2.0.5/src/almp3.c |
| `almp3_play_ex_mp3stream` | `sub_47F160` | high | almp3-2.0.5/src/almp3.c |
| `almp3_play_mp3stream` | `sub_47F130` | high | almp3-2.0.5/src/almp3.c |
| `almp3_poll_mp3` | `sub_47E990` | high | almp3-2.0.5/src/almp3.c |
| `almp3_poll_mp3stream` | `sub_47F2A0` | high | almp3-2.0.5/include/almp3.h |
| `almp3_seek_abs_frames_mp3` | `sub_47E900` | high | almp3-2.0.5/src/almp3.c |
| `almp3_seek_abs_msecs_mp3` | `sub_47E970` | high | almp3-2.0.5/src/almp3.c |
| `almp3_stop_mp3` | `sub_47E890` | high | almp3-2.0.5/src/almp3.c |
| `almp3_stop_mp3stream` | `sub_47F250` | high | almp3-2.0.5/include/almp3.h |
| `decodeMP3` | `sub_4818C0` | medium | almp3-2.0.5/decoder/interface.c |
| `ExitMP3` | `sub_4818A0` | medium | almp3-2.0.5/decoder/interface.c |

#### libcda

| name | asm | conf | source |
|---|---|---|---|
| `cd_close` | `sub_43454F` | high | libcda-0.4/libcdaWin.C |
| `cd_current_track` | `sub_434388` | high | libcda-0.4/libcdaWin.C |
| `cd_eject` | `sub_434533` | high | libcda-0.4/libcdaWin.C |
| `cd_exit` | `sub_4342A2` | high | libcda-0.4/libcdaWin.C |
| `cd_get_tracks` | `sub_434480` | high | libcda-0.4/libcdaWin.C |
| `cd_get_volume` | `sub_43450B` | high | libcda-0.4/libcdaWin.C |
| `cd_init` | = | high | libcda-0.4/libcdaWin.C |
| `cd_is_audio` | `sub_4344D5` | high | libcda-0.4/libcdaWin.C |
| `cd_is_paused` | `sub_43445A` | high | libcda-0.4/libcdaWin.C |
| `cd_pause` | `sub_4343DA` | high | libcda-0.4/libcdaWin.C |
| `cd_play_from` | `sub_434361` | high | libcda-0.4/libcdaWin.C |
| `cd_play_range` | `sub_434318` | high | libcda-0.4/libcdaWin.C |
| `cd_resume` | `sub_43440A` | high | libcda-0.4/libcdaWin.C |
| `cd_set_volume` | `sub_43452E` | high | libcda-0.4/libcdaWin.C |
| `cd_stop` | `sub_434464` | high | libcda-0.4/libcdaWin.C |
| `command` | = | high | libcda-0.4/libcdaWin.C |
| `lengthof` | `sub_4342FD` | high | libcda-0.4/libcdaWin.C |

#### JGMOD

| name | asm | conf | source |
|---|---|---|---|
| `detect_m15` | `sub_47B2B0` | high | jgmod/load_mod.c |
| `detect_unreal_s3m` | `sub_47B410` | high | jgmod/load_s3m.c |
| `jgmod_calloc` | `sub_47B360` | high | jgmod/load_mod.c |
| `jgmod_fopen` | `sub_47D670` | high | jgmod/file_io.c |
| `jgmod_fread` | `sub_47D700` | high | jgmod/file_io.c |
| `jgmod_fseek` | `sub_47D6A0` | high | jgmod/file_io.c |
| `jgmod_igetl` | `sub_47D840` | high | jgmod/file_io.c |
| `jgmod_igetw` | `sub_47D800` | high | jgmod/file_io.c |
| `jgmod_skip` | `sub_47D6E0` | high | jgmod/file_io.c |
| `load_it` | `sub_47D5D0` | high | jgmod/load_it.c |
| `load_jgm` | `sub_47DA80` | high | jgmod/load_jgm.c |
| `load_m` | `sub_47ADB0` | high | jgmod/load_mod.c |
| `load_s3m` | `sub_47B710` | high | jgmod/load_s3m.c |

#### alfont

| name | asm | conf | source |
|---|---|---|---|
| `alfont_get_font_height` | `sub_48B320` | medium |  |
| `alfont_load_font_from_mem` | `sub_48B020` | medium |  |
| `alfont_set_font_size` | `sub_48AF50` | medium |  |
| `alfont_text_length` | `sub_48B330` | medium-high |  |
| `alfont_text_mode` | `sub_48B0F0` | medium-high |  |
