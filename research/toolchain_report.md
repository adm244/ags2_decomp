# Toolchain and instruction-matching report: ags205 (DOS, DJGPP GCC 2.8.1)

Date: 2026-12-19
Scope: `/workspace/ags2_decomp` (left unmodified) and work copy `/workspace/work/ags205`.

## Result at a glance

- Working toolchain: DJGPP 2.01 + GCC 2.8.1 + binutils 2.7 (bnu27b) + GNU make 3.76.1, running inside headless DOSBox-Staging 0.83.1. It compiles `ags205/src/ac.cpp` to a 312,981-byte pe-i386 COFF object in ~15-25 s.
- Working harness: `make prepare` and `make diff OBJECT=AC.O SYMBOL=...` run on the host work copy; `llvm-objdump` 16.0.6 is installed on PATH and verified with `TOOLCHAIN=msvc`.
- Acceptance test: 4 functions were compared (`update_stuff`, `process_event`, `atexit_handler`, `is_valid_object`). **None produces an EMPTY raw diff.** After normalizing linkage artifacts (data addresses, jump/call target labels, bytes GNU objdump disassembles after `ret`), **all 4 functions are instruction-identical** to `orig/ac.coff`. The only real byte-level codegen difference found is the 2-byte alignment NOP: the original has `89 f6` (`mov esi,esi`), our binutils 2.7 assembler emits `8d 36` (`lea esi,[esi]`). Binutils 2.8.1 assembler reproduces the original encoding (tested).
- What remains broken: the literal `make DJGPP_DIR=<path>` flow from `docs/BUILD.MD` cannot run with the historical DOS toolchain as-is (Makefile.dj expects `i586-pc-msdosdjgpp-*` cross binaries and adds six GCC 4.x-only flags that GCC 2.8.1 rejects), and a full build of all sources + dependency libraries + final link to `bin/ac.exe` was not performed. See section 6.

## 1. Toolchain installed under /workspace/toolchain

| Path | Contents |
|------|----------|
| `/workspace/toolchain/djgpp` | DJGPP 2.01 development environment: `bin/gcc.exe`, `bin/gxx.exe` (copied to `g++.exe`), `lib/gcc-lib/djgpp/2.81/cc1.exe`, `cc1plus.exe`, `cc1obj.exe`; `bin/as.exe` and `bin/ld.exe` from `bnu27b.zip` (binutils 2.7); `bin/make.exe` (GNU Make 3.76.1); `bin/djp.exe` (djp 1.07); `lib/libstdcxx.a`, `lib/libgpp.a`; `lang/cxx/*` (184 C++ headers); `djgpp.env` line 10 = `+LFN=n`. |
| `/workspace/toolchain/djgpp281` | Copy of `djgpp` with `bin/as.exe` and `bin/ld.exe` replaced by binutils 2.8.1 (`bnu281b.zip`); used only for the NOP-encoding experiment in section 5.4. |
| `/workspace/toolchain/dosbox/dosbox-staging-linux-x86_64-0.83.1-8888e/` | DOSBox-Staging 0.83.1 Linux x86_64, run headless with `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy`. |
| `/workspace/toolchain/llvm16/` | LLVM 16.0.6 runtime + binaries extracted from Debian packages (`llvm-16-tools`, `llvm-16`, `libllvm16`). |
| `/workspace/toolchain/bin/llvm-objdump` | Wrapper script setting `LD_LIBRARY_PATH=/workspace/toolchain/llvm16/usr/lib/x86_64-linux-gnu` and execing `/workspace/toolchain/llvm16/usr/lib/llvm-16/bin/llvm-objdump`. Verified: `Debian LLVM version 16.0.6`. |
| `/workspace/toolchain/bin/less` | Non-interactive shim (`exec cat`) because `diff_symbol.sh` pipes its output through `less -RN` and `less` is not installed in the sandbox. |
| `/workspace/toolchain/build_ac.sh` | Script that mounts the toolchain and the version directory in DOSBox and compiles `src/ac.cpp` to `obj/AC.O`. |
| `/workspace/research/compare_fn.py` | Normalized instruction comparator used for diagnosis (data addresses to `ADDR`, jump/call targets to `TARGET`, NOP2 normalization). |

