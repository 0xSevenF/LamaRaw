# Canon ordinary CR2 and explicit headerless profile proof

## Scope

These are eight distinct public CC0 1.0 manifest inputs, SHA-256 and exact
byte length checked before any decoder call. They were selected from the
smallest previously unverified agreeing single-component Canon CR2
manifest rows, excluding already proven inputs and separately assigned
reduced/dual-pixel cases. Seven files are actual classic TIFF/CR2 containers;
one, PowerShot SX40 HS, is a headerless CHDK dump with a misleading `.CR2`
filename extension. It is not counted as ordinary container support. No
source RAW, decoded raster, original filename, or extraneous EXIF field is
committed. Locate the exact public fixture via its SHA in
[`corpus/manifest.tsv`](../corpus/manifest.tsv).

The seven ordinary files use the isolated public source
`e8c6f3f5ea05fea9d74b18598150551c449e7958`, Linux x86-64, Blood 0.0.28
`BLOOD_CPU=native --release --opt 3 --lto thin`, Clang/Lld 19.1.7. Live
reference LibRaw 0.22.3 at `cf02d66eb5c19d4e46df7aee0582e47a4918509a`
and LibRaw 0.23 snapshot `42f89c165763272a5482a254c446337f8048e0df`
both returned the manifest FNV-1a and were compared over their full
packed little-endian u16 raster. All seven then matched LamaRaw's Vec,
finite (256 MiB budget), packed byte C ABI, typed path-file C ABI,
borrowed C ABI, full-strided typed, finite borrowed, cropped-strided typed
and cropped-strided byte C ABI paths. Output padding and terminal canaries
were preserved; short output rejected without writes; tested calls had
zero Blood runtime traps. Optical black means, where available, were
compared independently by absolute sensor-coordinate row/column parity on
the live reference raster. Seven ordinary inputs × seven actual C ABI
output paths gives 49 exact ABI comparisons, in addition to the CLI paths.

| Camera | raw W×H×cpp | bits | raw FNV-1a | tested path |
|---|---|---:|---|---|
| PowerShot G15 | 4160×3124×1 | 12 | `f2347cc53ac74a42` | classic CR2 |
| EOS Rebel T3 | 4352×2874×1 | 14 | `b51e0a5b73ce9ac3` | classic CR2 |
| PowerShot SX40 HS | 4176×3060×1 | 12 | `bf1d2a6d585de1b9` | explicit CHDK12 only |
| EOS Rebel T3i | 5344×3516×1 | 14 | `08a0827e1ceee6be` | classic CR2 |
| PowerShot G1 X | 4496×3366×1 | 14 | `0d023f27892d67ae` | classic CR2 |
| PowerShot G1 X Mark II | 4480×3366×1 | 14 | `d4b6ced9a68dd520` | classic CR2 |
| PowerShot SX60 HS | 4768×3516×1 | 12 | `a9441d2f463471f4` | classic CR2 |
| EOS Rebel T5i | 5280×3528×1 | 14 | `fb93e24fd77a6db6` | classic CR2 |

See the exact source SHA-256, full raw-output SHA-256, individual recorded
manifest reference status/hashes, live reference results, shape, raw CFA,
selected container tags, native and effective metadata, and API mode in
[`canon-cr2-ordinary-batch-e8-linux-2027-01-01.tsv`](../bench/evidence/canon-cr2-ordinary-batch-e8-linux-2027-01-01.tsv).
All seven ordinary files have four agreeing manifest reference hashes;
SX40 has three agreeing hashes. RawSpeed, RAWmakase and rawler are recorded
manifest results here, not new live runs. The proof does not imply support
for every camera mode, alias, compressed variant, reduced RAW, or later
private/combined source. No claim is made about mapped CR2, which was
unsupported in the historical public base.

## Native calibration versus effective defaults

SensorInfo dimensions, native active crop (inclusive bounds in file,
converted into left/top/width/height in the ABI), raw CFA tag, file orientation
and available recorded optical-black rectangle were checked independently
from the exact physical files. Native integer gain and black words are
in RGGB camera-coefficient order, not a crop-adjusted CFA ordering.
LibRaw's reported MakerNote native fields were separated from its effective
user-visible crop, maximum, black estimate, repeating black correction and
linear maximum. Effective fields are not substitutes for recorded data.

