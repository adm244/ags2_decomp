# AGS sweep on GitHub Actions — deliverable report (2026-12-19)

Deliverable: `/workspace/megadaemon_files/.github/workflows/ags-sweep.yml`
(115,617 bytes; not pushed). The workflow is self-contained: it embeds
`judge.py` (the measured normalization/extraction rules), `sweep206.py` (the
full-tree sweep), the DOSBox driver and the 323-entry toolchain overlay
manifest, so only this one file is needed in the repository.

## 1. What the runner downloads (cold cache: 49,401,704 B = 47.1 MiB)

| file | source | bytes | sha256 |
|---|---|---:|---|
| dosbox-staging.tar.xz | https://github.com/dosbox-staging/dosbox-staging/releases/download/v0.83.1/dosbox-staging-linux-x86_64-v0.83.1.tar.xz | 29,267,356 | 3c7c925e28a5c88ae9f9f1a315ad07d91176b135fbe5f6f240eeee148ed176b0 |
| djgpp201_scitech.exe | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/scitech/djgpp.exe | 14,155,167 | 259592288c10c8c69c8a3255f6a9e3ec8d18d90f631616a7b0535ac14301c214 |
| gcc281b.zip | https://personalpages.surrey.ac.uk/r.bowden/C/dos-gcc/gcc281b.zip | 1,338,210 | 945434da88c164194bae34aa6bab152ba096eb513c9b3aa964f41f2306b05d76 |
| bnu27b.zip | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/bnu27b.zip | 1,712,024 | 8b84740a0021f28791b82c4de809041dd5d808bb376584b1c12404775cb1fd4d |
| djdev201.zip | http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2/old/djdev201.zip | 1,538,295 | 478162f216d84a9e92a2ab7cff6bbb58c4d853ad375d445971333d927176be00 |
| fil316b.zip | .../v2gnu/fil316b.zip | 1,199,604 | 14cecb717519445d24206b86fae5e51fbbf7e7c4cc8ae6d9b8ffedcd3b945d8d |
| mlp107b.zip | .../v2misc/mlp107b.zip | 54,841 | 3e1794b01954bd39c9e32ff7b4f3c2facf0a53d78729194a27a1e5a0a70d6359 |
| csdpmi3b.zip | .../v2misc/csdpmi3b.zip | 40,719 | e1dae4feb639ebf3384501de35eaeef1478d1f8f91286dfd803d8422d8452432 |
| exwise.tar.gz | https://github.com/lmop/exwise/archive/refs/heads/master.tar.gz | 95,488 | f12c458d0a1af42c7e4fe0cf0ce1acaa443ba9408568570f48965a0018151051 |

Provenance was recorded in `ags2_decomp/research/toolchain_report.md`; every
URL above answered 200 and every sha256 matched the archives already in
`/workspace/toolchain/dl` on 2026-12-19. The mirror path `v2/djdev201.zip` is
404 today; the file lives at `v2/old/djdev201.zip`.

The C++/make half of DJGPP (`cc1plus.exe`, `libstdcxx.a`, `libgpp.a`,
`gxx.exe`, GNU make 3.76.1, 309 `lang/cxx` headers, and the installer's
`gcc.exe`/`cc1.exe`/`cpp.exe`/`crtf.o`/`math.h`/`libgcc.a` overrides) is not
downloadable as `gpp281b.zip`/`lgp2811b.zip` (404). It is taken from the
SciTech `djgpp.exe` installer, unpacked by `lmop/exwise` (built from source
in ~1 s) and copied by an md5-pinned 323-entry manifest. Result:
`toolchain/djgpp` is byte-identical to the working local
`/workspace/toolchain/djgpp` for every file in `bin/`, `lib/`, `include/`,
`lang/` and `djgpp.env` (verified: 0 diffs). Cache contains 20 MB djgpp +
73 MB DOSBox (≈93 MB), key
`ags-toolchain-djgpp201-gcc281-bnu27-dosbox0831-v1`.

## 2. Timing

Measured locally (no DOSBox was run in this task; compile/sweep timings are
the measured values from `work/BUILD_NOTES.md` and `work/JUDGE_REPORT.md`):

| piece | measured |
|---|---:|
| download (cold) | 47.1 MiB |
| unzip 6 archives | 7 s |
| exwise extraction of the SciTech installer | 11 s |
| DOSBox tarball untar | 12 s |
| manifest overlay + hash check | ~1 s |
| engine build, 10 objects **without link** | ≈87 s (95 s incl. ~8 s link) |
| sweep, 614 symbols | 16 s cold archive cache / 9–10 s warm |
| **cold job estimate** | **≈2.5–3.5 min** (mostly the 90 s compile) |
| **cached job estimate** | **≈2 min** |

The runner wall-clock is unverified: the workflow was not pushed or
dispatched (per instructions). All other parts were executed here.

## 3. Do the prebuilt 2.05 libraries have to be rebuilt? NO — measured

The sweep compares relocatable COFF objects (`ags/src/*.O`) against
`orig/ac.coff`; it never links `ac.exe`. The workflow compiles the 10
objects only (no `-lalleg`/`-lamp`/`-ljgmod`/`-lseer`, no `libstdcx.a`).