### 1.1 Versions actually executed

- C++ driver: `/workspace/toolchain/djgpp/bin/g++.exe` (identical copy of `gxx.exe`, md5 `e8f184808ed8f1d5081d65de3fa66d39`); `gxx.exe -dumpversion` -> `2.81`.
- C++ frontend: `lib/gcc-lib/djgpp/2.81/cc1plus.exe`; `strings` shows `2.8.1` (GCC 2.8.1).
- Assembler/linker: `bin/as.exe` md5 `86ff9b6c57d3f76521d381e6bb2c3aec` = entry `bin/as.exe` in `bnu27b.zip`; `ld.exe -v` -> `ld version 2.7 (with BFD 2.7)`.
- DJGPP runtime/dev: `djdev201.zip` (DJGPP 2.01); `djgpp.env` has `+LFN=n`.
- Build tool: `bin/make.exe` reports GNU Make 3.76.1.
- Host disassembler used by the harness: GNU objdump 2.40 (Debian). Optional `TOOLCHAIN=msvc` disassembler: llvm-objdump 16.0.6.

### 1.2 Provenance and download sources

Archives are kept in `/workspace/toolchain/dl/`. Confirmed working URLs:

| File | Source |
|------|--------|
| `bnu27b.zip` | `http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/bnu27b.zip` |
| `fil316b.zip` | `http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/fil316b.zip` |
| `mlp107b.zip` | `http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2misc/mlp107b.zip` |
| `csdpmi3b.zip` | `http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2misc/csdpmi3b.zip` |
| `gcc281b.zip` | `https://personalpages.surrey.ac.uk/r.bowden/C/dos-gcc/gcc281b.zip` |
| `djgpp201_scitech.exe` | `http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/scitech/djgpp.exe` (SciTech Wise installer, saved locally under this name) |
| `bnu281b.zip` | `http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/bnu281b.zip` |
| `dosbox-staging.tar.xz` | `https://github.com/dosbox-staging/dosbox-staging/releases/download/v0.83.1/dosbox-staging-linux-x86_64-v0.83.1.tar.xz` |
| `llvm-16-tools_16.0.6-15~deb12u1_amd64.deb`, `llvm-16_16.0.6-15~deb12u1_amd64.deb`, `libllvm16_16.0.6-15~deb12u1_amd64.deb` | `https://deb.debian.org/debian/pool/main/l/llvm-toolchain-16/` |

`djdev201.zip` is present in `/workspace/toolchain/dl/` and was unpacked into `djgpp/`; the mirror path `.../v2/djdev201.zip` now returns 404 (only `djdev203.zip` is listed), so the exact earlier URL is not reproducible from this mirror today.

Assembly of the tree (summary): unpack `djdev201.zip`, `bnu27b.zip`, `fil316b.zip`, `mlp107b.zip`, `csdpmi3b.zip`, `gcc281b.zip` into `djgpp/`; C++ components (`cc1plus.exe`, `libstdcxx.a`, `libgpp.a`, `gxx.exe`, `lang/cxx`, `new`/`exception` headers) came from the SciTech `djgpp.exe` installer because `gpp281b.zip` / `lgp2811b.zip` are no longer downloadable (404 on the mirror). The installer was unpacked with `exwise` (built from `https://github.com/lmop/exwise`), streams mapped through its `script.bin`, and then the official archives were overlaid. The 2048-byte `bin/g++.exe` stub from the installer was replaced by `cp bin/gxx.exe bin/g++.exe` and `cp bin/gcc.exe bin/cc.exe`.

## 2. Build commands

### 2.1 Work copy preparation (repo is not modified)

```sh
cp -a /workspace/ags2_decomp/ags205 /workspace/work/ags205
cd /workspace/work/ags205 && make prepare
# ac.cpp needs the dependency headers that the repo build normally copies into inc/:
cp deps/allegro/allegro.h inc/
cp deps/seer/seer.h inc/
cp deps/libamp/src/libamp.h inc/
cp deps/jgmod/src/jgmod.h inc/
```

### 2.2 Compile `src/ac.cpp` with the original compiler

```sh
/workspace/toolchain/build_ac.sh /workspace/work/ags205
# -> /workspace/work/ags205/obj/AC.O, 312981 bytes
```

