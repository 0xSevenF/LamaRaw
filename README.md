# LamaRaw

LamaRaw was formerly called RawBlood.

A decode-only camera RAW library, plus TIFF/BigTIFF and JPEG decoding, written in [Blood](https://blood-lang.org/) (Blood **0.0.28**, official installer, needs Clang/LLD). Licensed **LGPL-2.1-or-later**. Copyright Hazhir Ahmadzadeh.

Goal: beat RawSpeed, LibRaw, rawler, RAWmakase, libjpeg-turbo and libtiff on speed, especially on large files, using CPU cache optimization, SIMD and multi-core, while keeping output **bit-exact** and memory use low.

People and AI coding agents: start with [CONTRIBUTING.md](CONTRIBUTING.md). Agents should also read [AGENTS.md](AGENTS.md).

## What it is

Decoding means:

1. Parse the container (TIFF/DNG today; RAF, ARW, NEF, CR3/ISO BMFF, RW2, PEF, CR2, IIQ and the rest of the LibRaw/RawSpeed set as they land).
2. Read the metadata needed to interpret the sensor data: dimensions, bits per sample, black and white levels, CFA pattern, crop/active area, orientation, white balance and color matrices.
3. Decompress the sensor data into a plain array of raw CFA values.

TIFF/BigTIFF and JPEG decoding are part of the same library family: bit-exact pixels, low memory, decode only.

## What it is not

- No demosaicing, color conversion, tone mapping or rendering.
- No writing of output image formats, except dumps used for verification.
- HEIC/HEIF is on hold.

Support target: every camera LibRaw and RawSpeed support, including Phase One IIQ.

## Status

`main` currently decodes DNG, ships the unified camera database, and runs local synthetic tests plus a mutation fuzzer. Other formats and tooling live on open branches until they merge. Unmerged work is listed as **in progress (branch …)**.

| Format / piece | Status | Where |
| --- | --- | --- |
| DNG uncompressed + lossless JPEG (LJ92), tiled and stripped, both byte orders | **supported** | `main` (`decoder/dng.blood`) |
| DNG JPEG XL (compression 52546) | planned | returns unsupported on `main` |
| Floating-point DNG | planned | returns unsupported on `main` |
| Unified camera database | **supported** | `main` (`cameras/src/`, [`docs/cameras.md`](docs/cameras.md)) |
| Local synthetic DNG tests + mutation fuzzer | **supported** | `main` (`scripts/test_all.sh` / `.ps1`, [`docs/TESTING.md`](docs/TESTING.md)) |
| TIFF / BigTIFF (regular images) | in progress (`cursor/tiff-bigtiff-decoder-594b`, [PR #3](https://github.com/0xSevenF/LamaRaw/pull/3)) | `lamaraw-tiff` package on that branch |
| JPEG (JFIF/EXIF) | in progress (`cursor/jpeg-decoder-facc`, [PR #4](https://github.com/0xSevenF/LamaRaw/pull/4)) | `decoder/jpeg/` on that branch |
| Panasonic RW2 / Leica RWL | in progress (`fmt/rw2`) | format 4 bit-exact on the GX85 sample; other layouts implemented, untested |
| Canon CR3 | in progress (`fmt/cr3`) | ISO-BMFF parser + CRX codec; truth hashes in that branch's tests |
| Fujifilm RAF | planned | |
| Sony ARW / SR2 | planned | |
| Nikon NEF / NRW | planned | |
| Canon CR2 / CRW | planned | |
| Pentax PEF | planned | |
| Phase One IIQ | planned | |
| Other LibRaw / RawSpeed cameras | planned | |
| HEIC / HEIF | on hold | |
| Truth harness | in progress (`test/truth`) | `tests/truth/golden.tsv` |
| Speed lab | in progress (`perf/lab`, [PR #2](https://github.com/0xSevenF/LamaRaw/pull/2)) | |
| Blood performance playbook | in progress (`docs/blood-perf`) | `docs/blood-perf.md` on that branch |
| Edge-case checklist and fixtures | in progress (`hardening/edge-cases`, [PR #7](https://github.com/0xSevenF/LamaRaw/pull/7)) | `docs/EDGE-CASES.md` on that branch |
| Portable SIMD unpack, ARM64, C ABI | in progress (`port/arm64`) | [`docs/SIMD.md`](docs/SIMD.md), [`docs/PLATFORMS.md`](docs/PLATFORMS.md) |

On `main`, `lamaraw.decode_bytes` accepts classic TIFF containers that carry a DNGVersion tag. Other TIFF-based RAW formats return unsupported until their decoders land.

## Benchmarks

All numbers below are copied from [`bench/BASELINE.md`](bench/BASELINE.md). They were measured on an 8-core desktop CPU (16 threads), Windows 11 native, 2026-12-31. Decode time excludes file read. Median of 7 warm-cache runs, sequential on an idle CPU. LamaRaw build: Blood 0.0.28, `BLOOD_CPU=native`, `--release --opt 3 --lto thin`, 16 threads.

LamaRaw Milestone 1 (DNG, `lamaraw 0.1.0`):

| File | LamaRaw (ms) | Fastest baseline (ms) | Hash match |
| --- | ---: | --- | --- |
| Canon EOS-1D X DNG | 13.85 | 9.78 (RawSpeed) | exact |
| Fujifilm GFX 100 pixel-shift DNG | 891.83 | 1515.17 (rawler) | exact |
| Apple iPhone 12 Pro DNG | 32.17 | 40.76 (rawler) | exact |
| DJI Mavic 3 Pro DNG | 59.59 | 85.36 (rawler) | exact |
| Canon EOS 5DS DNG | 39.06 | 26.87 (RawSpeed) | exact |
| Fujifilm X-T50 DNG | 30.03 | 16.68 (RawSpeed) | exact |
| Panasonic DMC-GX85 DNG | 10.36 | 8.33 (RawSpeed) | exact |

From that file: LamaRaw beats LibRaw (single-thread and OpenMP), rawler and RAWmakase on all 7 supported DNGs, and is the fastest decoder overall on the GFX 100 pixel-shift, iPhone 12 Pro and DJI Mavic 3 Pro files. On the four Bayer/X-Trans predictor-1 DNGs where RawSpeed is still ahead, 30–35% of LamaRaw's time is Blood 0.0.28's single-threaded `Vec.filled<u16>` zeroing on Windows (see [`docs/blood-issues.md`](docs/blood-issues.md)).

Peak memory for the same machine is also in `bench/BASELINE.md` (section "Peak memory"). On the seven supported DNGs, LamaRaw's peak working set is lower than rawler's and RAWmakase's. The 1.4 GB pixel-shift DNG is the memory outlier (4383.7 MB working set).

Do not invent or round these figures. Re-measure with the bench scripts before claiming a speedup.

## Quick start

### Install Blood 0.0.28

Linux (Clang 16+ and LLD on `PATH`):

```sh
curl -fsSL https://blood-lang.org/install.sh -o /tmp/blood-install.sh
sh /tmp/blood-install.sh --version 0.0.28
export PATH="$HOME/.blood/bin:$PATH"
blood --version
```

Helpers: `scripts/install_blood.sh` (Linux) and `scripts/install_blood.ps1` (Windows).

Native Windows (experimental Blood support): Clang 16+, `lld-link.exe`, Visual Studio C++ tools and a Windows SDK. Installer:

```powershell
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/anomalyco/blood/v0.0.28/tools/install/install.ps1" -OutFile "$env:TEMP\blood-install.ps1"
& "$env:TEMP\blood-install.ps1" -Version 0.0.28
```

Details: [Blood on Windows](https://github.com/anomalyco/blood/blob/dev/docs/windows-bootstrap.md). Use a native Windows prompt for official benches (`bench/BASELINE.md` was recorded with no WSL).

### Build and test

From the repo root:

```sh
blood check
blood test
```

Full local suite (synthetic DNGs, release tests, mutation fuzzer):

```sh
scripts/test_all.sh          # Linux, 30 s fuzz
```

```powershell
powershell -File scripts/test_all.ps1
```

See [`docs/TESTING.md`](docs/TESTING.md). These scripts use synthetic fixtures only. Sample-based tests read the public corpus from `$LAMARAW_SAMPLES`; see [docs/TEST_DATA.md](docs/TEST_DATA.md).

Linux build:

```sh
BLOOD_CPU=native blood build lamaraw_cli.main -o lamaraw --release --opt 3 --lto thin
```

Windows build:

```powershell
$env:BLOOD_CPU = "native"
blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin
```

### `lamaraw bench`

```text
lamaraw bench [--runs N] [--dump out.raw] <file>...
```

Prints a TSV row per file: dimensions, levels, CFA, FNV-1a 64-bit hash of the u16 little-endian raw buffer, and median read/decode times. `lamaraw <file>` currently prints the format guessed from the extension; use `bench` to decode.

Full competitor runs over the public corpus in `$LAMARAW_SAMPLES`: `powershell -File bench\run_baselines.ps1 -Runs 7`. Peak memory: `powershell -File bench\run_memory.ps1`. See [`bench/README.md`](bench/README.md).

### Library API

```blood
provide { std.sys.Host, std.tasks.PoolTasks } {
    let bytes = std.sys.Fs.read(path)?
    let img = lamaraw.decode_bytes(bytes.view_of())?
    // img.width, img.height, img.cpp, img.bps
    // img.black, img.white, img.cfa, img.data: Vec<u16>
    let hash = lamaraw.fnv1a_u16(img.data.view_of())
}
```

`decode_bytes` needs `std.tasks.Tasks` and fails with `lamaraw.DecodeError` (`Unsupported`, `Corrupt`, `Io`).

Camera lookup:

```blood
let db = lamaraw.cameras.open_file("cameras/cameras.rbcd")?
let cam = lamaraw.cameras.lookup(db, "Canon", "EOS 5D Mark IV")?
```

## Repo layout (`main`)

| Path | Purpose |
| --- | --- |
| `decoder/` | `lamaraw` library: TIFF parser, LJ92, uncompressed unpack, DNG, camera loader, public API |
| `cabi/` | C ABI exports (`lamaraw_*`) |
| `include/lamaraw.h` | stable C header |
| `tiff/` | `lamaraw-tiff` package: regular TIFF / BigTIFF decode |
| `tiffcli/` | TIFF dump and benchmark CLI |
| `cli/` | `lamaraw-cli` (`lamaraw bench`) |
| `cameras/` | unified camera database: TOML sources, importer, compiler, `cameras.rbcd` |
| `docs/cameras.md` | camera database format, precedence, and licensing |
| `docs/API.md` | public Blood API and C ABI |
| `docs/CAMERA-UPDATES.md` | runtime camera tables and data-only releases |
| `docs/RELEASING.md` | semver, ABI check, deprecation |
| `docs/TESTING.md` | local synthetic tests and mutation fuzzer |
| `docs/blood-issues.md` | Blood 0.0.28 limits observed in this repo |
| `docs/SIMD.md` | portable SIMD unpack (in progress on `port/arm64`) |
| `docs/PLATFORMS.md` | Blood 0.0.28 target matrix (in progress on `port/arm64`) |
| `scripts/` | local test, fuzz, C ABI, and Blood install helpers |
| `tools/dev/` | Blood developer tools: camera compile/import/cross-check, synthetic DNG and edge generators, fuzzer runner |
| `tests/synthetic/` | exact-pixel tests against generated DNGs |
| `fuzz/` | mutation-fuzzer entry point |
| `bench/` | baseline tools and `BASELINE.md` |
| `corpus/` | public test corpus manifest and fetch script; sample files are never committed |
| `workspace.blood` | Blood workspace, toolchain 0.0.28 |
| `CONTRIBUTING.md` | how to help |
| `AGENTS.md` | machine-oriented guide for coding agents |

## Camera database

One unified LamaRaw camera database lives in `cameras/src/` (one TOML file per make). Every value is tagged with its origin (`libraw`, `rawmakase` or `measured`). `lamaraw-dev import-cameras` syncs the sources from pinned LibRaw and RAWmakase releases. `lamaraw-dev compile-cameras` writes `cameras/cameras.rbcd`, a sorted, hash-indexed binary table that `lamaraw.cameras` loads. Values stated in the RAW file itself (DNG tags, maker notes) override the table. See [docs/cameras.md](docs/cameras.md).

RawSpeed `cameras.xml` is used only by `lamaraw-dev crosscheck-rawspeed` at runtime of that tool.

## How to contribute

Read [CONTRIBUTING.md](CONTRIBUTING.md). Short version:

1. Branch per format or feature. Open a PR. Do not commit to `main`.
2. Keep output bit-exact against the truth hashes.
3. Speed claims need before/after medians, sequential runs, and peak memory.
4. Never commit camera RAW files or download samples into the repo. Tests read public samples only from `$LAMARAW_SAMPLES` ([docs/TEST_DATA.md](docs/TEST_DATA.md)).
5. Every change goes through a pull request; GitHub Actions CI (`.github/workflows/ci.yml`) must pass before merging. Local runners stay available (`scripts/test_all.sh` / `.ps1`).
6. Malicious or truncated input must error, not crash, hang or over-allocate.
7. Watch memory. Keep copyright notices on ported code.

The public API is documented in [docs/API.md](docs/API.md). C ABI builds use `scripts/build_lib.sh`, which builds the shared library only (`liblamaraw.so`, `liblamaraw.dylib` or `lamaraw.dll`). LamaRaw ships dynamically linked libraries only.

Supported platforms: Linux x64, Linux arm64, Windows x64 and macOS Apple Silicon. Intel macOS is not supported.

## Test data

Tests and benchmarks that need camera files use the public corpus described in [docs/TEST_DATA.md](docs/TEST_DATA.md). Download it with `corpus/fetch.sh` (or `corpus/fetch.ps1` on Windows) and point `LAMARAW_SAMPLES` at the download folder. Sample files are never committed.

## License and credits

LamaRaw is **LGPL-2.1-or-later**. See [LICENSE](LICENSE).

## Edge cases

Hand-crafted malicious inputs and the local runner are documented in `docs/EDGE-CASES.md`. Generate them with `lamaraw-dev gen-edge` and run `scripts/edge_tests.sh`. TIFF fixtures under `tests/edge/tiff/` are decoded by the TIFF/BigTIFF decoder.

Third-party code and data:

| Source | License | Use in LamaRaw |
| --- | --- | --- |
| [LibRaw](https://www.libraw.org/) | LGPL-2.1 / CDDL-1.0 | Porting code and camera data is allowed. Keep LibRaw copyright notices in ported files. |
| [RawSpeed](https://github.com/darktable-org/rawspeed) | LGPL-2.1 | Porting decoder code is allowed. Keep notices. |
| [rawler](https://github.com/dnglab/dnglab) | LGPL-2.1 | Porting is allowed with notices. Also a benchmark and correctness baseline. |
| [RAWmakase](https://github.com/pch/rawmakase) `rawmakase-raw` | MIT | Porting is allowed if the MIT notice is kept. |
| RawSpeed `data/cameras.xml` | **CC-BY-SA 3.0** | Runtime cross-check only. Never merge it into LamaRaw's camera database or source. The baseline build copies it locally; `.gitignore` keeps it out of git. |