Experiment: copied the 2.06 objects into a tree with `deps/*/LIB` removed,
patched only the paths in judge/sweep, and re-ran the full sweep
(`/workspace/work/nolib/sweep_nolib.{tsv,json}`):

- baseline (with libs): 614 symbols, **281 match / 16 mismatch / 317 not_in_objects**,
  297 engine functions, 281/297 = 94.61 %, 21649/26332 = 82.22 % insns.
- without archives: **identical** — `diff sweep_baseline.tsv sweep_nolib.tsv` is
  empty, 0 per-symbol differences in JSON; same 281/16/317 and 21649/26332.
- 15 functions carry an `unresolved relocation ... guessed` note because the
  archive symbol kind is unknown, but no verdict changes.

Savings: the library build measured in `BUILD_NOTES.md` is 510 s (allegro) +
184 s (libamp+jgmod+seer) = **694 s per cold runner**.

## 4. How the job runs

1. `plan` job parses the `version` input ("206" or "206,207,220,250") into a
   JSON array; the `sweep` job uses `matrix: version: fromJSON(...)`, so a
   multi-version dispatch runs one runner per version in parallel.
2. Preflight, then `actions/cache@v4` restores/creates `toolchain/{djgpp,dosbox}`.
3. Cold cache: downloads + sha256 check + assemble DJGPP 2.01/GCC 2.81/
   binutils 2.7 by overlaying the SciTech installer files + DOSBox-Staging.
4. Embedded `judge.py`/`sweep.py`/`dosrun.py` are written to `ci_tools/`.
5. `git clone --depth 1 --branch pre250 https://github.com/boolforge/ags2_decomp.git`
   (public HTTPS, `GIT_TERMINAL_PROMPT=0`, no token/secret). The commit is
   recorded in the artifact metadata.
6. The tree `repo/ags<version>` is copied to `doswork/ags` (d: in DOS) and
   `build.mk` compiles the 10 objects with `g++ -c` inside headless
   DOSBox-Staging (`SDL_VIDEODRIVER=dummy`, SDL libs not needed).
   `RUN2.EXE` (stderr capture + 127-char bypass) is built in the same
   toolchain first, then `run2 d:\m_eng.log make -f ..\build.mk`.
7. Host-side sweep: symbol list = `orig/ac_symbols_resolved.txt` if present
   (2.06), else `orig/ac_symbols.txt`; original = `orig/ac.coff`; writes
   `out/sweep-<version>.tsv` and `.json` in the baseline shape.
8. `actions/upload-artifact@v4` uploads `out/` as **`sweep-<version>`**
   (TSV, JSON, sweep log, build log, meta.json).

## 5. Dispatch command

```sh
# one version (206)
gh workflow run ags-sweep.yml --repo boolforge/megadaemon -f version=206

# several versions in parallel (one runner each)
gh workflow run ags-sweep.yml --repo boolforge/megadaemon -f version=206,207,220,250

# follow / collect
gh run list --workflow ags-sweep.yml
gh run watch
gh run download <run-id> -n sweep-206
```
(If the file is pushed to a different repository, change `--repo`; the web UI
is Actions → ags-sweep → Run workflow, input `version`.)

## 6. Validation and open items

Validated here:
- YAML parses (PyYAML 6.0.4); 12 sweep steps + 1 plan step; all shell blocks
  pass `bash -n`; no `secrets.` reference; permissions `contents: read`.
- Embedded `judge.py`/`sweep.py`/`dosrun.py` compile and are byte-identical
  to the tested copies; the "write tools" step was executed to produce them.
- The manifest block in the YAML was executed: 323/323 md5 match, 323 files
  installed from a fresh exwise extraction; key sha256 checks pass; the eight
  archive sha256 match the files already used locally.
- The prep step was executed: `build.mk` (tabs, CRLF, object-only),
  `run2.c` (byte-identical to the measured RUN2.C), `boot.bat`, `eng.bat`
  (exact measured PATH/DJGPP/TMPDIR recipe, 8.3 paths).
- The sweep step was executed against the 2.06 objects (no-lib tree): the
  TSV is byte-identical to `work/sweep_baseline.tsv` when run with the symbol
  file as it was at 12:09 (614 symbols); JSON counts identical. A later run
  at 12:40 sees 616 symbols because another session updated
  `ags206/orig/ac_symbols_resolved.txt` at 12:38 (2 extra symbols, 4 verdict
  changes) — the workflow reads whatever `pre250` HEAD contains at dispatch.
- The plan step was executed: `206, 207,220` → `versions=["206", "207", "220"]`.

NOT verified: execution on a GitHub-hosted runner (no push allowed and DOSBox
must not run locally). If the first dispatch fails, the first thing to check
is the `bootstrap RUN2.EXE` step (`dosbox_out.log` is uploaded only after the
sweep step; its tail is printed by `dosrun.py` on failure).

COLLISION: `boolforge/megadaemon` `main` already has
`.github/workflows/ags-sweep.yml` (commit fbd37bf5, 2026-12-19 12:27:30Z) — a
different workflow that runs the free-LLM drafter for 2.07/2.20/2.50. Pushing
this file to that path replaces it; rename one of them if both are wanted.