| Camera | file-native crop | recorded black RGGB | recorded specular white | effective LibRaw crop / maximum |
|---|---|---|---|---|
| G15 | 128/35/4000/3000 | 128/128/128/128 | absent | 104/12/4048/3047 / 4095 |
| Rebel T3 | 72/23/4272/2848 | 2047/2047/2047/2048 | 15094 | 62/18/4290/2856 / 13584 |
| Rebel T3i | 152/56/5184/3456 | 2047/2047/2048/2048 | 12279 | 142/52/5202/3464 / 13584 |
| G1 X | 108/76/4352/3264 | 512/512/512/512 | absent | 80/50/4404/3316 / 16383 |
| G1 X II | 108/256/4352/2904 | 512/512/512/512 | absent | 80/50/4400/3316 / 16383 |
| SX60 HS | 124/38/4608/3456 | 128/128/128/128 | absent | 96/16/4672/3500 / 4095 |
| Rebel T5i | 84/64/5184/3456 | 2047/2047/2048/2048 | 15966 | 72/52/5208/3476 / 15360 |

Four PowerShot files use ColorData type 7/count 5120/subversion 65533.
Native WB words at offset 71 and black words at 264 agree both with direct
MakerNote inspection and the independent live reference. No recorded
specular-white field was established in this layout, so the coded-precision
white fallback (4095 or 16383) is identified as a fallback, not native data.
The two already recognized DSLR layouts 1273/10 and 1312/10 separately
match the exact native WB, black and specular-white values. Native crop
and CFA agree with the selected file tags; user-visible crop differs from
LibRaw's defaults. Optical means and recorded rectangles were verified on
G15, G1 X, G1 X II and SX60 HS. These measured parity-site means can differ
from both the recorded black and LibRaw's effective estimate. All-zero
optical bounds on the other ordinary files are treated as absent, not a
1×1 rectangle. The full TSV records exact observations, including native
WB and both effective reference phases. Matrix/ICC, all EXIF and all
camera-mode calibration are **not** claimed complete.

The Rebel T3 exposes a specific historical public-source metadata gap:
ColorData type 3/count 1346/subversion 9 is not recognized in the tested
e8 source. Direct file word values and independent live MakerNote fields
agree at WB offset 63 (`2024/1024/1024/1780`), black offset 719
(`2047/2047/2047/2048`), and specular white offset 724 (`15094`). Offset
723 is the normal-white word (`14582`), not the specular-white field.
The baseline returns no native WB or black, and coded-white fallback
16383; its successful raw raster is unchanged. This is a scoped, proven
native calibration gap in the tested old public source, not a statement
about a newer local branch. A separate narrow calibration change tests the
precise count/version pair rather than broadening other layouts.

## SX40 HS is an explicit headerless fixture

The exact CC0 input SHA is
`dceb1c207067575f415b0da676723bcd9a0acd143eee8f200a1ef8a1c762ac23`
(19,167,840 bytes). It has no TIFF or CR2 signature and its exact length is
4176×3060×12/8. The pinned LibRaw identify table recognizes this as an
SX40 HS CHDK dump; LamaRaw does not infer a model from its file size or
extension. Generic e8 container decode reports UNSUPPORTED. The separate
explicit CHDK implementation from
`8bff04c3d4c6df605658b450de8c65cba8548e5f` was tested using caller-supplied
width 4176, height 3060, packing `LAMARAW_HEADERLESS_CHDK12_LE16_MSB`
(2), row pitch 6264 encoded bytes, and exact length. Parallel, serial,
finite and strided paths all produced full byte-exact raster SHA
`3477b7eb60e51526959cf4d38c134d10b8c02f07d5111762681c22b42f5005ae`
and manifest FNV `bf1d2a6d585de1b9`, matching both live LibRaw versions.
Native capture tags are absent. LibRaw's file-size profile/effective CFA,
black 118, crop 96/16/4072/3044 and white 4095 are not file-native
metadata. This evidence is explicit caller-profile scope only, never
ordinary CR2 auto recognition.

## Reproduction

Compile the repository CLI and C ABI on the precise source under test,
use the manifest's exact verified public files stored outside Git, and
use the [`bench/cr2_ordinary_reference.cpp`](../bench/cr2_ordinary_reference.cpp)
consumer linked against each pinned LibRaw static archive. Example:

```sh
c++ -std=c++17 -O3 -I"$LIBRAW_SRC" bench/cr2_ordinary_reference.cpp \
  "$LIBRAW_SRC/lib/libraw.a" -pthread -lm -lz -o build/cr2-ordinary-ref
build/cr2-ordinary-ref "$LAMARAW_SAMPLE" build/check.u16le 1
build/lamaraw bench --runs 1 --dump build/actual.u16le "$LAMARAW_SAMPLE"
cmp build/check.u16le build/actual.u16le
```

The source-specific CLI and ABI outputs were independently compared with
both full raw rasters and source-tag observations; the manifest hashes
alone were not treated as metadata or output-buffer proof. No public raw
file, decoded dump, or original photo filename is included in this branch.

