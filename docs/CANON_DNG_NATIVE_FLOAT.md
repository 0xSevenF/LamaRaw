# Canon EOS 5D Mark III DNG native sample proof

## Scope and evidence source

This work was developed against public base
`e8c6f3f5ea05fea9d74b18598150551c449e7958` and native-float source commit
`72eac2dcaaf06c2d2259c68ae6101d3acac9e4f4`. It is not a test of later private
or unmerged source. The eight public CC0 1.0 raws from manifest lines 476–483
were fetched separately from the repository, checked against their full
SHA-256 and exact byte size, then decoded. Do not copy raw files or decoded
pixel dumps into Git. Locate each file via its exact SHA and source URL in
[`corpus/manifest.tsv`](../corpus/manifest.tsv).

Six source floating-point files use the same full raw shape, 5920 × 3950 × 1
CFA (RGGB), crop and white/black tags, but distinct sample precision and tile
layout. The additive API supports ONLY classic tiled single-component CFA
SampleFormat 3, 16/24/32 bits, uncompressed predictor 1 or zlib Deflate
predictor 34894. No implicit u16 conversion, linearization, demosaic, color
conversion, crop or normalized/rendered result. The ordinary u16 probe
now reports identifiable but not decodable and the u16 API rejects these
files with UNSUPPORTED. See [API.md](API.md#explicit-native-floating-dng-samples).

### Native vs converted reference stages

The existing manifest lists disagreements for all six float files. They
remain disagreements. The historical default LibRaw buffer is converted
u16; the exact IEEE binary32 stream is a different contract. Live LibRaw
0.22.3 (`cf02d66eb5c19d4e46df7aee0582e47a4918509a`) with the default
`LIBRAW_RAWOPTIONS_CONVERTFLOAT_TO_INT` bit produces its own recorded u16
hash on all six. Clearing that bit after opening and before unpacking gives
native-expanded binary32 values. Each one matches the recorded rawler
manifest hash, and a separately written scratch oracle using zlib and
byte-plane inverse delta, plus explicit mathematical expansion of finite
16/24 bit sample representations, independently produced every identical
binary32 byte. The scratch oracle was not copied into published source.
RAWmakase's recorded values still differ and RawSpeed has no recorded
binary32 hashes for these fixtures; neither is claimed as a live check.

| source sample precision | compression | predictor | tiles | native f32 FNV-1a |
|---:|---|---:|---:|---|
| 16 | none | 1 | 96 × 496² | `d7fba98b8b8c0ae1` |
| 16 | Deflate | 34894 | 96 × 496² | `f2cbe7837a87ffd9` |
| 24 | none | 1 | 150 × 400² | `97ea5c790dd7a6c7` |
| 24 | Deflate | 34894 | 150 × 400² | `45e65455afc86f72` |
| 32 | none | 1 | 187 × 352×368 | `97ea5c790dd7a6c7` |
| 32 | Deflate | 34894 | 187 × 352×368 | `734ff8df6567a4ef` |

All six exact candidate outputs matched the live native reference in their
entire byte range (23,384,000 samples / 93,536,000 bytes), both unlimited
parallel and finite serial; extra output words retained their canaries and
every tested ABI call reported zero Blood runtime traps.
[`canon-dng-native-float-linux-2027-01-01.tsv`](../bench/evidence/canon-dng-native-float-linux-2027-01-01.tsv)
contains original full SHA, raw packed-bit and expanded binary32 output
SHA-256, native/converted reference FNV, exact sample layout, native file
metadata and bounded-memory parameters. The 24- and 32-bit uncompressed
files have identical expanded values; the compressed files do not. Do not
assume their sample rasters equal just because of the camera model.

All physical samples were finite and positive; special values were tested
separately using independent synthetic fixtures. LamaRaw preserves source
IEEE binary32 bits or exactly expands narrower floating encodings,
including sign of zero, infinity and NaN sign/payload. This deliberately
avoids altering nonfinite data. LibRaw may substitute different values
for narrower nonfinite inputs; physical parity does not establish parity
of those special-value policies. Inverse floating predictor 34894 adds
modulo 256 along byte-plane rows at a stride of two, then assembles one
MSB-first value per column. Source uncompressed words follow the file's
byte order. Right/bottom padded tile margins do not enter the output.

## Metadata and finite memory

The explicit float query reports geometry and *source* bit precision. It
does not supply a new calibration contract. The file's ActiveArea is
(top,left,bottom,right) = (80,122,3950,5918), with relative default crop
(0,0), size 5796×3870. White is 15488; the four black values differ in two
positions between compressed and uncompressed files (see exact TSV).
AsShotNeutral is three exact unsigned rationals. ColorMatrix1 is nine
signed rationals. The historical public base has a lossy integer matrix
accessor, so the file tags here are independent inspections, not an
assertion of complete ABI or later local metadata parity. LibRaw's effective
black reports zero in the converted buffer stage; this is not the native
file black-level contract.

The native decoder validates context geometry, TIFF IFD bounds, a ceiling
of 65,536 tiles and 16 MiB per decoded tile. Finite `max_memory` includes
encoded input length L, packed binary32 output 4×W×H, 8 MiB parser/layout
allowance, and 1 MiB scratch allowance plus 2×decoded tile bytes for
Deflate. More precisely:

```
need = L + 4*W*H + 8*1024*1024 + 1024*1024
       + (compression==8 ? 2*tile_width*tile_height*(source_bits/8) : 0)
```

Finite decode checks that bound before output writes, runs serially, and
reuses one tile scratch. The unlimited path writes disjoint tile-row bands
concurrently with bounded scratch per active band and no full-frame copy.
The 8 MiB/1 MiB accounting allowances cover parser and inflater bookkeeping,
not caller's larger allocations or whole-process runtime, executable and
camera database residency. RSS is separately measured, not inferred from
this estimate. A short buffer, insufficient finite budget, impossible tile
offset/count/size and unsupported mode are checked before writes. An error
while inflating a later valid-layout tile may leave previous tiles written;
the caller must discard all output on error.

## Synthetic and regression tests

`tests/c/test_dng_float.c` independently builds classic TIFF structures,
MSB byte planes, inverse predictor fixture generation and valid zlib stored
blocks (including Adler-32) without using LamaRaw encoding functions or an
external dependency. It checks all 12 combinations: 16/24/32, compressed or
uncompressed, little or big endian; normal/subnormal/zero/infinity/NaN,
padded edge tiles, source precision, whole outputs, and exact canaries in
unlimited and finite modes. It checks malformed dimensions, zero tile
size, offsets/counts, incorrect predictor, invalid zlib block, short input
and output, finite budget, context ceilings, old u16 rejection, and 6,384
truncations/mutations with explicit zero Blood runtime trap assertions. It is invoked by both C consumer scripts.

The Linux release suite on the isolated source passed 102/102 (no skips),
including restored generated reference TIFF/DNG fixtures, `blood check`
passed, and the 42 required C ABI exports were found. The full
`sh scripts/test_all.sh 5` runner also succeeded with the public libtiff
4.7.0 development/tool packages and `LAMARAW_LIBTIFF_DIR` configured: importer
golden fixture and generated TIFF/DNG fixtures, all C consumers, and nine
fuzz runs (general and CR2/CR3/CRW/ARW/RAF/NEF/RW2/PEF synthetic seeds),
22,415 mutation cases total, zero findings, in addition to the 6,384
dedicated floating C cases. Windows, macOS,
Android and iOS native runtime and later combined integration CI remain
unverified by this work. The native API does not imply full DNG support
(other precision/layout/compression modes and complete metadata remain
outstanding).

## Native f32 performance: equal output stage

Platform Linux x86-64, Blood 0.0.28 `BLOOD_CPU=native --release --opt 3
--lto thin`, Clang/Lld 19.1.7. LibRaw 0.22.3 was built at the pinned commit
above without OpenMP, linked against zlib. The reproducible C++ consumer
[`bench/dng_float_native_reference.cpp`](../bench/dng_float_native_reference.cpp)
reads the input once, calls the pinned LibRaw `open_buffer` before timing
and disables the u16 conversion flag. The LibRaw timer includes unpack and
its output allocation; the LamaRaw timer includes caller `malloc` (not
prezeroed) and borrowed decode, including layout parsing. Neither timer
includes input read or hashing. Both serialize and FNV-hash the full
binary32 stream after every timed run, requiring invariant results. Median
of seven runs per process, three rotating rounds, sequential benchmark
processes; maximum observed whole-process RSS measured by `wait4`.
The following table reports median of the three seven-run medians and the
maximum of the three RSS peaks, not the best single timing. Full individual
round summaries:
[`canon-dng-native-float-paired-linux-2027-01-01.tsv`](../bench/evidence/canon-dng-native-float-paired-linux-2027-01-01.tsv).

| source / compression | parallel ms | finite serial ms | LibRaw native ms | parallel factor | peak RSS KiB P / F / L |
|---|---:|---:|---:|---:|---:|
| fp16 none | 36.577 | 117.319 | 59.126 | 1.62× | 143456 / 144012 / 144628 |
| fp16 Deflate | 41.370 | 216.857 | 220.889 | 5.34× | 120116 / 116272 / 118000 |
| fp24 none | 38.490 | 118.409 | 66.683 | 1.73× | 167852 / 168192 / 168896 |
| fp24 Deflate | 56.413 | 275.795 | 407.200 | 7.22× | 134828 / 130972 / 132556 |
| fp32 none | 24.018 | 89.684 | 44.635 | 1.86× | 192072 / 192404 / 193212 |
| fp32 Deflate | 74.288 | 319.221 | 464.979 | 6.26× | 155916 / 151744 / 153332 |

Finite serial RSS was below the minimum decoder-accounting estimate by
4,351,852–5,416,830 bytes on all six observed fixtures. The finite benchmark
uses a larger `input bytes + packed output bytes + 16 MiB` caller budget;
measured peak RSS was below it by 11,629,414–11,797,950 bytes. This is measured
behavior, not a universal bound on process RSS. Finite serial is slower
than pinned LibRaw on all three uncompressed inputs, by about 1.8–2×, and
1.02–1.48× faster on compressed ones. Parallel is faster on these six in
this configuration, with a larger RSS than finite on compressed ones. No
RawSpeed live native-F32 comparison was made, and this cloud measurement
is not an end-to-end rendering or universal platform result. Reproduce
against an external pinned LibRaw static build with zlib, after building
LamaRaw:

```sh
c++ -std=c++17 -O3 -Iinclude -I"$LIBRAW_SRC" \
  bench/dng_float_native_reference.cpp "$LIBRAW_SRC/lib/libraw.a" \
  -Lbuild -llamaraw -pthread -lm -lz -Wl,-rpath,"$PWD/build" \
  -o build/dng-float-compare
build/dng-float-compare parallel "$LAMARAW_SAMPLE" 7
build/dng-float-compare finite "$LAMARAW_SAMPLE" 7
build/dng-float-compare libraw "$LAMARAW_SAMPLE" 7
```

## Two agreeing integer DNGs and ordinary-u16 controls

Manifest lines 476–477 are ordinary lossless JPEG integer DNGs. Both full
raster byte streams matched live LibRaw and all available agreeing hashes
on the historical public base. The small-tile 16-bit input has four
agreeing reference FNVs; the one-strip 14-bit input has three agreeing
FNVs and a RawSpeed reference error. Exact full SHA-256 and metadata
observations are in
[`canon-dng-integer-linux-2027-01-01.tsv`](../bench/evidence/canon-dng-integer-linux-2027-01-01.tsv).
The ordinary Vec/finite and C ABI byte, typed, strided, borrowed and finite
paths were tested bit-for-bit on both the historical base and the candidate,
including output canaries and zero Blood runtime traps. Mapped mode was exact on the tiled sample but is
unsupported on the single-strip sample (independent bands are required).
Native integer metadata is partially verified: geometry, model, CFA,
orientation, native black/white, default crop and exact AsShotNeutral;
the historical public integer color-matrix accessor returns identity
instead of the native signed rational coefficients. LibRaw effective
calibration/margins are not interchangeable with native file tags.

Five alternating old/new release benchmark rounds of seven runs each on
both integer samples produced the exact manifest FNV in every measured
run. Vec/finite64MiB and mapped where supported were measured, in addition
to the external LibRaw unpack time. Peak RSS and individual summaries are in
[`canon-dng-integer-paired-linux-2027-01-01.tsv`](../bench/evidence/canon-dng-integer-paired-linux-2027-01-01.tsv).
The median-of-medians base→candidate results are:

| sample / mode | base ms | candidate ms | delta |
|---|---:|---:|---:|
| small tiles / Vec | 2.33 | 2.51 | +7.7% |
| small tiles / finite | 2.48 | 2.99 | +20.6% |
| small tiles / mapped | 2.32 | 2.60 | +12.1% |
| single strip / Vec | 7.79 | 7.95 | +2.1% |
| single strip / finite | 8.25 | 8.17 | −1.0% |

The tiny sample timings varied substantially between sequential rounds
(e.g. mapped base 1.81–4.25 ms). The strict ≤1% ordinary-decode performance
gate is NOT certified by this noisy cloud capture. The candidate adds no
new floating decode work to the existing integer decoder; the sample-format
classification check is merely reordered. Re-run paired measurements on a
stable target machine before treating these deltas as code-associated
regressions or improvements. No existing performance claim is replaced by
this table.
