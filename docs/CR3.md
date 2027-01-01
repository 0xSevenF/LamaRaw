# Canon CR3 / CRX decoder (reference-verified subset)

The original LGPL-2.1-or-later LamaRaw CRX implementation is ported across
from the earlier format branch, preserving the LibRaw and RAWmakase source
notices. The ISO-BMFF parser locates the largest CRAW track and validates a
single sample inside an `mdat` with a bounded box walk. Supported CRX headers
use versions 0x0100 or 0x0200, four Bayer phases, encoding 0, even image/tile
geometry, and level count 0 (lossless RAW) or 3 (wavelet CRAW). Vertically
stacked wavelet tiles, multi-sample burst rolls, extra dual-pixel planes and
other modes are not claimed. The 97 public CR3 manifest entries are not all
verified.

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
Black levels, native white balance, complete maker-note metadata and exact
specular white are not inferred: the exposed white is the coded precision
ceiling when no verified native value is available. A camera-table matrix is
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

File-native CMT1 labels are Canon EOS RP and Canon EOS R6m2. The 95 other
manifest CR3 samples are not currently available for this run, and support
is not inferred from the database. An actual two-context concurrent consumer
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
