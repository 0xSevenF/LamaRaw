# Native reduced CR2 same-stage performance

This measures four exact physical native reduced rasters, not
rendered color4_image or RGB. Source tested
1adab351a6537c8d4d164d7044c0fb1869728d84 on public base
e8c6f3f5ea05fea9d74b18598150551c449e7958. Linux x86_64
cloud, 9 logical CPUs available, Blood 0.0.28, Clang/Lld 19.1.7,
release scripts/build_lib.sh, BLOOD_CPU=native, BLOOD_THREADS=8.
Explicit reduced entropy is internally serial. Consumer harnesses
built using GCC14.2 -O3. The exact public CC0 input SHA was
checked before each timing comparison; all 4 files x 5 alternating
independent A/B process pairs x 2 engines x 7 warm runs checked
the native FNV after every run. One warm-up per process.
Raw paired data in the
[performance TSV](../bench/evidence/cr2-reduced-native-perf-linux-2027-01-01.tsv).

Input file read excluded, both encoded buffers resident and both
packed outputs preallocated before timing. LamaRaw times the full
versioned borrowed decode, including validation and native group
writes. Pinned LibRaw 0.22.3
cf02d66eb5c19d4e46df7aee0582e47a4918509a
(release -O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB, RawSpeed disabled)
times open_buffer + native NO_INTERPOLATE unpack + explicit
packing of original Y/chroma groups into the same full raster.
For the exact EOS50D/EOS5DII inputs the tested public width
override exposes full encoded geometry rather than the default
normalized crop; no upstream source patch, no RGB conversion or
chroma interpolation. The LibRaw unpack-only median is separately
recorded as a conservative alternative comparison. All full-stage
FNV values match the independently verified actual native arrays.
Process peak RSS via Linux getrusage includes resident input,
packed output, reference internal storage, runtime and bookkeeping,
not isolated library scratch.

| Exact native packed file | LamaRaw ms | LibRaw same-stage ms | LibRaw unpack-only ms | Observed same-stage speed ratio | LamaRaw / LibRaw peak RSS median KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| EOS 50D mRAW full | 93.604 | 168.543 | 160.602 | 1.80x | 37412 / 94632 |
| EOS 7D Mark II sRAW | 77.055 | 154.315 | 151.376 | 2.00x | 32468 / 71624 |
| EOS 7D Mark II mRAW | 128.739 | 269.048 | 257.084 | 2.09x | 50596 / 138604 |
| EOS 5D Mark II mRAW full | 114.701 | 238.956 | 226.300 | 2.08x | 47780 / 125732 |

Observed process median ranges (LamaRaw vs LibRaw):
50D 88.143–104.281 vs164.583–183.477 ms;
7DII sRAW 72.913–83.549 vs152.567–158.397;
7DII mRAW117.081–132.889 vs260.952–292.860;
5DII mRAW111.731–120.208 vs227.969–247.660.
Peak RSS ranges likewise disjoint; raw TSV preserves all pairs.

The direct caller-owned native route reduces process peak RSS
medians by approximately 60%, 55%, 64%, 62% respectively
against this particular reference's expanded intermediate storage.
This is not a general memory/speed claim, no RawSpeed or other
decoder timing here, and no latest combined source or target-PC
timing claim. The complete old ordinary CR2 source remains
byte-for-byte preserved; stable machine regression control for the
combined branch remains a separate gate before performance claims.

Reproduce with the two independent timing consumers
[LamaRaw](../bench/baselines/cr2-reduced-native/lamaraw_perf.cpp)
and [LibRaw](../bench/baselines/cr2-reduced-native/libraw_perf.cpp).
Compile the first against the exact shared LamaRaw library and
manual header with runtime link path; second against pinned
static LibRaw with -lz -pthread -lm. Each takes input, native
width, native height, group height (1 or 2), expected full-native
FNV hex, 7. Alternate five pairs, isolate other CPU work and
verify the input SHA first. No images or decoded samples stored.
