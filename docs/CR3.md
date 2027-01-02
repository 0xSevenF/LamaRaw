# Canon CR3 / CRX decoder (reference-verified subset)

The original LGPL-2.1-or-later LamaRaw CRX implementation is ported across
from the earlier format branch, preserving the LibRaw and RAWmakase source
notices. The bounded ISO-BMFF parser validates the full native RAW track and its
sample ranges within `mdat`, never silently substituting a preview for a
malformed descriptor. The core supports CRX versions 0x0100 or 0x0200, four
Bayer phases, encoding 0, even image/tile geometry, and level count 0
(lossless RAW) or 3 (wavelet CRAW); physically proven encoding 3 is limited
to single-tile 14-bit CFA0 burst frames. All 103 selected physical CR3
manifest inputs have exact primary mosaics. Separate indexed RAW tracks and
burst frame selection have independently verified native outputs, including
103 frames across EOS R8/R10/R7. See the [combined proof](CANON_LEGACY_CLOUD_INTEGRATION.md#joint-selected-canon-burst-and-calibration-closure)
and [frame calibration](CANON_CR3_FRAME_CALIBRATION_PROOF.md). This is not
a claim that every possible mode, secondary calibration, metadata field
or platform runtime is supported.

## Architecture and memory

Each independent tile/plane worker writes the corresponding even/odd Bayer
positions directly into a caller-owned u16 destination, joining all workers
before the scoped borrow ends. The C scatter descriptor validates length,
row, width and bounds; no process-global output pointer and no extra
full-frame plane-interleave buffer. Small entropy slices use bounded reads,
including fewer than eight bytes. The wavelet pipeline retains bounded row
and low-frequency scratch. Finite caller budgets use a conservative
pre-allocation check and serial plane decoding; this is not a claim of
minimal budget. The additive mapped-output path directly owns demand-zero
pages with the same checked scatter, and avoids the Windows Vec zero-fill.
Ordinary Vec and both ABI output modes remain available.

The CMT1 TIFF provides file-native make, model and orientation; CMT3
SensorInfo supplies a validated inclusive crop in full-sensor coordinates.
Known CTMD ColorData layouts now expose independently checked native black,
white balance and specular white (see expanded evidence below); unknown
layouts keep absent calibration and coded precision ceiling. A camera-table matrix is
separately sourced, not a measured file calibration.

## Public exactness evidence (2027-01-01)

These two CC0 RawDB inputs were verified against the manifest size and SHA-256.
Live LibRaw 0.22.3 OpenMP, RAWmakase 0.1.0 and rawler 0.8.0 matched full raw
dimensions, cpp=1, and u16 LE FNV-1a. RawSpeed does not decode the CR3 inputs
in the pinned reference build. Ordinary, mapped, finite-memory ordinary
outputs, and both actual C ABI output variants matched. Native crop, make,
model, CFA, and strided-region pixels/padding were checked separately using
`tests/c/test_cr3.c`; these do not imply complete metadata parity.

| Camera and mode | Geometry | Input SHA-256 | FNV-1a | Native crop (x,y,w,h) |
| --- | --- | --- | --- | --- |
| EOS RP CRAW | 6384x4224 | `bd3270610593d37ff8a399908bb9406a4e32f9151d55bf19ac1cf8f10d787b46` | `f48df06ca1d67382` | 132,56,6240,4160 |
| EOS R6 Mark II RAW | 6188x4120 | `1a93f96556aabbc4a7260750ab0a191ec7926bb978fe8428bf3465121da730d6` | `025e97632ec1e75b` | 168,108,6000,4000 |

File-native CMT1 labels are Canon EOS RP and Canon EOS R6m2. The other manifest CR3 files were not available during this two-file
benchmark; later correctness coverage is below. Support is not inferred
from the database. An actual two-context concurrent consumer
decoded both independent input paths, 32/32 byte and typed calls exactly.

The synthetic 4x4 flat CRX container verifies known pixels independently,
serial/parallel and caller outputs, scoped scatter bounds and Bayer phases,
truncated sample rejection, and finite memory limits. The desktop and local
fuzz runners include the synthetic CR3 seed. See the separate [benchmark
proof](../bench/BASELINE.md#cr3-reference-subset-2027-01-01) for speed and
memory. Android device and iOS runtime, all mode variants, and complete
native metadata remain separate work.


Exact committed-code proof: 83/83 release unit tests, 62/62 edge cases,
12/12 properties, and 1,147 short mutation cases (278 general, 292 CR2,
288 CR3, 289 edge) without findings. All 36 required Windows ABI exports and
both C/C++ consumers passed. The exact public CR3 files were verified in
ordinary and mapped output, both unlimited and finite budgets, plus the
two distinct-context concurrent consumers and the native metadata test.
Android API 28 ARM64 cross-build and 16 KiB alignment/41 exports passed;
runtime remains unverified. The unchanged commit privacy gate passed.

## Expanded CTMD calibration and public evidence (2027-01-01)

A single, bounded CTMD metadata sample in mdat is now recognized only when
its track has one sample, one chunk and no overlap with the RAW sample. Its
little-endian item/tag walk is bounded and malformed/ambiguous metadata is
ignored. MakerNote 0x927c can contain unrelated private offsets; only the
bounded first TIFF-like IFD and its ColorData SHORT 0x4001 entry are read.
Count+subversion gates select native RGGB WB and channel black plus specular
white (including the documented alternate black field when primary black
averages to zero). No new inference of unknown layouts. This path follows
the pinned LibRaw 0.22.3 Canon layout reference with its license preserved.

Seventeen additional public SHA-verified Canon CR3 RAW/CRAW files were
decoded using Blood 0.0.28 generic Linux x64. Geometry, cpp=1, sample count
and FNV match the agreed reference manifest, live LibRaw 0.22.3 and both
actual C ABI output paths. Each passed the new C ABI ColorData consumer
`tests/c/test_cr3_color.c` against the live native reference and bounded
direct CTMD tag inspection. Tested source commit
`f967f056e7cde0fec0fcacdd179528983b5d287f`; the exact three changed code files
are byte-identical to the tested Linux build. The metadata checks are partial:
sensor crop was independently verified on earlier cases and is not a claim
of all maker-note fields.

| Camera and compression | Geometry | FNV | ColorData subversion | Native RGGB black | Native RGGB WB | Specular white |
| --- | --- | --- | ---: | --- | --- | ---: |
| EOS 250D CRAW | 6288x4056 | `899eb78e9c9050f3` | 18 | 511,511,511,511 | 1531,1024,1024,2300 | 11606 |
| EOS 250D RAW | 6288x4056 | `bfc3dd8e4012bbe6` | 18 | 511,511,511,511 | 1535,1024,1024,2300 | 11606 |
| EOS 90D CRAW | 7128x4732 | `faac50ca858e5563` | 19 | 512,512,512,512 | 2081,1024,1024,1404 | 13036 |
| EOS 90D RAW | 7128x4732 | `79523891317a8c57` | 19 | 512,512,512,512 | 2097,1024,1024,1376 | 13036 |
| EOS R5 Mark II CRAW | 5376x3574 | `4721605b20339332` | 64 | 512,512,512,512 | 1792,1024,1024,1964 | 14888 |
| EOS R5 Mark II CRAW | 8480x5650 | `af32b45357b534e5` | 64 | 512,512,512,512 | 1879,1024,1024,1805 | 14888 |
| EOS R5 Mark II RAW | 5376x3574 | `31cf630afe868958` | 64 | 512,512,512,512 | 1780,1024,1024,1971 | 14888 |
| EOS R5 Mark II RAW | 8480x5650 | `6fcbfce56867a8fe` | 64 | 512,512,512,512 | 1689,1024,1024,1849 | 14888 |
| EOS R6 Mark III CRAW | 4512x2994 | `ffd4bbb552ed0b47` | 66 | absent | 2320,1024,1024,1454 | 16383 (ceiling) |
| EOS R6 Mark III CRAW | 7144x4760 | `7ebe7e34c1837006` | 66 | absent | 2330,1024,1024,1454 | 16383 (ceiling) |
| EOS R6 Mark III RAW | 4512x2994 | `ca8ecbbbacfd6c99` | 66 | absent | 2320,1024,1024,1454 | 16383 (ceiling) |
| EOS R6 Mark III RAW | 7144x4760 | `47a4cb401233cc80` | 66 | absent | 2330,1024,1024,1454 | 16383 (ceiling) |
| EOS R7 CRAW | 7128x4732 | `c44f6ee90a3d2db9` | 48 | 2047,2047,2047,2047 | 1725,1024,1024,1730 | 13660 |
| EOS R7 RAW | 7128x4732 | `0acbd8c731c516fc` | 48 | 2047,2047,2047,2047 | 1716,1024,1024,1748 | 13660 |
| EOS-1D X Mark III CRAW | 5568x3708 | `3472dbe7a6661a61` | 32 | 512,512,512,512 | 1633,1024,1024,1824 | 14008 |
| EOS-1D X Mark III RAW | 5568x3708 | `2720ebe45be94b90` | 32 | 512,512,512,512 | 1636,1024,1024,1820 | 14008 |
| PowerShot SX70 HS CRAW | 5344x3950 | `ede87b7b7b7c996a` | 18 | 512,512,512,512 | 1380,1024,1024,2081 | 12500 |

Subversion 66 (R6 Mark III) is deliberately WB-only. LibRaw 0.22.3 applies
older count-based offsets there and reports white near 170, implausible
for these full 14-bit RAWs. Confirmed WB is used; native black and white
remain absent pending independent layout evidence, and the exposed white
is the coded ceiling. This is not a claim that the guessed old offset is
correct. Unknown count+version pairs return absent calibration. The
synthetic CTMD test passed known fields, alternate black, truncated
records and unknown-version behavior. This expands pixel evidence to 19
physical CR3 files (including the original two Windows benchmark cases);
no new Windows speed or memory comparison is claimed here. SHA-256,
commit, platform and exact hashes are in the machine-readable coverage ledger.

The remaining three files in the 20-file public batch also passed pixels
and the CTMD C ABI checks against exact code commit
`e06df0e8d478aac5dfbff2b31b7a37d2349dafbe`. All earlier 17 inputs were
rerun and still exact. PowerShot V1 subversion 65 has the same known WB
offset as 66, but LibRaw 0.22.3 outputs implausible specular white values
134/161 from the old offsets; LamaRaw deliberately exposes known WB only.

| Camera and compression | Geometry | FNV | ColorData subversion | Native RGGB black | Native RGGB WB | Specular white |
| --- | --- | --- | ---: | --- | --- | ---: |
| PowerShot SX70 HS RAW | 5344x3950 | `5f17ed43b8211fbc` | 18 | 512,512,512,512 | 1378,1024,1024,2068 | 12500 |
| PowerShot V1 RAW | 5928x3944 | `eb5d6ffeddc1ff8c` | 65 | absent | 1786,1024,1024,1670 | 16383 (ceiling) |
| PowerShot V1 CRAW | 5928x3944 | `b4832cacc790ab76` | 65 | absent | 1725,1024,1024,1783 | 16383 (ceiling) |

This brings total exact physical CR3 coverage to 22 files. The prior
CTMD source commit was also verified on Windows: 85/85 unit tests, all
36 required ABI exports, C/C++ consumers and 1,162 mutation cases
(286 general, 294 CR2, 293 CR3, 289 CRW) without findings. The V1 gate's
synthetic version test and all 20 Linux physical tests passed; final
combined Windows/Android validation remains separate.

The original two Windows physical CR3 inputs were also checked after
CTMD calibration using the actual native C ABI color consumer and live
LibRaw 0.22.3 maker-note fields. EOS RP CRAW: black 513/513/513/513,
WB 1739/1024/1024/2166, specular white 14558. EOS R6 Mark II RAW: black
512/512/512/512, WB 2198/1024/1024/1324, specular white 14008. Both passed
with SHA-pinned inputs and 36 required Windows ABI exports. Current
repeated speed and memory evidence is in
[the CTMD benchmark rerun](../bench/BASELINE.md#cr3-ctmd-reference-rerun-2027-01-01).

## Explicit full-resolution RAW image tracks (2027-01-01)

The additive ABI-1 borrowed-input API exposes equally sized full-resolution
CRX tracks by physical track order. The historical primary decode remains
index zero and unchanged. Smaller CRX/JPEG previews are excluded. An indexed
query validates each candidate's CMP1 header, dimensions and independent
non-overlapping single-sample range inside mdat, with a bounded track/box count.
A malformed alternate cannot silently select another frame. The primary-only
legacy API still works when a malformed secondary track is present.

The public CC0 EOS R CRAW dual-pixel file, SHA-256
`cfd118af4477ef37538eb953421572a7a5c80694e59764049223107cc0c9ae83`,
was retrieved from the [independent CC0 distribution](https://github.com/tellodaniel/revelraw-sample-raw-files)
and matched the existing pinned original bytes and size (29,045,112 bytes).
Both full 6888×4546 mosaics (31,312,848 u16 samples each) matched live
LibRaw 0.22.3's explicit shot selection on Linux x64 with Blood 0.0.28:

| Index | LibRaw raw_count | LibRaw FNV-1a | LamaRaw indexed typed FNV-1a |
| --- | ---: | --- | --- |
| 0, primary | 2 | `7316f2cf5ea315d1` | `7316f2cf5ea315d1` |
| 1, secondary | 2 | `996498456540c8e8` | `996498456540c8e8` |

Code commit `e0555f5aa7103e1b072b666e7c023c40e99d271a`.
The primary also matched the agreed manifest references, normal CLI, legacy
file-byte/typed outputs and the generic borrowed decode. It adds one, not two,
exact physical files to the pinned Canon coverage. Primary CTMD black
511/511/511/511, WB 2009/1024/1024/1567 and specular white 14008 passed the
native color C ABI check against LibRaw's black, cam_mul and linear_max.
LamaRaw's native crop (156,58,6720,4480) differs from LibRaw's active-area
rectangle (146,48,6742,4498); we do not claim crop or full metadata parity.
No secondary calibration is guessed.

Reproduce after building the pinned library and LamaRaw C ABI:

```sh
c++ -O2 -I /path/to/LibRaw bench/baselines/libraw/cr3_tracks.cpp \
  /path/to/LibRaw/lib/libraw.a -lz -o build/libraw_cr3_tracks
build/libraw_cr3_tracks /path/to/eos-r.cr3 0
build/libraw_cr3_tracks /path/to/eos-r.cr3 1
clang -std=c11 -O2 -I include tests/c/test_cr3_tracks.c \
  -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/test_cr3_tracks
build/test_cr3_tracks
build/test_cr3_tracks /path/to/eos-r.cr3 7316f2cf5ea315d1 996498456540c8e8
```

See [sample proof](../bench/evidence/canon-cr3-indexed-linux-2027-01-01.tsv)
and [indexed API contract](API.md#explicit-cr3-full-resolution-image-selection-abi-1).
Six additional CC0 R10/R5/R7 primary RAW/CRAW fixtures from the [WeTransfer format_parser CR3 fixtures](https://github.com/WeTransfer/format_parser/tree/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3) matched the Windows CLI, both legacy C ABI paths and live LibRaw 0.22.3, RAWmakase 0.1.0 and rawler 0.8.0. RawSpeed develop-f04002f returned an error, not a conflicting successful decode. The files are now pinned in the manifest: 29/103 CR3 and 100/267 Canon physical files have exact evidence. See the [Windows reference matrix](../bench/evidence/canon-cr3-indexed-windows-2027-01-01.csv). The EOS R indexed pair also matched live LibRaw on Windows. Windows passed 101/101 unit tests, 40 required ABI exports, all C/C++ consumers and 1,107 fuzz cases; 23 previously available pinned Canon samples matched exactly. Android API 28 ARM64 cross-build verified 16 KiB ELF alignment, 45 exported symbols and linked the indexed CR3 C consumer. Android device execution and macOS CI remain unverified.
No speed or peak-memory improvement was claimed in this historical batch.
Multi-sample burst-roll frame selection and more dual-pixel bodies were
subsequently verified (see the current scope above); broader secondary
calibration remains open. Linux C ABI test scripts passed all consumers and 40 required exports;
the focused CR3 tests passed and 38,572 seeded single/dual-track mutations
completed without findings. The full Linux suite could not generate its TIFF
corpus because this environment lacks libtiff development headers.

## Expanded physical CTMD proof (2027-01-01)

The six additional SHA-pinned EOS R10, R5 and R7 files now have independent
native color checks on the merged Windows x64 source
`26f26deb0d4024942c407d45d41b7f978a66d722`. The reference program
[cr3_color.cpp](../bench/baselines/libraw/cr3_color.cpp) uses LibRaw 0.22.3's
public API to inspect per-channel Canon black, camera white balance and
specular white, then unpacks and hashes the complete mosaic. Both byte and
typed C ABI outputs match the pinned consensus hash and geometry; the
native color consumer matches all three field groups, including the
asymmetric per-channel values on R10 RAW and R7.

| Camera / mode | Native RGGB black | Native RGGB WB | Native specular white |
| --- | --- | --- | ---: |
| EOS R10 CRAW | 2048,2048,2048,2048 | 1830,1024,1024,1711 | 14338 |
| EOS R10 RAW | 2043,2046,2047,2042 | 1237,1024,1024,2411 | 14338 |
| EOS R5 CRAW | 510,510,510,510 | 1771,1024,1024,2175 | 14008 |
| EOS R5 RAW | 510,510,510,510 | 1659,1024,1024,2315 | 14008 |
| EOS R7 CRAW | 512,511,511,512 | 1739,1024,1024,1694 | 13036 |
| EOS R7 RAW | 512,511,511,512 | 1745,1024,1024,1699 | 13036 |

The image evidence counts remain 100/267 Canon and 29/103 CR3; these
six rows move from metadata not_run to partial, not verified. Native
maker-note fields differ in meaning from LibRaw's generic scalar
processed black/white values. This checks only native calibration, not
crop, CFA, all EXIF fields or overall metadata parity. An intentional
one-unit change in the expected R10 CRAW white balance was rejected by the
C consumer. [Machine-readable proof](../bench/evidence/canon-cr3-metadata-windows-2027-01-01.csv).

Reproduce on Windows with the pinned LibRaw 0.22.3, a release DLL and the
public samples fetched outside Git. Build the reference against LibRaw,
then build the two C ABI consumers and run the bounded proof harness:

```powershell

g++ -std=c++17 -O2 bench/baselines/libraw/cr3_color.cpp -lraw -o build/libraw-cr3-color-proof.exe
clang -std=c11 -O2 -I include tests/c/test_cr3_color.c build/lamaraw.lib -o build/test_cr3_color.exe
clang -std=c11 -O2 -I include bench/cabi_output_win.c src/cabi/support/lamaraw_util.c build/lamaraw.lib -o build/cabi-cr3-color-output.exe
$sha = (Import-Csv corpus/manifest.tsv -Delimiter ([char]9) |
  Where-Object { $_.source_url -like '*WeTransfer/format_parser*' }).sha256
./bench/run_cr3_metadata.ps1 -SamplesRoot $env:LAMARAW_SAMPLES `
  -Reference build/libraw-cr3-color-proof.exe -ColorConsumer build/test_cr3_color.exe `
  -CabiConsumer build/cabi-cr3-color-output.exe -Sha256 $sha
```

## Physically verified C50 CTMD ColorData subversion 66

One public CC0 EOS C50 full RAW file (size 51,561,172 bytes; SHA-256
`c4735dc8d23c64bb2e7da6d9a9a459ea0a8d5d8237174dafce22b9e8fa156062`)
was checked with an independent, bounded ISO-BMFF/CTMD/TIFF observer.
The ColorData SHORT entry contains 3778 words, subversion 66. Native
word offsets `0x69` (WB), `0x290` (black), `0x17f` (alternate black),
`0x294` (normal white), and `0x295` (specular white) gave:

| Field | Direct native observations | LibRaw 0.22.3 maker note | LibRaw 0.23 snapshot maker note |
| --- | --- | --- | --- |
| RGGB WB | 2118/1024/1024/1638 | 2118/1024/1024/1638 | 2118/1024/1024/1638 |
| RGGB primary black | 2048/2048/2048/2048 | 0/36/55/72 | 2048/2048/2048/2048 |
| Alternate black | 2048/2048/2048/2048 | — | — |
| Normal white | 13535 | 90 | 13535 |
| Specular white | 14351 | 104 | 14351 |
| Reference linear maximum | — | 104 | 14351 |

The snapshot's matching recorded fields establish the new layout for this
physical C50 input. Its effective unpacked black is 2048 and effective
maximum is 16383; these are distinct from recorded specular white. The
pre-change public combined snapshot exposed absent black and the coded
14-bit ceiling 16383. The C ABI on code commit
`70d8ca67daf5b6d01d9b3e08a1d962b5a6297733` now verifies native black,
WB and specular white exactly. Normal white is observed and bounds-checked,
not exposed as a new ABI field. The recorded crop (172,108,6960,4640) is
not equated with either effective reference crop.

This change is limited to count 3778/subversion 66. Subversion 65 stays
WB-only until separately demonstrated with a physical sample. Guarded
tests cover unknown count/version, fallback, missing black, normal versus
specular inversion, coded ceiling overflow and black not below white;
all invalid calibration paths preserve independently valid WB only.
This does not establish support for all cameras sharing a layout.

The candidate's full 7144×4760 packed, typed and caller-owned borrowed
mosaic output matches live snapshot LibRaw bytes (FNV-1a
`1b38ff8dcd08b22d`, little-endian u16 output SHA-256
`63970ff9d65fb7bc401d54dab698109b0869b8ae66f3ce7ace5d448e3795a335`).
Blood 0.0.28 `check`, generic release cdylib, 47 required ABI exports,
full release suite 113/113 (zero skips), native color C consumer, and
bytewise primary reference comparison passed. No speed claim was made.

Reference builds: exact public LibRaw 0.22.3 commit
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` and 0.23.0-Snapshot202611
commit `42f89c165763272a5482a254c446337f8048e0df`, GCC 14.2.0,
`-O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB`, no OpenMP. The restored static archive
SHA-256 values were respectively
`3b7db6368c1147441a66a45e912c7d68350623a5408be9f86c8762c6aeca88ef` and
`5012b3bf43997c333795ee6a32da0f74db72c79f22da80ec5c435ef6f0241b82`.
The physical input is licensed in the public corpus manifest and must be
input-size/SHA verified locally. Do not commit any photograph payload.

```sh
c++ -O3 -std=c++17 -I "$LR" bench/canon_cr3_colordata_probe.cpp \
  "$LR/lib/libraw.a" -lz -lm -pthread -o build/c50_ref
build/c50_ref public.CR3
cc -O3 -std=c11 -I include tests/c/test_cr3_color.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw \
  -Wl,-rpath,"$PWD/build" -o build/test_cr3_color
build/test_cr3_color public.CR3 2048,2048,2048,2048 2118,1024,1024,1638 14351
```

[Native field evidence](../bench/evidence/canon-cr3-c50-colordata-linux-2027-01-01.tsv).

## Cropped and uncropped dual-pixel indexed native output

See [physical batch F](CANON_CR3_BATCH_F_PHYSICAL.md) for the R5, R6 Mark II
and EOS R control cases. Active sample-entry dimensions and full coded RAW
geometry are distinct; both native planes passed full-byte checks. The
ordinary primary output remains unchanged. The separate
[indexed timing and peak-memory evidence](CR3_INDEXED_PERFORMANCE.md)
shows a single-thread speed deficit of 1.27–1.82× against the fastest
matching pinned LibRaw reference per index, despite a 6.8–10.4% reduction
in median peak process RSS. This is measured, not performance-complete.