## Paired performance and T3 calibration regression controls

Three sequential rotating/alternating rounds of seven warm runs per mode,
with the exact same public input, release toolchain and output FNV checked
after each run. Historical e8 release and T3 calibration code
`de1a6f622fdb6610f0bca4145132e7a25700cce2` are separate builds;
LibRaw 0.22.3 was pinned as above, built without OpenMP. LibRaw time is
`unpack()` including reference output allocation after `open_buffer` and
excludes file read/hash. LamaRaw ordinary CLI includes its parse/decode
and owned output allocation; mapping/read/hash are outside the timer.
Finite ordinary runs use 256 MiB and serialize decoding. Whole-process
peak RSS was measured using Linux `wait4`, separately from decode time.
[`canon-cr2-ordinary-paired-linux-2027-01-01.tsv`](../bench/evidence/canon-cr2-ordinary-paired-linux-2027-01-01.tsv)
contains all 120 process summaries (105 ordinary and 15 explicit SX40),
median and minimum of seven runs, round, source-build category, hash,
worker setting and peak RSS. No competing decoder benchmark or build was
scheduled during this capture; the shared cloud's timings remain noisy.

Ordinary CR2 entries, median of three seven-run medians:

| Camera | base Vec ms | calibrated Vec ms | base finite ms | calibrated finite ms | LibRaw ms | calibrated Vec factor |
|---|---:|---:|---:|---:|---:|---:|
| G15 | 65.81 | 70.88 | 118.41 | 125.35 | 234.803 | 3.31× |
| T3 | 39.34 | 47.44 | 100.69 | 106.60 | 221.946 | 4.68× |
| T3i | 69.75 | 69.74 | 123.92 | 130.17 | 315.471 | 4.52× |
| G1 X | 40.94 | 35.79 | 124.66 | 124.08 | 242.885 | 6.79× |
| G1 X II | 41.61 | 49.93 | 106.42 | 101.72 | 237.161 | 4.75× |
| SX60 HS | 44.86 | 45.02 | 124.24 | 136.75 | 276.872 | 6.15× |
| T5i | 42.10 | 59.72 | 149.07 | 157.56 | 290.727 | 4.87× |

Max observed peak RSS in KiB (across three process runs):

| Camera | base Vec | calibrated Vec | base finite | calibrated finite | LibRaw |
|---|---:|---:|---:|---:|---:|
| G15 | 76796 | 76024 | 79104 | 79100 | 43968 |
| T3 | 72692 | 74816 | 77944 | 77948 | 43224 |
| T3i | 100764 | 101152 | 111628 | 111696 | 60132 |
| G1 X | 58324 | 59468 | 69372 | 69372 | 53368 |
| G1 X II | 58936 | 57644 | 67900 | 67900 | 53432 |
| SX60 HS | 60652 | 60788 | 71032 | 71036 | 57064 |
| T5i | 67212 | 68652 | 76460 | 76456 | 61620 |

The calibrated build is faster than the pinned single-thread reference on
these seven outputs; it often uses more whole-process RSS. There is no
memory-win or universal speed claim, and no new test of mapped CR2.
The ordinary-decode ≤1% regression gate is **not certified** by this noisy
cloud capture. T3 Vec median rose 20.6% (39.34→47.44 ms), finite rose 5.9%.
Untouched controls varied widely as well (G1 X Vec -12.6%, T5i Vec +41.9%;
T5i base round medians 85.12/42.10/41.43 ms). The only runtime calibration
source change recognizes one exact tag length/version and reads the native
four black, four WB and one white word for T3. No new pixel work or whole
frame copy is added. Re-run the paired controls on a stable target before
attributing any observed delta to this metadata change or claiming the
strict gate passes. No earlier benchmark baseline is overwritten here.

SX40 is a different, explicitly selected headerless unpacking contract,
measured on source `8bff04c3d4c6df605658b450de8c65cba8548e5f`; input buffer
and borrowed destination are prepared before timing. Native LibRaw unpack
still includes its owned output allocation. Both produce the identical
full u16 raster; timings are not identical ownership contracts:

| explicit CHDK12 mode | median ms | factor vs native LibRaw 35.037 ms | peak KiB |
|---|---:|---:|---:|
| parallel | 1.071 | 32.71× | 46916 |
| serial | 4.571 | 7.67× | 46652 |
| finite | 4.444 | 7.88× | 46776 |
| strided | 0.921 | 38.04× | 46780 |
| LibRaw unpack | 35.037 | 1.00× | 46752 |

These are measured native packed-output stage results only, not a camera
identification, rendering, cross-platform or 1000× claim.
