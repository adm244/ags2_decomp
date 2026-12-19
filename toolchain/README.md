# DJGPP 2.8.1 + binutils 2.7 toolchain for the AGS 2.x build gate

The build gate compiles the engine with the **original** compiler (DOS DJGPP
GCC 2.8.1) inside headless **DOSBox-Staging 0.83.1**. The tree is 49 MB
unpacked / ~14 MB compressed, so it is **not** committed to git: it is
delivered as release assets of `boolforge/ags2_decomp`.

## Release assets (tag `toolchain-djgpp281`)

Download with the GitHub API / `gh release download toolchain-djgpp281`:

| Asset | Bytes | sha256 |
|-------|-------|--------|
| `djgpp281-toolchain.tar.gz` | 14585475 | `3f4e3fca62fa8c1bbb76f6df475e0e44a0a67a7c67143ce410be8c5a8549edf5` |
| `dosbox-staging-0.83.1-linux-x86_64.tar.xz` | 29267356 | `3c7c925e28a5c88ae9f9f1a315ad07d91176b135fbe5f6f240eeee148ed176b0` |

The same lines are in `toolchain/SHA256SUMS`. Verify with
`sha256sum -c SHA256SUMS`.

- `djgpp281-toolchain.tar.gz` extracts to `djgpp/` (bin/, lib/, include/,
  lang/, djgpp.env). Pass its parent to the tools as `--toolchain` /
  `AGS_TOOLCHAIN`, e.g. extract to `/opt` and use `--toolchain /opt/djgpp`
  (`judge.py` mounts the parent as `c:` so that `c:\djgpp\djgpp.env` resolves).
- `dosbox-staging-0.83.1-linux-x86_64.tar.xz` extracts to
  `dosbox-staging-linux-x86_64-0.83.1-8888e/`. The runner needs
  `dosbox-staging-linux-x86_64-0.83.1-8888e/dosbox` with
  `LD_LIBRARY_PATH=dosbox-staging-linux-x86_64-0.83.1-8888e/lib`,
  `SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`; pass the binary as
  `--dosbox` / `AGS_DOSBOX`. (libSDL2 etc. are bundled in `lib/`.)

## Exact upstream sources and versions

| Component | Version | Source URL | sha256 |
|-----------|---------|-----------|--------|
| gcc281b (GCC 2.8.1 for DOS) | 2.81 | https://personalpages.surrey.ac.uk/r.bowden/C/dos-gcc/gcc281b.zip | `945434da88c164194bae34aa6bab152ba096eb513c9b3aa964f41f2306b05d76` |
| bnu27b (binutils 2.7: as.exe, ld.exe, make.exe) | 2.7 / GNU Make 3.76.1 | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/bnu27b.zip | `8b84740a0021f28791b82c4de809041dd5d808bb376584b1c12404775cb1fd4d` |
| djdev201 (DJGPP 2.01 runtime+headers) | 2.01 | (from the SciTech installer / mirror, see below) | `478162f216d84a9e92a2ab7cff6bbb58c4d853ad375d445971333d927176be00` |
| fil316b (fileutils) | 3.16b | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/fil316b.zip | `14cecb717519445d24206b86fae5e51fbbf7e7c4cc8ae6d9b8ffedcd3b945d8d` |
| mlp107b (man/less helpers) | 1.07b | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2misc/mlp107b.zip | `3e1794b01954bd39c9e32ff7b4f3c2facf0a53d78729194a27a1e5a0a70d6359` |
| csdpmi3b (CWSDPMI) | 3b | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2misc/csdpmi3b.zip | `e1dae4feb639ebf3384501de35eaeef1478d1f8f91286dfd803d8422d8452432` |
| SciTech DJGPP 2.01 installer (C++: cc1plus.exe, gxx.exe, libstdcxx.a, libgpp.a, lang/cxx headers) | DJGPP 2.01 | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/scitech/djgpp.exe (saved as `djgpp201_scitech.exe`) | `259592288c10c8c69c8a3255f6a9e3ec8d18d90f631616a7b0535ac14301c214` |
| dosbox-staging (Linux x86_64 headless runner) | 0.83.1 | https://github.com/dosbox-staging/dosbox-staging/releases/download/v0.83.1/dosbox-staging-linux-x86_64-v0.83.1.tar.xz | `3c7c925e28a5c88ae9f9f1a315ad07d91176b135fbe5f6f240eeee148ed176b0` |

Notes:
- `gpp281b.zip` / `lgp2811b.zip` (the standalone C++ packages) are 404 on the
  mirror, so the C++ pieces come from the SciTech installer and the official
  archives are overlaid on top. `bin/g++.exe` is a copy of `bin/gxx.exe`.
- `djdev201.zip` is still served by the mirror under `v2/djdev201.zip`? The
  mirror now only lists `djdev203.zip`; the 2.01 dev files also come from the
  SciTech installer. The archive used here is the `djdev201.zip` that was
  unpacked into `djgpp/` (hash in the table).
- `bnu281b.zip` (binutils 2.8.1, `e6906c081c5a57ef6286a0dffbe595ab100031cc3624c333730344119d7d5c24`)
  is **not** used by the gate; it was only tested for the 2-byte NOP encoding.
- `djgpp.env` line 10 is `+LFN=n`. `bin/as.exe` and `bin/ld.exe` are the
  binutils 2.7 ones (`ld version 2.7`, `as` md5 `86ff9b6c57d3f76521d381e6bb2c3aec`).
- A previous agent verified every source URL above returns HTTP 200 and that
  rebuilding the tree from these archives is byte-identical to the tree in
  `djgpp281-toolchain.tar.gz`.
- `Makefile.dj`'s `make DJGPP_DIR=` flow does **not** work with GCC 2.8.1 (six
  GCC 4.x-only flags). `tools/judge.py` runs `make -k -f ..\build.mk` in
  DOSBox directly with `djgpp/bin/g++.exe`.
