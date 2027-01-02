<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/lamaraw-logo-dark.svg">
  <img src="docs/assets/lamaraw-logo-light.svg" alt="LamaRaw" width="365">
</picture>

**Decode camera RAW. Keep every sample exact.**

LamaRaw is an open-source, decode-only RAW library written in [Blood](https://blood-lang.org/). It turns compressed sensor data into raw pixel buffers and metadata, without demosaicing, color conversion, tone mapping or rendering.

Built for photographic applications that need predictable memory use, parallel decoding and a native C ABI.

[![CI](https://github.com/0xSevenF/LamaRaw/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/0xSevenF/LamaRaw/actions/workflows/ci.yml) [![License: LGPL-2.1-or-later](https://img.shields.io/badge/license-LGPL--2.1--or--later-007ec6?style=flat)](LICENSE) [![Version: 0.2.0](https://img.shields.io/badge/version-0.2.0-555?style=flat)](CHANGELOG.md) [![Blood: 0.0.28](https://img.shields.io/badge/Blood-0.0.28-a91a36?style=flat)](https://blood-lang.org/)

[Quick start](#quick-start) · [Camera support](#camera-and-format-support) · [Performance](#performance) · [C API](#c-api) · [Contribute](#contribute)

## Why LamaRaw?

- **Pixel accuracy:** compare sensor data against independent reference decoders and record exact hashes.
- **Performance:** CPU cache optimization, portable SIMD, multi-core decoding and bounded working memory.
- **Integration:** Blood API, shared library and C ABI; no Python dependency.

The goal is broad camera coverage with correctness and measured performance first. LamaRaw was formerly called RawBlood.

## Camera and format support

**LamaRaw is under active development, not a drop-in replacement for every LibRaw/RawSpeed format yet.** The table distinguishes physical reference tests from synthetic or disputed evidence.

| Format | Current scope |
| --- | --- |
| DNG / generic TIFF CFA or LinearRaw | Uncompressed, lossless JPEG (LJ92) and verified native floating-point DNG; tiled/stripped, both byte orders. [Proof](bench/BASELINE.md#demand-zero-owned-dng-output-and-direct-rectangles-2026-12-31) |
| Canon CR2 / CR3 / CRW / legacy TIFF RAW | 227/268 selected samples have standard consensus-exact pixels, including 103/103 CR3; another 39 inputs have separate native-stage exact proof (including two explicit headerless layouts). Two reference disagreements are explained; no selected input lacks documented physical-stage evidence. [Sample status](docs/CANON_COVERAGE_STATUS.md) · [Native stages](docs/CANON_NATIVE_STAGE_EVIDENCE.md) |
| Fujifilm RAF | Native X-T50 lossless X-Trans match; other layouts synthetic-tested, legacy support pending. [Details](docs/RAF.md) |
| Nikon NEF/NRW | 51/242 selected standard consensus-exact; thirty-seven additional native stages separately exact: thirty-three compressed deterministic curves, two NRW stored-word modes and two Coolscan stored-RGB inputs (reference-stage differences retained). Metadata and further modes pending. [Nikon](docs/NEF.md) |
| Sony ARW/SR2 | Experimental, synthetic-tested; physical truth/metadata parity pending. [Sony](docs/ARW.md) |
| Panasonic RW2 / Leica RWL | Native GX85 matches selected references under a preserve-zero policy; other reference outputs disagree. V5–V7 synthetic-tested; no physical Leica proof. [Details](docs/RW2.md) |
| Olympus ORF · Pentax PEF | Experimental, synthetic-reference-tested only. [ORF](docs/ORF.md) · [PEF](docs/PEF.md) |
| Regular TIFF / BigTIFF | Separate `lamaraw-tiff` package, not dispatched by `lamaraw.decode_bytes`. [Proof](docs/tiff-bench.md) |

JPEG XL DNG and Phase One IIQ are planned; JPEG decoding is in development (identification only on main); HEIC/HEIF is on hold.

The unified camera database contains **1,736** provenance-tagged metadata records. The [camera backlog](docs/CAMERA_BACKLOG.md) tracks 1,929 make/model labels including aliases, and 1,382 SHA-pinned public samples. These inventory counts are not counts of supported camera bodies.

**See exactly what is tested:** [Support matrix](docs/SUPPORT_MATRIX.md) · [Camera backlog and evidence](docs/CAMERA_BACKLOG.md) · [Camera database](docs/cameras.md) · [Test data](docs/TEST_DATA.md)

### Platforms

Linux x64/arm64, Windows x64 and Apple Silicon macOS are supported build targets. Windows support in Blood is experimental. Android ARM64 (API 28) has an experimental cross-build; device execution is unverified. macOS Intel and iOS are not supported releases; iOS device/simulator static build/link feasibility is [experimental](docs/PLATFORMS.md#ios-feasibility-not-a-supported-build). Details: [Platforms](docs/PLATFORMS.md) · [Android](docs/ANDROID.md) · [Packaging](docs/PACKAGING.md).

## Performance

Selected **reference-verified** results, recorded on Windows on 2026-12-31 / 2027-01-01. Decode medians are in milliseconds; lower is better. Compare only the recorded paths and samples, not entire libraries.

| Public sample | LamaRaw output path | LamaRaw | RawSpeed |
| --- | --- | ---: | ---: |
| DJI FC6310 DNG | Mapped | **4.03** | 6.01 |
| Leica Q2 DNG | Mapped | **9.57** | 53.12 |
| Canon EOS 5DS CR2 | Vec, bounded | **97.27** | 183.98 |
| Canon EOS-1D X Mark II CR2 | Vec, bounded | **39.46** | 77.71 |
| Fujifilm X-T50 RAF | Mapped | **73.56** | 126.40 |

All five match the relevant recorded reference hashes. Mapped output is opt-in, not an implicit speedup of ordinary Vec or C ABI decoding. Memory varies by path and camera; CR3 and CRW have their own separately recorded runs.

**CR3:** In the latest equal single-CPU Linux comparison (six files, 264 exact runs), the R7 RAW control was ~1.15× faster than the fastest pinned LibRaw reference; CRAW cases required 1.36–1.67× its time while using ~5–15% less process RSS. [Measured native-stage timing and memory](docs/CANON_CR3_RECENT_JOINT_PERFORMANCE.md). Earlier Windows results remain in the benchmark history.

**Nikon compressed:** Ten independently verified deterministic native modes were 3.16–3.71× faster than the faster pinned LibRaw full-stage median on the equal single-CPU Linux comparison (2.87–3.78× with a 256 MiB budget); peak process memory was similar. [All 320 exact observations, paired ratios and RSS](docs/NEF_COMPRESSED_PERFORMANCE.md). Rawler/RawSpeed stage-mismatched timings are not compared.

[Full benchmark history, hashes and memory](bench/BASELINE.md) · [Run your own paired benchmark](bench/README.md)

More evidence: [DNG mapped ownership](bench/BASELINE.md#demand-zero-owned-dng-output-and-direct-rectangles-2026-12-31) · [CR2 bounded decode](bench/BASELINE.md#bounded-cr2-and-compact-dense-lj92-lookup-2027-01-01) · [CR3](bench/BASELINE.md#cr3-ctmd-reference-rerun-2027-01-01) · [CRW](bench/BASELINE.md#crw-native-ciff-linux-reference-subset-2027-01-01) · [Native RAF](bench/BASELINE.md#native-x-t50-raf-reference-benchmark-2027-01-01) · [RW2 preserve-zero](bench/BASELINE.md#native-dmc-gx85-v4-rw2-fixed-position-predictors-2027-01-01) · [Borrowed C ABI](bench/BASELINE.md#caller-borrowed-encoded-input-and-typed-output-2027-01-01) · [Earlier format experiments](bench/FORMATS.md).

These are sample-specific results, not a universal speed, memory, camera-support or metadata-parity claim.

## Quick start

Requires Blood **0.0.28**, Clang **16+** and a compatible linker (LLD on Linux; `lld-link`, Visual Studio C++ tools and Windows SDK on Windows).

1. Clone:

   ```sh
   git clone https://github.com/0xSevenF/LamaRaw.git
   cd LamaRaw
   ```

2. Install the pinned toolchain using [Linux/macOS](scripts/install_blood.sh) or [Windows](scripts/install_blood.ps1) instructions:

   ```sh
   scripts/install_blood.sh
   export PATH="$HOME/.blood/bin:$PATH"
   blood --version
   ```

3. Build, check and run:

   ```sh
   blood check
   BLOOD_CPU=native blood build lamaraw_cli.main -o lamaraw --release --opt 3 --lto thin
   ./lamaraw decode /path/to/sample.dng
   ./lamaraw bench --runs 7 /path/to/sample.dng
   ```

Windows PowerShell:

```powershell
powershell -File scripts/install_blood.ps1
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:PATH"
blood check
$env:BLOOD_CPU = "native"
blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin
.\lamaraw.exe decode C:\path\to\sample.dng
```

Use `BLOOD_CPU=generic` or leave it unset for portable builds. The CLI reports geometry, sample count and the FNV-1a hash of the little-endian u16 raw buffer; `bench` also reports timings.

## C API

Shared libraries: Linux `liblamaraw.so`, macOS `liblamaraw.dylib`, Windows `lamaraw.dll`.

```sh
scripts/build_lib.sh
clang -std=c11 -Wall -Wextra -I include examples/c/decode.c src/cabi/support/lamaraw_util.c -L build -Wl,-rpath,"$PWD/build" -llamaraw -o decode
./decode /path/to/sample.dng
```

The above is the Linux example. On Windows, use `powershell -File scripts/build_lib.ps1`. On macOS:

```sh
mkdir -p build
blood build lamaraw-cabi --emit cdylib --release -o build/liblamaraw.dylib --emit-header build/lamaraw_gen.h
sh scripts/filter_generated_header.sh build/lamaraw_gen.h
```

Read the [public C header](include/lamaraw.h), [C example](examples/c/decode.c), [Blood/C API guide](docs/API.md) and [borrowed input, caller output and lifetime contract](docs/API.md#borrowed-encoded-input-to-packed-native-u16-abi-1) · [CR3 indexed RAW images](docs/API.md#explicit-cr3-full-resolution-image-selection-abi-1).

## Contribute

**One camera, one reproducible fix, one pull request.** You do not need to implement a whole format to help.

Know of a RAW mode we have not verified? Share the camera model, exact mode, and a link to an already-public CC0 sample in an issue. No build is required. Please do not attach personal RAW files.

- [Choose a camera or unresolved mode](docs/CAMERA_BACKLOG.md). Missing licensed samples, metadata parity, malformed-input handling and regression tests are valuable work.
- [Open an issue](https://github.com/0xSevenF/LamaRaw/issues) with the camera, mode, toolchain, expected hash and observed result. Do not post private photos or embedded personal information.
- [Read the contribution guide](CONTRIBUTING.md) and [engineering standards](docs/ENGINEERING_STANDARDS.md), then work on a focused branch.

Run the checks before requesting review (install libtiff tools/development headers first; see [testing guide](docs/TESTING.md)):

```sh
blood check
scripts/test_all.sh
# Optional longer fuzz run:
scripts/test_all.sh 120
```

```powershell
powershell -File scripts/test_all.ps1
```

CI verifies Linux, Windows, macOS and the Android ARM64 cross-build. Keep the privacy gate unchanged, store RAW samples outside Git, and retain upstream notices. A speed claim needs same-file before/after medians and peak-memory evidence.

**Start here:** [Open issues](https://github.com/0xSevenF/LamaRaw/issues) · [Contributor guide](CONTRIBUTING.md) · [AI coding guide](AGENTS.md) · [Repository layout](docs/REPOSITORY_LAYOUT.md) · [Edge cases](docs/EDGE-CASES.md)

### Public test data

```sh
export LAMARAW_SAMPLES="$HOME/lamaraw-samples"
corpus/fetch.sh --tier ci -j 4
```

On Windows, set `$env:LAMARAW_SAMPLES` to a folder outside the repository and run `.\corpus\fetch.ps1 -Tier ci -Jobs 4`. See [test data policy and licensing](docs/TEST_DATA.md).

## License and credits

Copyright Hazhir Ahmadzadeh. [LGPL-2.1-or-later](LICENSE) (GNU Lesser General Public License, version 2.1 or any later version).

Thanks to [LibRaw](https://www.libraw.org/) (LGPL-2.1/CDDL-1.0), [RawSpeed](https://github.com/darktable-org/rawspeed) (LGPL-2.1), [rawler](https://github.com/dnglab/dnglab) (LGPL-2.1) and [RAWmakase](https://github.com/pch/rawmakase) (MIT). Original notices are retained on ported code and data. RawSpeed `cameras.xml` is CC-BY-SA 3.0 and used for cross-checking only, not incorporated into the LamaRaw camera database. See [camera metadata provenance](docs/cameras.md) and [releases](docs/RELEASING.md).
