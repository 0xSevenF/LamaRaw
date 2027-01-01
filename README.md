# LamaRaw

LamaRaw was formerly called RawBlood.

A decode-only camera RAW library, plus TIFF/BigTIFF and JPEG decoding, written in [Blood](https://blood-lang.org/) (Blood **0.0.28**, needs Clang/LLD). Licensed under **LGPL-2.1-or-later**. Copyright Hazhir Ahmadzadeh.

LamaRaw aims to decode faster than RawSpeed, LibRaw, rawler, RAWmakase, libjpeg-turbo and libtiff, especially on large files, using CPU cache optimization, SIMD and multiple cores, while keeping output **bit-exact** and memory use low.

[What it is](#what-it-is) · [Status](#status) · [Benchmarks](#benchmarks) · [Quick start](#quick-start) · [Using the C API](#using-the-c-api) · [Contributing](#contributing) · [Test data](#test-data) · [License and credits](#license-and-credits)

## What it is

Decoding means:

1. Parsing the container: DNG, generic TIFF and limited Canon CR2, CR3 and native CRW paths, plus experimental Sony ARW/SR2, Fujifilm RAF and Nikon NEF/NRW subsets, plus limited Panasonic RW2 V4-V7 paths and experimental Pentax PEF and Olympus ORF subsets, with IIQ and the rest of the LibRaw/RawSpeed set as they land.
2. Reading the metadata needed to interpret the sensor data: dimensions, bits per sample, black and white levels, CFA pattern, crop/active area, orientation, white balance and color matrices.
3. Decompressing the sensor data into a plain array of raw pixel values.

LamaRaw does not demosaic, convert colors, apply tone mapping or render images. It does not write image formats, apart from dumps used for verification. HEIC/HEIF is on hold.

The long-term goal is to support every camera that LibRaw or RawSpeed supports, including Phase One IIQ.

### Platforms

| Platform | Support |
| --- | --- |
| Linux x64 | Supported |
| Linux arm64 | Supported |
| Windows x64 | Supported (Blood support on native Windows is experimental) |
| macOS on Apple Silicon | Supported |
| macOS on Intel | Not supported |
| Android ARM64 (API 28) | Experimental cross-build; device execution not verified |
| iOS | Not supported; compiler static-archive/SDK feasibility pending |

LamaRaw is distributed as a shared library only: `liblamaraw.so`, `liblamaraw.dylib` or `lamaraw.dll`. The library, tests and developer tools use no Python. See [docs/PLATFORMS.md](docs/PLATFORMS.md).

## Status

The current version is **0.2.0**. The implementation decodes DNG, generic TIFF CFA/LinearRaw images and limited Canon CR2, CR3 and native CRW mosaic subsets. Fujifilm RAF has one physically verified native X-T50 lossless sample and synthetic mode tests; Sony ARW/SR2 and Nikon NEF/NRW have synthetic pixel tests only. Other format decoders remain in development.

| Format / feature | Decoder status | Notes |
| --- | --- | --- |
| DNG uncompressed + lossless JPEG (LJ92), tiled and stripped, both byte orders | **tested subset; optimization ongoing** | `src/decoder/dng.blood` |
| Generic TIFF CFA / LinearRaw (uncompressed and LJ92) | **supported** | Uses metadata stored in the file |
| Regular TIFF / BigTIFF images | **available** | Separate `lamaraw-tiff` package ([docs/tiff-bench.md](docs/tiff-bench.md)); not dispatched by `lamaraw.decode_bytes` |
| DNG JPEG XL (compression 52546) | planned | Returns unsupported |
| Floating-point DNG | planned | Returns unsupported |
| Sony ARW / SR2 | **experimental, synthetic-tested** | ARW2, packed12 and contiguous uncompressed prototype; physical truth and metadata parity pending; [docs/ARW.md](docs/ARW.md) |
| Nikon NEF / NRW | **experimental, synthetic-tested** | Strict CFA word/packed12/14 strips plus 12/14-bit identity lossless and bounded regular-grid lossy Huffman prototypes; other special RAW modes pending; [docs/NEF.md](docs/NEF.md) |
| Canon CR3 RAW/CRAW | **limited, tested subset** | 22 exact public full-mosaic inputs; scoped parallel CRX decoder, mapped output and partial native CTMD metadata; [docs/CR3.md](docs/CR3.md) |
| Fujifilm RAF | **limited, tested subset** | One native X-T50 lossless X-Trans exact against four references; embedded TIFF and other compressed layouts synthetic-tested only; legacy support pending; [docs/RAF.md](docs/RAF.md) |
| Olympus ORF / OM System | **experimental, synthetic-reference-tested** | Strict 12-bit single-strip adaptive mosaic; six generated variants exact against pinned RawSpeed entropy decoder; no physical proof; [docs/ORF.md](docs/ORF.md) |
| Pentax PEF | **experimental, synthetic-reference-tested** | 12/14-bit compression 65535, strict legacy/modern canonical Huffman, eight synthetic variants exact against RawSpeed; no physical proof; [docs/PEF.md](docs/PEF.md) |
| Canon CR2 mosaic (lossless JPEG predictor 1) | **limited, tested subset** | 64 public full-mosaic samples; row-aligned predictor-1 restarts synthetic-reference-tested; sRAW/mRAW and other layouts unsupported; [docs/CR2.md](docs/CR2.md) |
| Panasonic RW2 / Leica RWL | **limited, reference-disputed subset** | Native V4 GX85 exact vs LibRaw, RAWmakase and RawSpeed with interpolation disabled; default references disagree; five V5-V7 synthetic-reference layouts only, no physical Leica proof; [docs/RW2.md](docs/RW2.md) |
| JPEG (JFIF/EXIF) | in development | `main` can only identify JPEG files |
| Canon CRW native CIFF | **limited, tested subset** | 7 exact public native CRWs; 1 disputed; CHDK dumps unsupported; [docs/CRW.md](docs/CRW.md) |
| Phase One IIQ | planned | |
| HEIC / HEIF | on hold | |
| Compiled camera metadata database | **available** | 1,736 provenance-tagged database records; [docs/cameras.md](docs/cameras.md) |
| Camera and RAW-mode backlog | **tracked** | 1,929 distinct make/model labels (including aliases), 1,375 SHA-pinned public RAW samples; [camera backlog](docs/CAMERA_BACKLOG.md) |
| CR2 public truth evidence | **64 samples exact** | Live LibRaw and agreed physical reference hashes; 21 Windows cases also checked against live RawSpeed and partial metadata; [CR2 evidence](docs/CR2.md) |
| DNG public truth evidence | **6 samples exact** | Live LibRaw and RawSpeed pixel/dimension matches; regular CLI and typed C ABI performance measured separately; [DNG evidence](bench/BASELINE.md#demand-zero-owned-dng-output-and-direct-rectangles-2026-12-31) |
| C ABI shared library | **available** | [include/lamaraw.h](include/lamaraw.h) |
| DNG as-shot neutral metadata | Exact tag values exposed through an additive ABI-1 accessor | Synthetic memory/path/I/O cases; not full LibRaw white-balance parity |
| Portable SIMD unpack | **available** | [docs/SIMD.md](docs/SIMD.md) |

The 1,736 imported records and 1,929 inventory labels are different counts; neither is a count of supported camera bodies. The camera database contains metadata for many more cameras than the current decoders on `main` can open. Generate a [tested camera and format matrix](docs/SUPPORT_MATRIX.md) to distinguish real decoder checks from metadata and public references. Unknown cameras can still be decoded when a DNG or generic TIFF file carries the required metadata.

## Benchmarks

Lower times are faster. All measurements below are from an 8-core desktop CPU (16 threads) running native Windows, recorded on 2026-12-31. Formats were benchmarked separately, so these are not results from one combined run.

### Current public DNG benchmark (0.2.0)

Six SHA-verified public DNGs, exact against live LibRaw and RawSpeed. All six are faster using the specified standalone decoder path. Timings include parse, output allocation and decode, exclude file read, and use seven release decodes per process across alternating process triples (eleven for mapped, five for dense LJ92). The prior column is the earlier review-branch Vec decoder. See [mapped owner and rectangle proof](bench/BASELINE.md#demand-zero-owned-dng-output-and-direct-rectangles-2026-12-31) for hashes, memory and regression controls.

| Public camera | LamaRaw output path | Prior Vec ms | Current LamaRaw ms | RawSpeed ms |
| --- | --- | ---: | ---: | ---: |
| Apple iPhone 6s Plus | Mapped | 9.93 | **4.70** | 5.78 |
| DJI FC6310 | Mapped | 10.75 | **4.03** | 6.01 |
| Leica M10-R | Vec, bounded LJ92 | 92.98 | **93.02** | 182.51 |
| Leica Q2 | Mapped | 25.86 | **9.57** | 53.12 |
| Pentax 645Z | Vec, bounded LJ92 | 144.40 | **143.78** | 201.42 |
| Pentax K-5 II s | Vec, bounded LJ92 | 37.96 | **37.23** | 73.36 |

Mapped output is a real opt-in Blood API with an OS-owned uint16 buffer, measured through bench-mapped; it is not an implicit upgrade of every Vec or C ABI path. Dense single-strip LJ92 uses bench. All six pixel hashes match exactly, but memory varies by mode and camera. Do not infer all DNG modes, metadata parity or application/GPU integration from this subset.

The earlier [adaptive-band and typed C ABI measurements](bench/BASELINE.md#dng-adaptive-band-scheduling-and-typed-output-c-abi-2026-12-31) and [bounded LJ92 measurements](bench/BASELINE.md#bounded-single-strip-lossless-jpeg-dng-2026-12-31) remain recorded. The C ABI benchmark uses a different timing boundary.


### Expanded public derived DNG benchmark (2027-01-01)

Four separately SHA-verified lossless mosaic DNGs converted from CC0 RawDB RAWs, all exact against LibRaw and RawSpeed. Latest mapped paired benchmark:

| Derived DNG | Prior mapped ms | LamaRaw mapped ms | RawSpeed ms |
| --- | ---: | ---: | ---: |
| Canon EOS-1D X Mark II | 9.48 | **9.53** | 9.98 |
| Canon EOS 5DS | 20.78 | **20.76** | 24.07 |
| Panasonic DMC-GX85 | 8.24 | 8.21 | 8.18 |
| Fujifilm X-T50 | 18.37 | **15.81** | 17.63 |

X-T50 now leads RawSpeed (1.12x by paired median, 13.94% lower decode time versus prior); the three other inputs are unchanged by this C1 optimization. GX85 is effectively tied. [Latest native rectangle benchmark and methods](bench/BASELINE.md#native-c1-mapped-lossless-dng-rectangles-2027-01-01). [Original derived DNG provenance](bench/BASELINE.md#public-derived-lossless-dng-corpus-2027-01-01). Derived DNG inputs do not increase native camera coverage; all four exact but no universal DNG claim. The subsequent [caller-owned slice benchmark](bench/BASELINE.md#native-c1-caller-owned-slice-dng-optimization-2027-01-01) reduces X-T50 typed C ABI median from 20.35 to 17.99 ms (11.67% paired reduction) with all ten public DNGs exact through Vec, byte and typed output.

### Native CRW benchmark (Linux, 2027-01-01)

Seven SHA-pinned native CRWs match the agreed manifest, live LibRaw and both
C ABI pixel outputs. The grouped reconstruction is 11.7–18.1% faster than
the scalar path on six low-plane inputs; the high-only G1 control is nearly
unchanged. In this separate generic Linux x64 run, LamaRaw is 2.14–2.47x
faster than non-OpenMP LibRaw by paired medians. This is not a comparison
against RawSpeed or Windows benchmarks. See [exact input and metadata proof](docs/CRW.md)
and [all per-run timings](bench/BASELINE.md#crw-native-ciff-linux-reference-subset-2027-01-01).

### Current public CR3 benchmark (0.2.0, 2027-01-01)

Two SHA-verified Canon RAW/CRAW samples match live LibRaw, RAWmakase and
rawler. Mapped output decodes directly into a demand-zero owner; all
three reference decoders are slower in this five-group run.

| Public CR3 | LamaRaw Vec ms | LamaRaw mapped ms | Fastest reference ms |
| --- | ---: | ---: | ---: |
| EOS RP CRAW | 47.22 | **43.31** | 66.92 (LibRaw OpenMP) |
| EOS R6 Mark II RAW | 49.66 | **44.63** | 52.95 (LibRaw OpenMP) |

RawSpeed cannot decode these CR3 samples. See [current CR3 proof](bench/BASELINE.md#cr3-ctmd-reference-rerun-2027-01-01)
for paired ratios, other reference results and peak memory. This is two
verified physical inputs, not all 97 Canon CR3 corpus entries or complete
metadata parity.

### Native Fujifilm X-T50 RAF benchmark (2027-01-01)

Native 14-bit lossless X-Trans RAF, exact against all four live references.
Seven rotating process groups, seven warm decode runs per process.

| LamaRaw mapped | LamaRaw Vec | RawSpeed | LibRaw OpenMP | RAWmakase | rawler |
| ---: | ---: | ---: | ---: | ---: | ---: |
| **73.56 ms** | 82.85 ms | 126.40 ms | 180.41 ms | 236.57 ms | 182.75 ms |

Mapped is 1.70x faster than RawSpeed by paired median ratio on this file,
with 123.64 MiB peak working set versus 131.60 MiB.
[Methods, memory, raw measurements and limits](bench/BASELINE.md#native-x-t50-raf-reference-benchmark-2027-01-01).
This is not the derived X-T50 DNG or proof of all RAF modes.

### Native Panasonic DMC-GX85 RW2 benchmark (2027-01-01)

Native V4 12-bit GX85. Candidate pixels exactly match LibRaw, RAWmakase and
RawSpeed with bad-pixel interpolation disabled; default RawSpeed and rawler
remain disputed. Seven paired rotating groups, seven warm runs per process.

| LamaRaw mapped | LamaRaw Vec | RawSpeed preserve-zero | LibRaw OpenMP | RAWmakase |
| ---: | ---: | ---: | ---: | ---: |
| **3.25 ms** | 6.52 ms | 6.24 ms | 95.51 ms | 9.22 ms |

Mapped is 1.91x faster than exact-output RawSpeed and 29.41x LibRaw by paired
median ratio. The generic mapped candidate was 6.26 ms. Mapped peak working
set 55.66 MiB vs exact RawSpeed 59.20 MiB, but private peak is slightly higher.
[Full results and reference-dispute evidence](bench/BASELINE.md#native-dmc-gx85-v4-rw2-fixed-position-predictors-2027-01-01).
Only the named sample and decode policy are verified.

### Historical DNG baseline (Milestone 1, 0.1.0)

Source: [`bench/BASELINE.md`](bench/BASELINE.md). Decode time excludes file read. Median of 7 warm-cache runs, sequential on an idle CPU. LamaRaw Milestone 1 (`lamaraw 0.1.0`): Blood 0.0.28, `BLOOD_CPU=native`, `--release --opt 3 --lto thin`, 16 threads.

| File | LamaRaw (ms) | Fastest baseline (ms) | Hash match |
| --- | ---: | --- | --- |
| Canon EOS-1D X DNG | 13.85 | 9.78 (RawSpeed) | exact |
| Fujifilm GFX 100 pixel-shift DNG | 891.83 | 1515.17 (rawler) | exact |
| Apple iPhone 12 Pro DNG | 32.17 | 40.76 (rawler) | exact |
| DJI Mavic 3 Pro DNG | 59.59 | 85.36 (rawler) | exact |
| Canon EOS 5DS DNG | 39.06 | 26.87 (RawSpeed) | exact |
| Fujifilm X-T50 DNG | 30.03 | 16.68 (RawSpeed) | exact |
| Panasonic DMC-GX85 DNG | 10.36 | 8.33 (RawSpeed) | exact |

In this historical run, LamaRaw beat LibRaw (single-thread and OpenMP), rawler and RAWmakase on seven tested DNGs, and led on three files. RawSpeed led on four Bayer/X-Trans predictor-1 files; 30-35% of the measured time was Blood 0.0.28's single-threaded zeroing on Windows (see [docs/blood-issues.md](docs/blood-issues.md)). These measurements are historical, not a current-main performance claim. DNG format and performance coverage are still in development; rebenchmark current main before any new speed or memory claim.

Peak memory for the same machine is also in `bench/BASELINE.md` (section "Peak memory"). On the seven supported DNGs, LamaRaw's peak working set is lower than rawler's and RAWmakase's. The 1.4 GB pixel-shift DNG is the memory outlier (4383.7 MB working set).

### CR2 mosaic integration

Twenty-one public CR2 mosaic files were reference-verified through the CLI and C ABI, with separate native metadata checks. The [final combined regression](docs/SUPPORT_MATRIX.md#final-combined-windows-regression-2027-01-01) rechecks these 21 CR2 files, two CR3, six native/four derived DNG, native X-T50 RAF and GX85 RW2 under its recorded preserve-zero policy. Two of these were timed against RawSpeed; the larger set is correctness evidence, not a new performance claim. The [separate, reproducible CR2 integration benchmark](bench/BASELINE.md#cr2-mosaic-integration-public-reference-subset-2026-12-31) records timing, peak memory and comparison limits; see [CR2.md](docs/CR2.md) for metadata gaps and supported scope.

The additive borrowed-input C ABI also accepts a caller-owned encoded RAW
span and emits packed native u16 without retaining an input file handle or
making a full API-boundary copy. [Shape, lifetime and memory contract](docs/API.md#borrowed-encoded-input-to-packed-native-u16-abi-1). On the seven exact public Windows comparisons, the borrowed path lowers 5DS private commit from 211.48 to 153.43 MiB and 645Z from 221.36 to 151.80 MiB. It is optional; DJI decoding trades lower private commit for slightly longer decode. [Paired proof](bench/BASELINE.md#caller-borrowed-encoded-input-and-typed-output-2027-01-01).
### Bounded CR2 and dense lossless DNG benchmark (2027-01-01)

Same public SHA-verified files and exact pixel hashes against live LibRaw
and RawSpeed. Ordinary Vec and caller-owned typed ABI are separate paths.

| Public camera | Prior/new Vec ms | Prior/new typed ms | RawSpeed ms | Vec peak WS prior/new MiB |
| --- | ---: | ---: | ---: | ---: |
| Canon EOS 5DS CR2 | 107.15 / **97.27** | 81.12 / **72.28** | 183.98 | 240.88 / **167.04** |
| Canon EOS-1D X Mark II CR2 | 42.69 / **39.46** | 33.03 / **29.25** | 77.71 | 99.85 / **74.11** |
| Leica M10-R DNG | 87.17 / **77.58** | 66.39 / **55.87** | 182.14 | 139.12 / 139.19 |
| Pentax 645Z DNG | 137.08 / **121.71** | 109.92 / **93.93** | 200.44 | 174.34 / 174.32 |
| Pentax K-5 II s DNG | 35.57 / **32.37** | 27.86 / **24.38** | 72.27 | 60.91 / 60.95 |

The two CR2 Vec paths are 1.90x and 1.97x faster than RawSpeed by paired
median ratios, with 26-31% less peak working set than prior LamaRaw.
Three dense DNG Vec paths are 1.65-2.35x faster than RawSpeed; the iPhone
and DJI ordinary Vec controls remain behind. [Complete paired methods,
typed comparisons, private memory and exact evidence](bench/BASELINE.md#bounded-cr2-and-compact-dense-lj92-lookup-2027-01-01).
No universal format, speed, memory or metadata claim.

### Historical other-format benchmarks (development branches)

Source and measurement details: [`bench/FORMATS.md`](bench/FORMATS.md). These are archived measurements from earlier development branches, not evidence of current decoder or physical-camera coverage. Speedup is the other library's time divided by LamaRaw's time.

| Format | Camera / mode | LamaRaw (ms) | Fastest other library (ms) | Speedup | Output match |
| --- | --- | ---: | --- | ---: | --- |
| Sony ARW | Sony A7 III / compressed ARW2 | 7.88 | 11.45 (RawSpeed) | 1.45× | exact |
| Sony ARW | Sony A7R IVA / uncompressed | 15.32 | 17.65 (RawSpeed) | 1.15× | exact |
| Sony SR2 | Sony DSC-R1 / uncompressed | 2.76 | 2.91 (RAWmakase) | 1.05× | exact |
| Nikon NEF | Nikon D7100 / 14-bit lossless Huffman | 21.65 | 50.71 (RAWmakase) | 2.34× | exact |
| Nikon NEF | Nikon Z6 / 14-bit lossy type 2 | 21.99 | 49.26 (RAWmakase) | 2.24× | exact vs LibRaw |
| Nikon NEF | Nikon D800 / 12-bit uncompressed | 15.82 | 29.42 (rawler) | 1.86× | exact |
| Nikon NEF | Nikon D800 / 14-bit uncompressed | 16.81 | 23.54 (RAWmakase) | 1.40× | exact |
| Nikon NRW | Nikon COOLPIX P7100 / 12-bit uncompressed | 3.93 | 4.70 (rawler) | 1.20× | exact |
| Canon CR3 | Canon EOS RP / C-RAW | 52.36 | 65.28 (LibRaw OpenMP) | 1.25× | exact |
| Canon CR3 | Canon EOS R6 Mark II / sample 1 | 52.02 | 52.27 (LibRaw OpenMP) | 1.00× | exact |
| Canon CR3 | Canon EOS R6 Mark II / sample 2 | 46.27 | 63.36 (LibRaw OpenMP) | 1.37× | exact |
| Canon CR3 | Canon EOS R6 Mark II / sample 3 | 47.94 | 56.65 (LibRaw OpenMP) | 1.18× | exact |
| Pentax PEF | Pentax K-3 II / 14-bit Huffman | 34.64 | 45.70 (RAWmakase) | 1.32× | exact |
| Pentax PEF | Pentax K-5 II s / 14-bit Huffman | 21.49 | 30.93 (RAWmakase) | 1.44× | exact |
| Canon CR2 | Canon EOS 5D Mark IV / lossless JPEG 14-bit | in progress | 107.60 (RawSpeed) | — | — |
| Canon CR2 | Canon EOS 5DS / lossless JPEG 14-bit | in progress | 213.67 (RawSpeed) | — | — |
| Canon CR2 | Canon EOS-1D X / lossless JPEG 14-bit | in progress | 74.58 (RawSpeed) | — | — |

#### Fujifilm RAF

| Format | Camera / mode | LamaRaw (ms) | RawSpeed, same session (ms) | Speedup | Output match |
| --- | --- | ---: | --- | ---: | --- |
| Fujifilm RAF | Fujifilm GFX100 / compressed | 200.7 | 261.2 (RawSpeed) | 1.30× | exact |
| Fujifilm RAF | Fujifilm X-H1 / compressed | 72.7 | 94.7 (RawSpeed) | 1.30× | exact |
| Fujifilm RAF | Fujifilm X-T3 / compressed | 74.3 | 99.7 (RawSpeed) | 1.34× | exact |
| Fujifilm RAF | Fujifilm GFX100 II / uncompressed | 16.1 | 30.7 (RawSpeed) | 1.91× | exact |
| Fujifilm RAF | Fujifilm X-T5 / uncompressed | 6.8 | 12.1 (RawSpeed) | 1.78× | exact |
| Fujifilm RAF | Fujifilm X-T2 / uncompressed | 4.8 | 7.4 (RawSpeed) | 1.54× | exact |
| Fujifilm RAF | Fujifilm F600EXR / 12-bit packed | 1.8 | 7.8 (RawSpeed) | 4.33× | exact |
| Fujifilm RAF | Fujifilm X100S / uncompressed | 3.4 | 5.3 (RawSpeed) | 1.56× | exact |
| Fujifilm RAF | Fujifilm S6500fd / SuperCCD | 1.6 | 17.9 (RawSpeed) | 11.19× | exact |

The Fujifilm RAF benchmark compared LamaRaw only with RawSpeed in the same session. In a separate baseline run, RawSpeed decoded GFX100 compressed in 197.81 ms and rawler decoded F600EXR in 1.38 ms, both faster than LamaRaw on those files. Several other separate baseline results were also faster than the same-session RawSpeed times; see [bench/FORMATS.md](bench/FORMATS.md) for the full comparison.

Nikon Z6 output matches LibRaw; some other libraries round its lossy decompression differently. The JPEG decoder is in development and currently takes about twice as long as libjpeg-turbo.

When publishing your own results, compare the same files before and after a change using the [benchmark scripts](bench/README.md), and include peak memory.

## Quick start

### Install Blood 0.0.28

Linux x64/arm64 and macOS on Apple Silicon (Clang 16+ and a compatible linker on `PATH`; LLD on Linux):

```sh
curl -fsSL https://blood-lang.org/install.sh -o /tmp/blood-install.sh
sh /tmp/blood-install.sh --version 0.0.28
export PATH="$HOME/.blood/bin:$PATH"
blood --version
```

Native Windows: Clang 16+, `lld-link.exe`, Visual Studio C++ tools and a Windows SDK.

```powershell
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/anomalyco/blood/v0.0.28/tools/install/install.ps1" -OutFile "$env:TEMP\blood-install.ps1" -UseBasicParsing
& "$env:TEMP\blood-install.ps1" -Version 0.0.28
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:PATH"
blood --version
```

See [Blood on Windows](https://github.com/anomalyco/blood/blob/dev/docs/windows-bootstrap.md) for details. Wrapper scripts are available in [scripts/install_blood.sh](scripts/install_blood.sh) and [scripts/install_blood.ps1](scripts/install_blood.ps1).

### Build and test

```sh
git clone https://github.com/0xSevenF/LamaRaw.git
cd LamaRaw
blood check
```

The full test suite needs libtiff to generate its TIFF reference fixtures (for example `libtiff-dev` and `libtiff-tools` on Debian/Ubuntu). See [docs/TESTING.md](docs/TESTING.md).

```sh
scripts/test_all.sh          # 30 s fuzz
scripts/test_all.sh 120      # 120 s fuzz
```

This builds the developer tools, generates synthetic fixtures, runs the release tests, fuzzes the decoder and checks the C ABI.

Windows PowerShell:

```powershell
powershell -File scripts/test_all.ps1
```

The Windows suite generates the TIFF reference corpus and runs C and C++ ABI consumers against the built DLL. Install libtiff tools and development headers first; see [docs/TESTING.md](docs/TESTING.md).

To run the tests manually on Linux after generating fixtures:

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
./lamaraw-dev gen-synthetic --out tests/synthetic/out
./lamaraw-dev gen-tiff-corpus --out build/tiff-corpus
export LAMARAW_ROOT="$PWD"
export LAMARAW_SYNTH="$PWD/tests/synthetic/out"
export LAMARAW_TIFF_CORPUS="$PWD/build/tiff-corpus"
blood test
```

Build the command-line tool, optimized for the CPU of the machine doing the build:

```sh
BLOOD_CPU=native blood build lamaraw_cli.main -o lamaraw --release --opt 3 --lto thin
./lamaraw decode tests/synthetic/out/uncomp16.dng
```

```powershell
$env:BLOOD_CPU = "native"
blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin
.\lamaraw.exe decode tests/synthetic/out/uncomp16.dng
```

For a binary that runs on other CPUs, leave `BLOOD_CPU` unset or use `BLOOD_CPU=generic`. On Linux and macOS, `scripts/build_portable.sh` builds the generic version.

### Command-line tool

```text
lamaraw decode [--serial] <file>
lamaraw bench [--runs N] [--dump out.raw] [--max-memory BYTES] [--plane N] <file>...
lamaraw <file>
```

`decode` decodes one file and prints its dimensions, sample count and hash. `bench` prints a TSV row per file with dimensions, levels, CFA, the FNV-1a 64-bit hash of the u16 little-endian raw buffer, and median read and decode times (default: 5 runs). Given only a file name, `lamaraw` prints the format guessed from the extension.

To compare against other libraries on the public corpus in `$LAMARAW_SAMPLES`, first build the baseline tools as described in [bench/README.md](bench/README.md), then run:

```powershell
powershell -File bench\run_baselines.ps1 -Runs 7
powershell -File bench\run_memory.ps1
```

### Using the Blood API

This example is a complete `main` function for a Blood package that depends on `lamaraw`, such as [tools/cli/](tools/cli/). It decodes a file and looks up a camera:

```blood
pub fn main() fails { std.sys.IoError, lamaraw.DecodeError, lamaraw.cameras.CameraError } {
    let path = "tests/synthetic/out/uncomp16.dng"
    provide { std.sys.Host, std.tasks.PoolTasks, lamaraw.alloc.Mem } {
        let bytes = std.sys.Fs.read(path)?
        let img = lamaraw.decode_bytes(bytes.view_of())?
        // img.width, img.height, img.cpp, img.bps
        // img.black, img.white, img.cfa, img.data: Vec<u16>
        let hash = lamaraw.fnv1a_u16(img.data.view_of())
        let db = lamaraw.cameras.open_file("cameras/cameras.rbcd")?
        let cam = lamaraw.cameras.lookup(db, "Canon", "EOS 5D Mark IV")?
    }
}
```

`decode_bytes` needs `std.tasks.Tasks` and `lamaraw.alloc.Mem`, and fails with `lamaraw.DecodeError` (`Unsupported`, `Corrupt`, `Io`, `Limit`, `Invalid` or `CameraDb`). The `lamaraw.api` module also provides metadata probing, region decoding and decoding into caller-provided buffers. See [docs/API.md](docs/API.md).

## Using the C API

C, C++ and other languages can call LamaRaw through the C ABI in [include/lamaraw.h](include/lamaraw.h). Build the shared library.

Linux:

```sh
scripts/build_lib.sh                 # -> build/liblamaraw.so
```

macOS on Apple Silicon:

```sh
mkdir -p build
blood build lamaraw-cabi --emit cdylib --release -o build/liblamaraw.dylib --emit-header build/lamaraw_gen.h
```

```powershell
powershell -File scripts/build_lib.ps1   # Windows -> build\lamaraw.dll
```

Compile and run the [C example](examples/c/decode.c) on Linux:

```sh
clang -std=c11 -Wall -Wextra -I include examples/c/decode.c src/cabi/support/lamaraw_util.c -L build -Wl,-rpath,"$PWD/build" -llamaraw -o decode
./decode tests/synthetic/out/uncomp16.dng
```

A caller creates a context with `lamaraw_context_create_opts`, opens a file with `lamaraw_open_path`, decodes into its own buffer with `lamaraw_decode`, and releases the handles with `lamaraw_file_destroy` and `lamaraw_context_destroy`. On Linux and macOS, `scripts/test_c.sh` builds and runs the C tests. On Windows, `powershell -File scripts/check_abi.ps1 -Lib build\lamaraw.dll` checks PE exports and `powershell -File scripts/test_c.ps1` builds and runs real C/C++ clients. See [docs/PACKAGING.md](docs/PACKAGING.md) for packaging.

## Camera database

One unified camera database lives in [cameras/src/](cameras/src/) (one TOML file per make). Every value is tagged with its origin (`libraw`, `rawmakase` or `measured`). Build the developer tool with `blood build lamaraw_dev.main --release -o lamaraw-dev`. `lamaraw-dev import-cameras` syncs the sources from pinned LibRaw and RAWmakase releases, and `lamaraw-dev compile-cameras` writes `cameras/cameras.rbcd`, a sorted, hash-indexed binary table that `lamaraw.cameras` loads.

Values stated in the RAW file itself (DNG tags, maker notes) override the camera table. Runtime camera table updates are described in [docs/CAMERA-UPDATES.md](docs/CAMERA-UPDATES.md). RawSpeed `cameras.xml` is used only by `lamaraw-dev crosscheck-rawspeed` to compare the two databases.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request. A guide for AI coding assistants is in [AGENTS.md](AGENTS.md).

1. Create a branch for each format or feature and open a pull request. Changes reach `main` only through pull requests.
2. Keep output bit-exact against the reference results, and add a test for each decoder fix.
3. Support speed claims with before/after median times, sequential runs and peak memory.
4. Keep camera RAW files and downloaded samples out of the repository.
5. Malformed or truncated input must return an error without crashing, hanging or allocating excessive memory.
6. Keep memory use low, and retain copyright notices on ported code.
7. Use Blood, C/C++, Rust, shell or PowerShell. The project does not use Python, including for developer tools.

### Continuous integration

[GitHub Actions CI](.github/workflows/ci.yml) runs on every pull request and every push to `main`, on Linux x64, Windows x64 and macOS on Apple Silicon. It builds the shared library, command-line tool and developer tools, runs importer, unit, truth-hash and edge-case tests with synthetic fixtures, runs a short fuzzing session, checks the C ABI and runs the privacy check. These checks must pass before merging. Linux arm64 tests can be run locally under QEMU with `scripts/test_arm64_qemu.sh`.

Pushing a `vX.Y.Z` tag runs the [release workflow](.github/workflows/release.yml), which builds shared libraries for all four supported platforms, including Linux arm64. See [docs/RELEASING.md](docs/RELEASING.md).

### Malformed input tests

The edge-case suite is separate from the full test runner:

```sh
LAMARAW_ROOT="$PWD" LAMARAW_SYNTH="$PWD/tests/synthetic/out" LAMARAW_TIFF_CORPUS="$PWD/build/tiff-corpus" scripts/edge_tests.sh 5
```

It generates malformed and truncated inputs, including TIFF fixtures in `tests/edge/tiff/`. On Windows, use `powershell -File scripts/edge_tests.ps1`. See [docs/EDGE-CASES.md](docs/EDGE-CASES.md).

### Repository layout

| Path | Purpose |
| --- | --- |
| [src/decoder/](src/decoder/) | `lamaraw` library: TIFF parser, lossless JPEG, uncompressed unpack, DNG, camera loader, public API |
| [src/cabi/](src/cabi/), [src/cabi/support/](src/cabi/support/) | C ABI exports and C helper code |
| [include/lamaraw.h](include/lamaraw.h) | Public C header |
| [examples/c/](examples/c/) | C usage example |
| [src/tiff/](src/tiff/), [tools/tiffcli/](tools/tiffcli/) | Regular TIFF / BigTIFF decoder and its command-line tool |
| [tools/cli/](tools/cli/) | `lamaraw` command-line tool |
| [src/native/](src/native/) | Portable SIMD kernels |
| [cameras/](cameras/) | Unified camera database |
| [tools/dev/](tools/dev/) | `lamaraw-dev`: camera database tools, fixture generators and test helpers |
| [tests/](tests/), [tests/fuzz/](tests/fuzz/) | Synthetic, C ABI, edge-case and fuzz tests |
| [bench/](bench/) | Benchmark scripts and results |
| [corpus/](corpus/) | Public test data manifest and download scripts |
| [scripts/](scripts/) | Build, test and installation scripts |
| [docs/](docs/) | Reference documentation |
| [workspace.blood](workspace.blood) | Blood workspace, toolchain 0.0.28 |

See [repository layout](docs/REPOSITORY_LAYOUT.md) for package placement and migration notes.

## Test data

Tests and benchmarks that need camera files use the public corpus described in [docs/TEST_DATA.md](docs/TEST_DATA.md). Keep downloaded files outside the repository.

```sh
export LAMARAW_SAMPLES="$HOME/lamaraw-samples"
corpus/fetch.sh --tier ci -j 4
```

```powershell
$env:LAMARAW_SAMPLES = Join-Path $HOME 'lamaraw-samples'
.\corpus\fetch.ps1 -Tier ci -Jobs 4
```

The `ci` tier is the smallest download (296.1 MB); `standard` and `full` are larger. Sample files are never committed.

## License and credits

LamaRaw is licensed under the **GNU Lesser General Public License, version 2.1 or (at your option) any later version** (LGPL-2.1-or-later). See [LICENSE](LICENSE). Third-party code and data retain their own licenses.

| Source | License | Use in LamaRaw |
| --- | --- | --- |
| [LibRaw](https://www.libraw.org/) | LGPL-2.1 / CDDL-1.0 | Decoder code and camera data, with original copyright notices |
| [RawSpeed](https://github.com/darktable-org/rawspeed) | LGPL-2.1 | Decoder code, with original copyright notices; also used as a benchmark |
| [rawler](https://github.com/dnglab/dnglab) | LGPL-2.1 | Benchmark and correctness baseline; code may be ported with its notices |
| [RAWmakase](https://github.com/pch/rawmakase) `rawmakase-raw` | MIT | Decoder code and camera data, with the MIT notice retained |
| RawSpeed `data/cameras.xml` | **CC-BY-SA 3.0** | Runtime cross-check only; not part of LamaRaw's camera database or source. The baseline build copies it locally, and `.gitignore` excludes it from Git. |
