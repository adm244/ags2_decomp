# 2.07–2.12 Decompilation & Tooling Audit (2026-12-20)

> **Verification boundary:** This environment is native ARM64 Android without
> DJGPP GCC 2.8.1 / x86_64 DOSBox-Staging. Python tooling edits are tested
> locally (`py_compile`, `disasm_coff.py`, `status_report.py --check`,
> `quality_check.py`). C/C++ source edits in `ags207/src`–`ags212/src` are
> **disassembly-verified** against the real `<version>/orig/ac.coff` images
> via `llvm-objdump` 21.1.8, and **must still pass `.github/workflows/ags-gate.yml`**
> (DJGPP 2.8.1 compile + normalized instruction match) before being counted as
> instruction-matched.

## 1. Tooling & CI Bugs Fixed (locally verified)

- **`.github/workflows/ags-gate.yml`**
  - Fixed single-quoted `'$AGS_DOSWORK'` / `'$AGS_TOOLCHAIN'` (prevented env var
    expansion) -> double-quoted `"$AGS_DOSWORK"` / `"$AGS_TOOLCHAIN"`.
  - Fixed `concurrency.group: ags-gate` -> `ags-gate-${{ inputs.version }}`
    (per `TRAPS 56`, so per-version gate runs do not serialize behind each other).
  - Fixed escaped `\\` line continuations in the `sweep.py` command and updated
    the version description to list all 9 measured trees (`2.06`–`2.50`).
- **`tools/status_report.py`**
  - Recorded the 4 tracked source trees that were marked `None`: `2.11`
    (`ags211`), `2.12` (`ags212`), `2.21` (`ags221`), `2.22` (`ags222`).
- **`tools/parasite_bulk.py`, `tools/parasite_ci.py`, `tools/probe_keyless.py`**
  - Applied `TRAPS 57` and `STRATEGY.md §6` fixes that had been documented but
    not yet landed in code:
    - Pollinations alias `openai-fast` (HTTP 400) -> `openai`.
    - Added browser `User-Agent` header (Groq Cloudflare 403 / error 1010).
    - Set `reasoning_effort: "none"` for `cerebras` and `nvidia` (prevents
      burning the whole completion budget on reasoning with empty content).
    - Capped `max_tokens` at `2048` for `groq` in `parasite_bulk.py` (8000 TPM).
    - Fixed `parasite_ci.py` double `/chat/completions` on
      `https://text.pollinations.ai/openai` and guarded against `KeyError` on
      missing/empty `message.content`.
- **`tools/disasm_coff.py`** (new; documented in `tools/README.md`)
  - DOSBox-free x86 COFF disassembler wrapping `llvm-objdump` on a temporary
    pruned copy of `<version>/orig/ac.coff` (never modifies originals).
  - Supports decimal and `0x`-hex symbol VMAs, direct call annotations, `.data`
    C-string annotations, `--duplicates <ver>`, and `--diff <v1> <v2> <symbol>`.

## 2. Disassembly-Verified Source Fixes (pending DJGPP 2.8.1 CI gate)

### Critical regression removed across `2.07`, `2.10`, `2.11`, `2.12`

- **`write_int3` / `read_int3` removed** from `ags207/src/ac.cpp`,
  `ags210/src/ac.cpp`, `ags211/src/ac.cpp`, `ags212/src/ac.cpp`.
  - Disassembly of `ags207/orig/ac.coff` (`0x134b8`–`0x13611`) and
    `ags210/orig/ac.coff` (`0x14524`–`0x145ad`) proves `FileWrite`, `FileRead`,
    `FileWriteInt`, and `FileReadInt` all call `putw`/`getw` directly
    (`0xa3568`/`0xa3738` in 2.07, `0xa68b4`/`0xa6910` in 2.10).

### `ags207/src` fixes targeting `research/targets_gate_207.json` (39 mismatches)

