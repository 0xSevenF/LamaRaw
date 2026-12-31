# AGENTS.md — LamaRaw

Machine-oriented guide for AI coding agents. Humans: [CONTRIBUTING.md](CONTRIBUTING.md). Overview: [README.md](README.md).

This is a Blood workspace (`workspace.blood` lists member packages). Toolchain: **Blood 0.0.28**.

```text
blood guide              # syntax / laws
blood guide std          # typed stdlib signatures
blood guide list         # all topics
blood check              # typecheck (auto-syncs disk)
blood test               # unit tests (auto-syncs disk)
```

## What this repo is

Decode-only camera RAW library, plus TIFF/BigTIFF and JPEG. Parse container, read metadata, decompress to a raw CFA / pixel buffer. **No demosaic. No rendering.** LGPL-2.1-or-later, copyright Hazhir Ahmadzadeh.

`main` today: DNG (uncompressed + LJ92), unified camera database, local synthetic tests and mutation fuzzer. Everything else is planned or **in progress** on a named branch. Do not claim unmerged work is on `main`.

## Repo map (`main`)

| Path | Role |
| --- | --- |
| `decoder/lib.blood` | Public API: `decode_bytes`, `RawImage`, `DecodeError`, `fnv1a_u16` |
| `decoder/tiff.blood` | Classic TIFF IFD parser (magic 42). BigTIFF is in progress on `cursor/tiff-bigtiff-decoder-594b` |
| `decoder/dng.blood` | DNG decode |
| `decoder/ljpeg.blood` | Lossless JPEG (LJ92) |
| `decoder/uncompressed.blood` | Uncompressed tile/strip unpack |
| `decoder/bits.blood` | JPEG bit reader + Huffman LUT |
| `decoder/cameras.blood` | Camera database loader (`lamaraw.cameras`) |
| `cameras/src/*.toml` | Unified camera DB, one file per make, origin tags |
| `cameras/cameras.rbcd` | Compiled binary table |
| `tools/dev/` | Blood importer, compiler, RawSpeed cross-check, generators, fuzzer runner |
| `docs/cameras.md` | camera DB format, precedence, licensing |
| `cli/main.blood` | `lamaraw bench [--runs N] [--dump out.raw] <file>...` |
| `scripts/test_all.sh` / `.ps1` | local check + synthetic DNGs + release tests + fuzz |
| `docs/TESTING.md` | how those local tests work |
| `tests/synthetic/` | exact-pixel tests; generated files stay in `tests/synthetic/out/` (git-ignored) |
| `fuzz/` | mutation fuzzer |
| `tests/fuzz-crashes/` | minimized synthetic crash repros |
| `bench/BASELINE.md` | **Only** source of published timings and many truth hashes |
| `corpus/` | Public test corpus manifest and fetch script; sample files are not in git |
| `docs/blood-issues.md` | Blood 0.0.28 pitfalls seen here |
| `CONTRIBUTING.md` | Full contributor workflow |

In-progress trees (not on `main`):