Equivalent raw DOSBox invocation (also the body of `build_ac.sh`; batch file must have an 8.3 name, hence `mkac.bat`):

```bat
@echo off
set PATH=C:\BIN
set DJGPP=C:\DJGPP.ENV
C:\BIN\GXX.EXE -c -W -Wall -Wno-unused -Wno-write-strings -Wno-sign-compare -Wno-char-subscripts -Iinc -Isrc -o obj\AC.O src\ac.cpp
```

```sh
DB=/workspace/toolchain/dosbox/dosbox-staging-linux-x86_64-0.83.1-8888e/dosbox
LD_LIBRARY_PATH=/workspace/toolchain/dosbox/dosbox-staging-linux-x86_64-0.83.1-8888e/lib \
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  "$DB" --noprimaryconf --nolocalconf --working-dir /workspace/work/ags205 \
    -c "mount c /workspace/toolchain/djgpp" \
    -c "mount d /workspace/work/ags205" \
    -c "d:" -c "call D:\mkac.bat" -c "exit"
```

Flags are exactly `Makefile.dj` CFLAGS for the DOS target minus the `CROSS` block: `-W -Wall -Wno-unused -Wno-write-strings -Wno-sign-compare -Wno-char-subscripts -Iinc -Isrc`. A parallel compile without the warning flags produced an object with identical code (md5 differs only because of the COFF timestamp and the `-o` filename recorded in the symbol table).

### 2.3 Why `make DJGPP_DIR=<path>` fails with GCC 2.8.1

`Makefile.dj` defines `CROSS=1` when `DJGPP_DIR` is set, which adds:

- `-Wno-unused-parameter -Wno-attributes -Wno-delete-non-virtual-dtor -Wno-empty-body`
- `-fpermissive -fmax-errors=5`

Each of those six flags was tested individually on a tiny file with `gxx.exe`; all six make GCC 2.8.1 fail (no object produced), while all six non-CROSS flags succeed:

```
OK   -W / -Wall / -Wno-unused / -Wno-write-strings / -Wno-sign-compare / -Wno-char-subscripts
FAIL -Wno-unused-parameter / -Wno-attributes / -Wno-delete-non-virtual-dtor / -Wno-empty-body
FAIL -fpermissive / -fmax-errors=5
```

Also, `Makefile.dj` expects cross-compiler binaries `$(DJGPP_DIR)/bin/i586-pc-msdosdjgpp-gcc` and `...-g++`, which the DOS DJGPP environment does not contain. In addition, `all: ac` requires the four dependency libraries (`liballeg.a`, `libamp.a`, `libjgmod.a`, `libseer.a`) to be built by recursive make inside DOS, and `deps/` contains names longer than 8.3 while `djgpp.env` has `+LFN=n`. Those are the reasons the build above invokes the DOS compiler directly instead of `make DJGPP_DIR=...`.

## 3. Running the matching harness

On the host copy (host GNU objdump 2.40 is used when `TOOLCHAIN` is unset or `djgpp`):

```sh
cd /workspace/work/ags205
export PATH=/workspace/toolchain/bin:$PATH   # provides the non-interactive less shim
make prepare
make diff OBJECT=AC.O SYMBOL=update_stuff
# or directly:
./diff_symbol.sh orig/ac.coff orig/ac_symbols.txt obj/AC.O update_stuff 0
```

`make diff` and `./diff_symbol.sh` both exit 0 and write `target.txt` / `base.txt`. The harness compares `orig/ac.coff` (linked, `--start-address`/`--stop-address`, no symbol table) against `obj/AC.O` (relocatable COFF) with `diff -dy --color=always ... | less -RN`.

`TOOLCHAIN=msvc` mode uses `llvm-objdump --disassemble-symbols`; it was verified against the same COFF object:

```sh
TOOLCHAIN=msvc ./diff_symbol.sh orig/ac.coff orig/ac_symbols.txt obj/AC.O is_valid_object 0
```

It runs and produces a side-by-side diff with llvm-objdump formatting (`coff-i386`).

## 4. Test functions and observed diffs

