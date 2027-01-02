# Canon EOS 5D IV indexed native DP paired process timings

Linux x86_64 cloud, 9 logical CPUs available,
Blood 0.0.28, Clang/Lld 19.1.7, release
scripts/build_lib.sh with BLOOD_CPU=native and BLOOD_THREADS=8.
LamaRaw context uses safe-mode flags, unlimited decode budget
and caller-owned packed u16 output. The public old-base source is
e8c6f3f5ea05fea9d74b18598150551c449e7958. Initial indexed candidate
source 2e50a55ea6d198786e2ac6c4b46bfeb532d0473f is superseded.
Revised source 6c59598562898f3679ac16b7954768ffd4e5a77f restores
the original ordinary prepare_mosaic function text byte-for-byte.
The revised shared library was rebuilt from identical runtime code
before the final test-only guard additions to that commit.

Exact public CC0 input SHA-256
85bfec149261ffbae90797e45caae5e204e1e61ac62b92783925b5ee0f267d76,
61,940,429 encoded bytes. Every timing run after one warm-up
checked full 31,262,720-word FNV against independently verified
native reference for the selected 6880x4544 physical plane.
Primary f62ee9b96976b2cf, secondary 01cd172c138c0a11.

Five alternating independent process pairs per comparison, seven
warm-cache timed runs per process, median of process medians. File
read and output hash are excluded. LamaRaw times entire borrowed
decode call, including shape/metadata validation and native unpack
into preallocated caller output. Pinned LibRaw 0.22.3 commit
cf02d66eb5c19d4e46df7aee0582e47a4918509a, GCC14.2 -O3
-DLIBRAW_NOTHREADS -DUSE_ZLIB (serial direct path, use_rawspeed=0),
is opened from resident encoded input for each run; reports
open_buffer+unpack and unpack-only separately, no rendering or
fallback. These are not identical allocation policies. Full process
peak RSS measured via Linux getrusage in KiB, including encoded
input, output, runtime/bookkeeping; not isolated scratch memory.

| Revised comparison | LamaRaw median ms | LibRaw median open + unpack ms | LibRaw unpack-only ms | Observed speed ratio |
| --- | ---: | ---: | ---: | ---: |
| Indexed primary | 60.347 | 494.073 | 493.894 | 8.19x |
| Indexed secondary | 60.508 | 480.948 | 480.788 | 7.95x |

Process median ranges: indexed primary LamaRaw 51.732–62.156 ms,
LibRaw 476.629–515.395; indexed secondary LamaRaw 53.470–70.047,
LibRaw 475.725–507.637. Peak RSS primary LamaRaw 130140–133420
KiB, LibRaw 124780–124996; secondary LamaRaw 131676–133084,
LibRaw 124880–124976. This specific path is faster than the pinned
serial LibRaw reference at a slightly higher observed process peak,
not a claim against RawSpeed or threaded LibRaw, or other files.

## Ordinary primary regression control

The initial superseded source had median 61.174 ms compared
with old-base 57.285 ms, ranges 53.109–86.777 and 52.715–67.365.
The revised source preserves the ordinary preparation function
text exactly, but the second cloud capture remained noisy: old
median 61.790 ms (53.648–77.053), revised 65.854 (52.070–114.226),
with large pair-to-pair variation. Peak RSS overlapping:
old 131968–133380 KiB, revised 130092–134440. Both sets checked
exact output every run. No claim of zero ordinary-primary timing
regression can be made from these cloud results. Stable target PC
control is still required before performance adoption/claim.
Do not use the initial candidate timings as final evidence.

Raw rows:
* [initial superseded source](../bench/evidence/cr2-dp-initial-superseded-perf-linux-2027-01-01.tsv)
* [revised source](../bench/evidence/cr2-dp-revised-perf-linux-2027-01-01.tsv)

Reproduction harnesses: [LamaRaw](../bench/baselines/cr2-indexed-dp/lamaraw_perf.cpp)
and [LibRaw](../bench/baselines/cr2-indexed-dp/libraw_perf.cpp).
Compile each LamaRaw consumer with g++ -O2 -std=c++17 and link
against its exact built shared library (set runtime search path);
define BASELINE for the old-base build. Run input, mode (0 ordinary,
1 indexed primary, 2 indexed secondary), 7. The LibRaw consumer
links pinned static LibRaw with -lz -pthread -lm and takes input,
shot (0 primary or 1 secondary), 7. Alternate A/B then B/A for
each of five process pairs, ensuring no overlapping performance
capture. The timing probes check exact physical size and every
output hash; independently verify full input SHA before executing.
