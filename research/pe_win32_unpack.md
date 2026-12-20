# Win32 PE versions unpacked with UPX: 2.55, 2.70, 2.71 (and why 2.72 is not a table)

Measured 2026-12-20. All numbers come from the files named below; the generator
scripts live in `/workspace/work/symtransfer_pe/` (measure_chain_pe.py,
probe_stream.py, xfer_pe.py, finalize_pe.py, update_export_chain.py) and use the
committed `tools/symtransfer.py` normaliser.

## 1. The upx binary and how the download was verified

* Release asset: `https://github.com/upx/upx/releases/download/v5.3.1/upx-5.3.1-amd64_linux.tar.xz`
  * `curl -I` on the asset URL: HTTP 302 -> `release-assets.githubusercontent.com` (asset exists).
  * GitHub API `releases/tags/v5.3.1` lists `upx-5.3.1-amd64_linux.tar.xz` at 676336 bytes.
  * Control probe on the same hosts, closed port: `https://github.com:9/` and
    `https://api.github.com:1/` both fail with curl exit 28 (SSL connection
    timeout). A bare TCP connect proves nothing in this sandbox (TRAPS 6), the
    200/302 on the real URL is the evidence.
* Downloaded with `curl -sSL` (HTTP 200, 676336 bytes):
  * archive sha256 `a559745c9de96101f77cab4a71c396556181b748fcade73e51cc5a6268dcecad`
  * upx 5.3.1 static x86-64 ELF, binary sha256
    `8cdbad936829094c42bec43270e94449e2e45c0dea9b263bb539b23fe63af1e1`
  * installed at `/workspace/toolchain/upx/upx` (outside the repo; `upx --version` -> 5.3.1)

## 2. Unpack

```
upx -d -o /workspace/unpacked/<dir>/acwin.exe /workspace/bin/<bin_dir>/acwin.exe
```

| version | packed image | packed bytes | packed sha256 | unpacked image | unpacked bytes | unpacked md5 |
|---|---|---|---|---|---|---|
| 2.55 | bin/ags-255/acwin.exe | 501760 | 3b68b83ad89f332fdac3211a3dcaf7ceb58efb6dca669deb8c63bae1b01f7d70 | unpacked/ags-255/acwin.exe | 1134592 | fc3a4d120a4ebe66b1790b11e488a342 |
| 2.70 | bin/ags-27/acwin.exe | 551936 | 3b3ae7ae9a85601c0c3cd0ac0588fbf0f7e20e5919739cbc483ca9b1b7ebd5dd | unpacked/ags-27/acwin.exe | 1245184 | c24a78ba96e28fdfbaafe0e0395c16db |
| 2.71 | bin/ags-271/acwin.exe | 564224 | c15e80a27b93999d46991152e5311213f9e3c0af1a3a745a7bd49bb09f8bad9d | unpacked/ags-271/acwin.exe | 1298432 | 622409388dd2289085447b3b5b322961 |

Sanity checks on the unpacked images:

* Section table: 4 sections `ls .text .rdata .data .rsrc`, all non-empty
  (`objdump -h`). 2.55 .text 0xdd516 @ 0x401000; 2.70 0xf4155 @ 0x401000;
  2.71 0xffae5 @ 0x401000.
* Build string present: 2.55.560 (`Adventure Game Studio v2.55.560`), 2.70.864,
  2.71.894; older build strings (2.55.559, 2.55.553, 2.70.856) also appear inside
  the images, so the newest string was taken as the build number.
* These are Win32 PEs (MSVC, import KERNEL32/USER32, image base 0x400000).
  `tools/extract_coff.py` finds **no COFF header anywhere in the file** (also
  checked the whole file, not just the first 64 KB). They are not DJGPP images.

## 3. Export registration chain (measured on the PE)

Same pattern as `research/gen_export_chain.py` (push imm32; push imm32; call
rel32; stride 0x12), 0 bad names (every name is the NUL-terminated ASCII string
at the pushed address and byte-present in the image). Added to
`research/export_chain.json`; addresses are PE virtual addresses.

| version | scAdd_External_Symbol | cluster | registrations | functions | objects | calls |
|---|---|---|---|---|---|---|
| 2.55 | 0x43b549 | 0x4304e0..0x431686 | 295 | 289 | 6 | 302 |
| 2.70 | 0x45c370 | 0x44c3e0..0x44ede9 | 701 | 695 | 6 | 715 |
| 2.71 | 0x45dfb0 | 0x44c040..0x44eeab | 774 | 768 | 6 | 788 |

2.70/2.71 have C++ export names (`Character::AddInventory^2`) and 25/39 shared
implementation addresses (31/46 alias names, e.g. `Character::get_X`,
`Character::get_x`, `DateTime::get_Month` at one address). Every base export
name (277 from 2.54; 355 from 2.62) is present in the target export table.

## 4. Transfer result and the wall

The base images (2.54, 2.62) are DJGPP GCC COFF; the targets are MSVC PEs.

* `55 89 e5` is not the prologue here: 81 / 100 / 261 byte hits in the whole
  .text and none at export starts. Measured export starts are `8b 44 24`,
  `56 8b 74`, `8b 4c 24`; the classic MSVC frame-pointer prologue `55 8b ec`
  covers 438/2555 call targets in 2.55. The DJGPP end rule (last ret before the
  next `55 89 e5` prologue) therefore cannot be used.
* Exact normalised-instruction transfer: 0/779 groups from 2.54 on 2.55, 0/572
  from 2.62 on 2.70, 1/572 on 2.71 (a 7-instruction argument wrapper,
  `my_fade_out_body_61b7c`). Export-anchor body similarity is mostly 0.0-0.4.
  So the base non-export names (483 / 217 / 216) are NOT re-established and are
  left out of the tables.
* Boundary end rule used (measured analogue, recorded in the reports): next
  anchor = next address in the resynchronised anchor set (measured export starts
  + direct-call targets); end = last ret before it; a jmp thunk without ret ends
  at its last non-padding instruction.

| version | base | entries | distinct starts | exports anchored | exact | fuzzy (export-anchor) | export-boundary | export-alias | not re-established | ends on ret / no-ret fallback |
|---|---|---|---|---|---|---|---|---|---|---|
| 2.55 | 2.54 | 308 | 289 | 289/289 | 0 | 296 | 12 | 0 | 483 | 287 / 2 |
| 2.70 | 2.62 | 714 | 664 | 695/695 | 0 | 374 | 326 | 14 | 217 | 682 / 13 |
| 2.71 | 2.62 | 788 | 723 | 768/768 | 1 | 374 | 392 | 21 | 216 | 757 / 11 |

Tables: `ags255/orig/ac_symbols.txt`, `ags270/orig/ac_symbols.txt`,
`ags271/orig/ac_symbols.txt` (+ `ac_symbols_report.json`). Addresses are decimal
PE virtual addresses (image base 0x400000).

## 5. 2.72

2.72 has no COFF image and no DOS engine: the only image is the non-UPX MSVC
Win32 PE `unpacked_pe/ags-272__acwin.exe` (1368064 bytes, md5
b33d6ae85a541cfe7e8b366a926ecf48, no `UPX!` marker, 0 COFF headers), so no
anchored symbol table was written from it. For the record, its PE does carry a
measurable export-registration cluster (scAdd 0x461e20, 852 registrations: 846
functions, 6 objects) - that is a Win32-PE measurement, not the DJGPP table, and
is recorded in `ags272/orig/ac_symbols_report.json`.