| Symbol | `orig/ac_symbols.txt` | Target insns | Object insns | Raw diff lines | Raw diff EMPTY? | Normalized result |
|--------|----------------------|--------------|--------------|----------------|-----------------|-------------------|
| `update_stuff` | `41788;44492` | 709 | 736 | 743 | no | 709/709 instructions match; 6 bare address/string immediates; 27 extra disassembled bytes after `ret` |
| `process_event` | `37216;37610` | 115 | 116 | 123 | no | 115/115 instructions match; 7 address/string immediates; 1 trailing NOP after `ret` |
| `atexit_handler` | `53600;53650` | 15 | 163 | 170 | no | 15/15 instructions match; 3 string immediates; 148 extra bytes disassembled after `ret` |
| `is_valid_object` | `109176;109228` | 22 | 23 | 30 | no | 22/22 instructions match (only `ds:0x...` address differs); 1 trailing NOP after `ret` |

Normalized comparison command: `python3 /workspace/research/compare_fn.py <symbol> obj/AC.O` (from `/workspace/work/ags205`). Full normalized output is in `/workspace/research/diff_outputs/normalized.txt`; full raw captures (ANSI color stripped) are in the same directory. The excerpts below are verbatim from those files (ANSI escape codes removed; tabs inserted by `diff -y` preserved).

### 4.1 `update_stuff` (first 38 lines and last 5 of 743)

```text

orig/ac.coff:     file format pe-i386			      |	obj/AC.O:     file format pe-i386


Disassembly of section .text:					Disassembly of section .text:

<.text+0x9244>:						      |	<_update_stuff__Fv>:
	push   ebp							push   ebp
	mov    ebp,esp							mov    ebp,esp
	sub    esp,0x28							sub    esp,0x28
	push   edi							push   edi
	push   esi							push   esi
	push   ebx							push   ebx
	mov    DWORD PTR [ebp-0x4],0x0					mov    DWORD PTR [ebp-0x4],0x0
	mov    eax,ds:0xc1148				      |		mov    eax,ds:0x28eec
	mov    edx,DWORD PTR [ebp-0x4]					mov    edx,DWORD PTR [ebp-0x4]
	cmp    DWORD PTR [eax+0x4],edx					cmp    DWORD PTR [eax+0x4],edx
	jg     						      |		jg     <_update_stuff__Fv+0x24>
	jmp    						      |		jmp    <_update_stuff__Fv+0x46c>
	mov    esi,esi					      |		lea    esi,[esi]
	mov    eax,DWORD PTR [ebp-0x4]					mov    eax,DWORD PTR [ebp-0x4]
	mov    ecx,eax							mov    ecx,eax
	lea    edx,[ecx*8+0x0]						lea    edx,[ecx*8+0x0]
	sub    edx,eax							sub    edx,eax
	lea    eax,[edx*4+0x0]						lea    eax,[edx*4+0x0]
	mov    edx,DWORD PTR ds:0xc7b5c			      |		mov    edx,DWORD PTR ds:0x2f958
	cmp    BYTE PTR [edx+eax*1+0x18],0x0				cmp    BYTE PTR [edx+eax*1+0x18],0x0
	jne    						      |		jne    <_update_stuff__Fv+0x4c>
	jmp    						      |		jmp    <_update_stuff__Fv+0x464>
	nop								nop
	mov    eax,DWORD PTR [ebp-0x4]					mov    eax,DWORD PTR [ebp-0x4]
	mov    ecx,eax							mov    ecx,eax
	lea    edx,[ecx*8+0x0]						lea    edx,[ecx*8+0x0]
	sub    edx,eax							sub    edx,eax
	lea    eax,[edx*4+0x0]						lea    eax,[edx*4+0x0]
	mov    edx,DWORD PTR ds:0xc7b5c			      |		mov    edx,DWORD PTR ds:0x2f958
	cmp    WORD PTR [edx+eax*1+0x14],0x0				cmp    WORD PTR [edx+eax*1+0x14],0x0
	jle    						      |		jle    <_update_stuff__Fv+0xd7>
...
							      >		outs   dx,DWORD PTR ds:[esi]
							      >		je     <_printtext__FiiiPc+0x6e>
							      >		jo     <_printtext__FiiiPc+0x6c>
							      >		je     <_update_stuff__Fv+0xac7>
							      >		nop
```

### 4.2 `process_event` (first 24 lines and last 4 of 123)