| File | Symbol(s) | Measured evidence in `ags207/orig/ac.coff` |
|---|---|---|
| `Clib32.cpp` | `clibfilesize`, `cliboffset` | `MAX_FILES` 80 -> 200 (`0x24ea5`/`0x24f4d`: `filesizes` at `+0x328`, `filenames` at `+0x8`, `(0x328-0x8)/4 = 200`) |
| `acsetup.cpp` | `setupmain` | `MIDIDRVNO` 8 -> 9 (`0x22fb8`: `push 0x9`); `0xd67c0[8]` = `"Software wavetable synth"`, `0xd67e4[8]` = `0x44494749` (`MIDI_DIGMID`) |
| `wgt2allg.h` | `wgettextwidth`, `wgettextheight` | Added `wtext_multiply` (`0xb54ac`, init `1`); return scaled at `0x222b`/`0x22c3` (`imul edx,[0xb54ac]`) |
| `wgt2allg.h` | `wremap` | Loop starts at `jj = 0` instead of `1` (`0x23e6`: `mov [ebp-0x4], 0x0`) |
| `acroom.h` | `GUIMain`, `GUIButton` | Measured `GUIMain::popup` (`+0x40`), `GUIMain::on` (`+0x90`), total size preserved (`0x184`); minimal `GUIButton` (`flags +0x00`, `leftclick +0x74`, `lclickdata +0x7c`) |
| `ac.cpp` | `RemoveWalkableArea`, `RestoreWalkableArea` | `||` -> `|` (bitwise OR matches `or al, dl`) |
| `ac.cpp` | `enable_cursor_mode`, `disable_cursor_mode` | Rewritten to scan `guis[uu].controls[ww]` for `GOBJ_BUTTON` (`1`), `leftclick == IBACT_SETMODE`, `lclickdata == modd`, toggling `GUIF_DISABLED` (`0x04`) (`0x9dc8`–`0xa08c`) |
| `ac.cpp` | `fix_player_sprite` | `useloop = -1` -> `useloop = 0` (`0xac7e`) |
| `ac.cpp` | `LoseInventory` | `||`/`&&` -> `|`/`&`, operand order `what==playerchar->activeinv`, `<=0` (`0x10ff8`–`0x11098`) |
| `ac.cpp` | `SetMusicMasterVolume`, `SetSoundVolume` | `||` -> `|` (`0x12fc4`, `0x1303a`) |
| `ac.cpp` | `FileWrite`, `FileRead`, `FileWriteInt`, `FileReadInt` | Direct `putw`/`getw`, no `int chkk` local (`0x134b8`–`0x13611`) |
| `ac.cpp` | `InterfaceOn`, `InterfaceOff` | 0-based `guis[ifn]` with `POPUP_SCRIPT`/`POPUP_MOUSEY` handling (`0x13638`–`0x13851`) |
| `ac.cpp` | `NewRoomEx` | Removed `<320`/`<200` upper bounds; error string `"(x/y was <0)"` (`0x13b40`–`0x13b8f`) |
| `ac.cpp` | `ShakeScreen` | `rest(50)` -> `delay(50)` (`0x13e9e`), `if ((hh % 2)==0)` (`0x13ea6`) |
| `ac.cpp` | `FaceLocation` | Added missing `else useloop=0;` (`0x14910`) |

### Cross-version reuse verified by `disasm_coff.py --diff ags207 ags210`

- `FileReadInt`: **IDENTICAL (normalized)** (22 insns)
- `InterfaceOn`: **IDENTICAL (normalized)** (73 insns)
- `wremap`: **IDENTICAL (normalized)** (121 insns)

## 3. Documented Next Steps (not guessed)

- **Duplicate/misnamed symbols in `ac_symbols.txt`** (detected via `disasm_coff.py --duplicates`):
  - `ags207` has 16 duplicate names (`ags210`: 11, `ags220`: 10, `ags250`: 2).
  - `GetLanguageString` in `ags207`: `0x14bec..0x14c3d` is the real function (`"[language string error]"`); `0x23a54..0x23aa5` is an unrelated entry misnamed `GetLanguageString`.
  - `DisplaySpeech` in `ags207`: `0xeeec..0xf5de` is internal 3-arg `_displayspeech`; `0xf6a4..0xf6dc` is the 2-arg script wrapper `DisplaySpeech(chid, texx)`.
- **`is_pos_in_sprite` / `check_click_on_object` (`ags207`)**: gained a 6th parameter `force_pixel` (`[ebp+0x1c]`). `check_click_on_object` passes `0` (`0x11c9f`). The second caller at `0x12140` (`is_pos_on_character`) passes `word ptr [edi+edx+0x36c] != 0` (`0x120fa`); derive that struct field before editing the signature.
- **`printchar` (`ags207/src/wgt2allg.h`)**: uses `wtext_multiply` (`0xb54ac`) for `rectfill` scaling, `x`/`y` advance, and return value (`0x20a8`–`0x21a5`).
- **`quit` (`ags207/src/ac.cpp`)**: replaces `system("del ~ac*.tmp")` with a `findfirst("~ac*.tmp", &ff, 0x20)` / `findnext` loop (`0xd70f`–`0xd763`) followed by `remove("agssave.999")` (`0xd764`).
- **`post_script_cleanup` (`ags207/src/ac.cpp`)**: moves `inside_script--` (`0x76d0`) right after `if (scErrorNo) quit(scErrorMsg)` and dispatches `request_func[0] == 'u'` via `run_text_script_2iparam` (`0x771e`–`0x7758`).
- **`ags250/src/ac.cpp`**: raw-address draft bodies remain in lines ~4590–5424 (e.g., `*(int *)0x181c04`, `putw(0xc0298, f)`).