| Branch | Adds |
| --- | --- |
| `perf/lab` (PR #2) | speed lab, `docs/perf-lab.md` |
| `cursor/tiff-bigtiff-decoder-594b` (PR #3) | `tiff/` package, `docs/tiff-bench.md` |
| `cursor/jpeg-decoder-facc` (PR #4) | `decoder/jpeg/`, `docs/jpeg-bench.md` |
| `hardening/edge-cases` (PR #7) | `docs/EDGE-CASES.md`, `tests/edge/`, `scripts/edge_tests.sh` |
| `fmt/rw2` | RW2/RWL decoder |
| `fmt/cr3` | CR3/CRX decoder |
| `test/truth` | `tests/truth/golden.tsv`, `docs/TRUTH.md` |
| `docs/blood-perf` | `docs/blood-perf.md` playbook |
| `perf/alloc-mmap` (PR #8) | mmap input and demand-zero output |
| `port/arm64` | portable SIMD, ARM64/qemu, `docs/SIMD.md`, `docs/PLATFORMS.md` |

`docs/EDGE-CASES.md` is in progress on `hardening/edge-cases`; follow hard rule 5 anyway.

## Commands

```sh
# setup (Linux): Blood 0.0.28 + Clang 16+ + LLD
blood check
blood test
blood test --release
scripts/test_all.sh              # 30 s fuzz; pass seconds as argv
BLOOD_CPU=native blood build lamaraw_cli.main -o lamaraw --release --opt 3 --lto thin
./lamaraw bench --runs 7 /path/to/local/file.dng
```

Windows: native MSVC + Clang + `lld-link`; `powershell -File scripts/test_all.ps1`; `blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin`. Official benches: `powershell -File bench\run_baselines.ps1 -Runs 7` and `bench\run_memory.ps1`.

Camera DB:

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
./lamaraw-dev compile-cameras
./lamaraw-dev import-cameras --fetch
./lamaraw-dev crosscheck-rawspeed /path/to/rawspeed/data/cameras.xml
```

## Invariants and hard rules (checklist)

Copy this into the PR description and tick every line.

- [ ] Decode only. No demosaic, no render, no output image encoder.
- [ ] Output bit-exact vs truth hashes (see below). Hash = FNV-1a 64 of u16 LE samples (`lamaraw.fnv1a_u16`).
- [ ] Speed claim? Before/after **medians**, sequential runs, release build, **peak memory**. Numbers only from a real run; published figures only from `bench/BASELINE.md`.
- [ ] No camera RAW / sample / photo committed. No sample downloaded into the repo. Sample-based tests read the public corpus from `$LAMARAW_SAMPLES` only ([docs/TEST_DATA.md](docs/TEST_DATA.md)).
- [ ] CI passes. GitHub Actions (`.github/workflows/ci.yml`) run on every pull request; keep the local scripts working too (`scripts/test_all.sh` / `.ps1`).
- [ ] Empty / truncated / mutated input: error or finish. Never crash, hang, or over-allocate. Follow `docs/EDGE-CASES.md` when present.
- [ ] Memory: one output buffer; check `width * height * cpp` before alloc; watch peak RSS.
- [ ] Ported code keeps upstream copyright. License stays LGPL-compatible.
- [ ] Camera data only in `cameras/src/` TOML with origin `libraw` \| `rawmakase` \| `measured`. Recompile `cameras/cameras.rbcd` after edits.
- [ ] RawSpeed `cameras.xml` (CC-BY-SA 3.0): runtime cross-check only. Never merge into DB or source. Never feed it to the importer.
- [ ] Branch per format/feature. PR into `main`. Never commit to `main`.
- [ ] `blood check` and `blood test` pass. Prefer `scripts/test_all.sh` before opening a decoder PR.

## Truth hashes

On `main`:

- `corpus/manifest.tsv` — public corpus files with reference hashes
- [`bench/BASELINE.md`](bench/BASELINE.md) — hash comparison tables; disputed files listed there
- Synthetic DNG sidecars from `lamaraw-dev gen-synthetic` (exact pixels, no camera photos)

In progress on `test/truth`:

- `tests/truth/golden.tsv` — status `agreed` / `unconfirmed` / `disputed`
- `docs/TRUTH.md` — policy: LibRaw+RAWmakase agreement is preferred truth; disputed ≠ pass

Disputed examples (do not treat as a simple pass): Sony A7 III ARW `ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW`, Nikon D7100 NEF, GX85 RW2 (RawSpeed/rawler differ; LibRaw=RAWmakase), Canon sRAW, iPhone DNG cpp 3 vs 4, JPEG XL DNGs, Fuji S6500fd RAF.

DNG hashes LamaRaw already matches on `main` are in the Milestone 1 table in `bench/BASELINE.md`.

## Verify before opening a PR

1. `blood check` and `blood test` (and `--release` if you touched decode kernels). Run `scripts/test_all.sh`.
2. If you changed a decoder: truth hash on every public corpus sample you can run. Dump with `lamaraw bench --dump` and compare if hashes differ.
3. Hostile inputs: empty, 4-byte, truncated, random. Must not trap. Replay `tests/fuzz-crashes/*.bin` if you touched the decoder.
4. If you claim speed: same machine, sequential, medians, peak memory, before and after. Do not paste results from one machine as results from another.
5. `git status`: no `.dng` / `.raf` / `.cr3` / … and no files under `samples/`. Do not commit `tests/synthetic/out/` or `cameras.xml`.
6. Workflow changes keep `.github/workflows/ci.yml` passing on Linux, Windows and macOS.
7. Ported files still carry upstream notices.
8. README/status text still says **in progress (branch …)** for unmerged work.
9. Camera edits: origin tags present, `lamaraw-dev compile-cameras` succeeds, RawSpeed XML not copied in.

## What not to touch

- Do not commit `samples/` photos, bench file payloads, or downloaded RAW corpora.
- Do not commit RawSpeed `cameras.xml` or LibRaw/RawSpeed/rawler/RAWmakase source trees.
- Do not weaken or bypass the CI workflows or the privacy gate.
- Do not "fix" disputed hashes by matching the wrong reference.
- Do not rewrite `LICENSE`.
- Do not change published `bench/BASELINE.md` numbers without a new measured run on the same method.
- Do not implement HEIC/HEIF (on hold).
- `fmt/rw2` and `fmt/cr3` are behind current `main` (branched from the skeleton). Rebase before combining them with the DNG decoder; do not overwrite `main`'s `decoder/*.blood` with those older copies.

## Blood 0.0.28 pitfalls

From [`docs/blood-issues.md`](docs/blood-issues.md) on `main`:

1. **`Vec.filled<u16>` / `Vec.zeroed_u8` on Windows** do a single-threaded zero-fill (4.72 ms at 38 MB … 13.82 ms at 105 MB on an 8-core desktop CPU). That is 30–35% of DNG decode time on several files. Linux `filled` is lazy; Windows is not.
2. **`blood profile --asm`** is unsupported on `x86_64-pc-windows-msvc`. Use `--static` or `llvm-objdump`.

Also true in 0.0.28 (see `docs/blood-perf.md` on `docs/blood-perf` when you need the playbook):

- `let` is mutable; no `as` casts; interpolate with `$name` / `${expr}`.
- Hot loops: pre-slice buffers; `@overflow(wrap)` on bit/predictor kernels; `--release` for any timing (`--dev` is much slower).
- `blood bench` functions cannot `needs` Tasks/Fs; time parallel decode with `std.perf.now_ns()` in `main`.
- `std.ReadMap` from mmap is linear and must be closed on every path.
- Linking needs Clang 16+ and LLD.

RW2 notes on `fmt/rw2`: `docs/blood-issues-rw2.md` (`@inline(always)` helped one helper; measure, do not assume).

## Good first tasks

Drawn from real gaps. Check open PRs before starting; rebase onto `main`.

1. **Windows output allocation** — replace the serial `Vec.filled<u16>` tax (`docs/blood-issues.md`). `perf/lab` already routes DNG through `lamaraw.perf.alloc.output_u16`; Windows still needs a demand-zero path.
2. **TIFF JPEG / JPEG XL / ZSTD** compressions — listed as remaining gaps on `cursor/tiff-bigtiff-decoder-594b` (`docs/tiff-bench.md`).
3. **TIFF multipage** — that decoder currently keeps only the first image IFD.
4. **JPEG speed and memory** — `cursor/jpeg-decoder-facc` is bit-exact vs `djpeg -dct int` but slower than libjpeg-turbo; stream baseline decode into one output buffer.
5. **Phase One IIQ decoder** — planned; required for LibRaw/RawSpeed camera coverage.
6. **DNG JPEG XL** — `main` returns unsupported for compression 52546.
7. **Wire RW2 and CR3 into `decode_bytes`** after rebasing `fmt/rw2` and `fmt/cr3` onto current `main`.
8. **RAF / ARW / NEF / CR2 / PEF** format decoders (planned).
9. **mmap input** in the CLI (`std.sys.Fs.mmap_ro_os`) instead of reading the whole file; skip the full read when the header is already unsupported.
10. **Pixel-shift DNG memory** — 4383.7 MB peak working set on the 1.4 GB file (`bench/BASELINE.md`); file-read growth is the suspected cause.
11. **Finish truth harness** (`test/truth`) so every new decoder has golden-table verification.
12. **Camera database follow-ups**: measured overrides, new cameras, keep RawSpeed XML out of the tree. See `docs/cameras.md`.
13. **Land edge-case checklist** (`hardening/edge-cases`, PR #7) and keep new decoders on that list.

## Licensing (short)

Port LibRaw, RawSpeed, rawler (LGPL) and RAWmakase (MIT) with notices. LamaRaw stays LGPL-2.1-or-later. `cameras.xml` stays out of the repo.