```text

orig/ac.coff:     file format pe-i386			      |	obj/AC.O:     file format pe-i386


Disassembly of section .text:					Disassembly of section .text:

<.text+0x8068>:						      |	<_process_event__FP13EventHappened>:
	push   ebp							push   ebp
	mov    ebp,esp							mov    ebp,esp
	sub    esp,0x4							sub    esp,0x4
	mov    eax,DWORD PTR [ebp+0x8]					mov    eax,DWORD PTR [ebp+0x8]
	cmp    DWORD PTR [eax],0x1					cmp    DWORD PTR [eax],0x1
	jne    						      |		jne    <_process_event__FP13EventHappened+0x94>
	mov    DWORD PTR [ebp-0x4],0x0					mov    DWORD PTR [ebp-0x4],0x0
	mov    DWORD PTR ds:0xe1c08,0x0			      |		mov    DWORD PTR ds:0x0,0x0
	mov    eax,DWORD PTR [ebp+0x8]					mov    eax,DWORD PTR [ebp+0x8]
	cmp    DWORD PTR [eax+0x8],0xfffffc18				cmp    DWORD PTR [eax+0x8],0xfffffc18
	jle    						      |		jle    <_process_event__FP13EventHappened+0x64>
	mov    eax,DWORD PTR [ebp+0x8]					mov    eax,DWORD PTR [ebp+0x8]
	mov    edx,DWORD PTR [eax+0x8]					mov    edx,DWORD PTR [eax+0x8]
	push   edx							push   edx
	mov    eax,DWORD PTR [ebp+0x8]					mov    eax,DWORD PTR [ebp+0x8]
	mov    edx,DWORD PTR [eax+0x4]					mov    edx,DWORD PTR [eax+0x4]
	mov    eax,edx							mov    eax,edx
...
	add    esp,0x4							add    esp,0x4
	leave								leave
	ret								ret
							      >		nop
```

### 4.3 `atexit_handler` (first 22 lines and lines 23-27 of 170)

```text

orig/ac.coff:     file format pe-i386			      |	obj/AC.O:     file format pe-i386


Disassembly of section .text:					Disassembly of section .text:

<.text+0xc068>:						      |	<_atexit_handler__Fv>:
	push   ebp							push   ebp
	mov    ebp,esp							mov    ebp,esp
	cmp    DWORD PTR ds:0xc1224,0x0			      |		cmp    DWORD PTR ds:0x28f34,0x0
	jne    						      |		jne    <_atexit_handler__Fv+0x31>
	mov    eax,ds:0xc1228				      |		mov    eax,ds:0x28f38
	push   eax							push   eax
	push   0xd056					      |		push   0xb9f6
	push   0xccece					      |		push   0x30cc3
	call   						      |		call   <.text>
	add    esp,0xc							add    esp,0xc
	push   0xccece					      |		push   0x30cc3
	call   						      |		call   <.text>
	add    esp,0x4							add    esp,0x4
	leave								leave
	ret								ret
							      >		inc    ecx
							      >		outs   dx,BYTE PTR ds:[esi]
							      >		and    BYTE PTR [ebp+0x72],ah
							      >		jb     <_atexit_handler__Fv+0xa9>
							      >		jb     <_atexit_handler__Fv+0x5c>
... (remaining 143 lines are post-ret disassembly of following bytes)
```

### 4.4 `is_valid_object` (all 30 lines)

```text

orig/ac.coff:     file format pe-i386			      |	obj/AC.O:     file format pe-i386


Disassembly of section .text:					Disassembly of section .text:

<.text+0x19980>:					      |	<_is_valid_object__Fi>:
	push   ebp							push   ebp
	mov    ebp,esp							mov    ebp,esp
	push   ebx							push   ebx
	mov    edx,DWORD PTR [ebp+0x8]					mov    edx,DWORD PTR [ebp+0x8]
	mov    eax,edx							mov    eax,edx
	shr    eax,0x1f							shr    eax,0x1f
	mov    ecx,DWORD PTR ds:0xc1148			      |		mov    ecx,DWORD PTR ds:0x28eec
	cmp    DWORD PTR [ecx+0x4],edx					cmp    DWORD PTR [ecx+0x4],edx
	setle  bl							setle  bl
	movzx  ecx,bl							movzx  ecx,bl
	or     al,cl							or     al,cl
	test   al,al							test   al,al
	je     						      |		je     <_is_valid_object__Fi+0x28>
	xor    eax,eax							xor    eax,eax
	jmp    						      |		jmp    <_is_valid_object__Fi+0x30>
	lea    esi,[esi+0x0]						lea    esi,[esi+0x0]
	mov    eax,0x1							mov    eax,0x1
	jmp    						      |		jmp    <_is_valid_object__Fi+0x30>
	nop								nop
	mov    ebx,DWORD PTR [ebp-0x4]					mov    ebx,DWORD PTR [ebp-0x4]
	leave								leave
	ret								ret
							      >		lea    esi,[esi+0x0]
```

## 5. Diagnosis: why the raw diff is not empty

### 5.1 Absolute addresses differ (linked image vs relocatable object)

`orig/ac.coff` is a linked image: `.data` is laid out at VMA `0xb1c00`, so global accesses are absolute `ds:0xc1148`, `ds:0xc7b5c`, and string literals are absolute addresses like `0xccece`. `obj/AC.O` is relocatable: the same instructions carry section offsets (`ds:0x28eec`, `ds:0x2f958`) plus COFF relocations. Examples from the tests:

- `update_stuff`: `mov edx,ds:0xc1148` vs `ds:0x28eec`; `mov edx,DWORD PTR ds:0xc7b5c` vs `ds:0x2f958`; `mov edx,0xb1d3c` vs `0x19af4`; `mov eax,0xcc950` vs `0x3078c`.
- `process_event`: `mov eax,0xc11b4` vs `0x28f4c`; `push 0x910a` vs `0x7b76`; `push 0xc14a8` vs `0x292d0`.
- `atexit_handler`: `push 0xd056` vs `0xb9f6`; `push 0xccece` vs `0x30cc3`.
- `is_valid_object`: `mov ecx,DWORD PTR ds:0xc1148` vs `ds:0x28eec` (otherwise identical).

These are relocation targets, not different code. `objdump` does not apply COFF relocations.

### 5.2 Jump and call target annotations differ

`diff_symbol.sh` passes `--no-addresses`, so for the original binary control-flow targets print as an empty operand (`jg`, `jmp`, `call`), because `orig/ac.coff` has no symbol table (`objdump -t orig/ac.coff` reports no symbols) and the address is suppressed. In the object, the same instructions print symbolic targets (`jg <_update_stuff__Fv+0x24>`, `call <_run_text_script_iparam__FP10scInstancePci>`, or `call <.text>` when the relocation is to a section). Target offsets are relative to different bases because layout differs.

### 5.3 GNU objdump disassembles past `ret` in relocatable COFF objects

COFF object symbols carry no function size, so `objdump --disassemble=<symbol>` on `obj/AC.O` keeps decoding bytes after the function final `ret` (following functions, padding, and read-only data that DJGPP keeps in `.text`). Counts of extra object instructions after the target range: `update_stuff` 27, `process_event` 1 (a NOP), `atexit_handler` 148, `is_valid_object` 1 (a NOP). For example the tail of `update_stuff` shows instructions decoded from the next function area (`<_printtext__FiiiPc+...>`); the target side stops at the range from `orig/ac_symbols.txt`.

### 5.4 The 2-byte alignment NOP encoding (binutils 2.7 vs 2.8.1)

The original binary pads 2-byte alignment gaps with `89 f6` (`mov esi,esi`). Our `bnu27b` `as.exe` pads them with `8d 36` (`lea esi,[esi]`). Verified directly:

- Source assembly from `gxx -S` contains `.align 2,0x90`; 1-byte pads are `90` and 3-byte pads are `8d 76 00` in both original and our object; only the 2-byte pad differs.
- Byte count in the `.text` section: our `obj/AC.O` has `89 f6` = 0 and `8d 36` = 321 (105,156 bytes of `.text`); `orig/ac.coff` `.text` has `89 f6` = 2380 and `8d 36` = 316 (723,720 bytes; it contains all translation units and read-only data, so the raw counts are only a sanity check).
- Searching the assembler binaries for the NOP table: `bnu27b` `as.exe` contains `90 8d 36 8d 76 00 8d 74 26 00 ...`; `bnu281b` `as.exe` contains `90 89 f6 8d 76 00 8d 74 26 00 ...`.
- Rebuilding `ac.cpp` with `/workspace/toolchain/djgpp281` (binutils 2.8.1 `as`) produced `obj/AC281.O` with `89 f6` = 321 and `8d 36` = 0 in `.text` (vs 0 and 321 for `obj/AC.O`), while all other instruction streams stayed identical (same normalized mismatches as section 4).
- Side effect of `bnu281b` `as`: it keeps 8,627 local `L*`/`LCFI*` labels in the symbol table (object size 468,267 vs 312,981), and GNU objdump 2.40 `--disassemble=<symbol>` stops at the next symbol; for `is_valid_object` the next symbol is `LCFI5057` at +1 byte, so the object disassembly comes out empty. `bnu27b` `as` strips those local labels, which is why the harness works cleanly with it. This also explains why `BUILD.MD` selects `bnu27b.zip`. A post-processing step would be needed to use 2.8.1 `as` with this harness (host `objcopy -x` strips too much: it also drops the static `_is_valid_object__Fi` symbol).

### 5.5 Conclusion of diagnosis

The compiler version (GCC 2.8.1) and flags produce the same instruction stream as the original for all 4 tested functions. The non-empty raw diff is expected from comparing a linked original against a relocatable object with `diff_symbol.sh`: addresses and targets cannot match, objdump over-disassembles past `ret` on the object, and the 2-byte NOP differs only because `bnu27b` assembler is older/different from the assembler used for the original. No source mismatch was found, and no repo sources were modified.

## 6. What works and what remains broken

Works:

- Building `ags205/src/ac.cpp` with DJGPP 2.01 / GCC 2.8.1 via `build_ac.sh`; output `obj/AC.O` is a valid pe-i386 COFF object.
- `make prepare` and `make diff OBJECT=AC.O SYMBOL=<name>` on the host copy (with `/workspace/toolchain/bin` on PATH for `less`).
- Direct `./diff_symbol.sh orig/ac.coff orig/ac_symbols.txt obj/AC.O <SYMBOL> 0` for any symbol present in `orig/ac_symbols.txt` and in the object.
- `llvm-objdump` 16.0.6 installed on PATH and exercised with `TOOLCHAIN=msvc`.

Broken / not done:

- **Raw diff is never EMPTY.** With this harness, a linked image with absolute addresses and no symbol table cannot textually equal a relocatable object; `is_valid_object` is closest (only one address line plus one trailing NOP). Achievement of the instruction-matching claim must be judged with normalized comparison (section 4), not raw `diff`.
- **Literal `make DJGPP_DIR=<path>` does not work as written** for the reasons in section 2.3 (GCC 4.x flags in the `CROSS` block make GCC 2.8.1 fail; no `i586-pc-msdosdjgpp-*` binaries; dependency libraries and full link not built). Only `ac.cpp` was compiled, not the other 9 sources, the 4 dependency libraries, or `bin/ac.exe`.
- **2-byte NOP mismatch with the default toolchain.** `bnu27b` `as` emits `lea esi,[esi]` where the original has `mov esi,esi`. Switching to `bnu281b` `as` fixes the bytes but breaks `--disassemble=<symbol>` for some functions because of retained local labels (section 5.4).
- **MSVC path not tested against MSVC.** Only the `llvm-objdump` tool and the harness invocation with `TOOLCHAIN=msvc` were verified on the DOS COFF object; no Windows/MSVC environment exists in this sandbox.

## Appendix: reproduction artifact paths

- Build script: `/workspace/toolchain/build_ac.sh`
- Work copy and built object: `/workspace/work/ags205/obj/AC.O` (plus `obj/AC281.O` from the binutils 2.8.1 experiment)
- Harness raw/clean captures: `/workspace/research/diff_outputs/{update_stuff,process_event,atexit_handler,is_valid_object,normalized,make_diff_is_valid_object}.txt`
- Normalized comparator: `/workspace/research/compare_fn.py`
- Toolchain archives: `/workspace/toolchain/dl/` (including `bnu281b.zip` and the three LLVM `.deb` files)
