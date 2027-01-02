# Explicit headerless CHDK sensor dumps

These inputs are not self-identifying CIFF CRW containers. The caller must
know the encoding and full raw geometry; automatic probe/open does not
identify a camera from a byte length. No make/model, crop, CFA, white
balance, EXIF, optical black, or effective calibration is invented.

The Blood entry `lamaraw.api.decode_headerless_into` and additive ABI-1
`lamaraw_decode_headerless_u16_v1` support packing ID 1,
`LAMARAW_HEADERLESS_CHDK10_LE16_MSB`: eight consecutive MSB-first 10-bit
samples in five little-endian 16-bit words, and packing ID 2,
`LAMARAW_HEADERLESS_CHDK12_LE16_MSB`: four consecutive MSB-first 12-bit
samples in three little-endian words. Width must be divisible by 8 or 4
respectively.
The caller supplies input byte pitch and output sample pitch, both at
least the active row sizes; input length must equal source pitch times
height exactly. Output is native-endian u16, full sensor coordinates,
with inter-row padding and trailing samples untouched. Input and output
must be valid, immutable/disjoint as appropriate and naturally aligned
for u16 output. No pointer is retained, no extra frame or row scratch is
allocated. Layout, checked arithmetic, hard and context limits, and
finite memory budget are validated before any writes. A finite budget
counts the encoded input and required destination span, including
inter-row pitch, and uses serial decode. Unlimited mode schedules
disjoint row bands through the caller's Tasks service; context threads=1
also chooses serial.

This packing follows the independent LibRaw 0.22.3
`packed_load_raw` 16-bit-word bitstream convention, not a bytewise
MSB- or LSB-first pack. All 10/12-bit bit patterns are valid samples; a
headerless file has no checksum or redundancy with which to detect
same-length pixel corruption.

## Physical evidence, 10-bit

Decoder source `ef680036af478bd1661fbd857edb4fb5bb8be3c2` and physical
consumer source `be241b877e8a0a61c61d8df68f915100113e7188`, public base
`e8c6f3f`. Two authorized CC0 corpus files were reobtained and SHA-256
verified after a cloud reset. Each was decoded through parallel, forced
serial, exact finite-budget and strided C ABI outputs. All four modes
matched complete u16 LE bytes from a fresh generic word-bitstream oracle
and fresh live LibRaw 0.22.3 (`cf02d66eb5c19d4e46df7aee0582e47a4918509a`).
Their hashes also agree with all four independent corpus manifest
references and the previously checked LibRaw 0.23.0 raw SHA values.
[Physical evidence](../bench/evidence/chdk10-physical-linux-2027-01-01.tsv).

| Manifest catalog label | Full raw geometry | FNV-1a 64 | Proof |
|---|---:|---|---|
| PowerShot A610 | 2672 × 1968 | e20dcd4ec4818efc | all four explicit paths exact |
| PowerShot A540 | 2888 × 2136 | 12acb4bdb6a029b8 | all four explicit paths exact |

LibRaw's effective fields are not file-native metadata. It calls the
A540 corpus file “PowerShot S3 IS” because these headerless layouts share
a file-size heuristic. The explicit decoder intentionally returns only
the samples supplied under the caller's asserted dimensions and
packing; these two proofs are **explicit profile** coverage, not
automatic CRW recognition or capture metadata parity.

## Development performance observations

Blood 0.0.28 native CPU release opt3 thin LTO, Linux x86_64, Clang/Lld
19.1.7. Five alternating rounds of seven warm decodes per mode.
[80 raw measurements](../bench/evidence/chdk10-paired-linux-2027-01-01.tsv)
contain exact source fixture SHA, geometry, FNV, requested worker count,
median/min decode time and process peak RSS (wait4 ru_maxrss KiB). The
caller owns and preallocates both buffers before timing the direct API;
the LibRaw unpack-only control is timed after open_buffer and includes
its internal output allocation. Read, context creation, hash and dump
are excluded from the direct timings. Different ownership contracts
preclude a universal apples-to-apples speed claim.

| Fixture | Direct 1 worker ms | Direct 2 workers ms | Direct 4 workers ms | Direct 9 workers ms | Forced serial ms | Finite ms | Strided 9 ms | LibRaw unpack ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| A610 | 1.885 | 1.094 | 0.732 | 0.793 | 2.112 | 2.109 | 0.896 | 13.443 |
| A540 | 2.340 | 1.333 | 0.984 | 0.763 | 2.268 | 2.595 | 0.920 | 17.235 |

Values are medians of five process medians, 7 runs per process after one
warm-up. Nine-worker direct process peak RSS ranges for A610 and A540
were 19708–19892 and 22812–22840 KiB respectively, versus forced serial
19580–19764 and 22396–22584 KiB. No universal peak-memory reduction,
cross-platform speed or no-regression gate is claimed. Physical output
remained exact.

## Regression and reproduction

Fresh reconstructed-source Blood check and both independent focused tests
passed. Full release workspace 102/103 passed, sole pre-existing
unavailable libtiff-generated corpus; complete C/C++ ABI consumer suite
passed with 41 required exports on this public base. The C ABI test
covers static independently packed values, source/destination padding,
all short source prefixes, trailing input, invalid context, packing,
dimensions/pitch, overflow, context limits, exact finite budget and
one-byte-below, unchanged canaries and unchanged auto-probe. The large
independently packed 1032×513 case checks every pixel, disjoint rows and
finite serial parity. General ten-second fuzz run: 10,875 cases without
findings; this existing container fuzzer does not exercise the explicit
headerless API.

Compile the physical consumer against the built shared library:

~~~sh
cc -std=c11 -O2 -I include tests/c/test_chdk_physical.c -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/test_chdk_physical
BLOOD_THREADS=9 build/test_chdk_physical "$LAMARAW_SAMPLES/A610.CRW" 2672 1968 parallel e20dcd4ec4818efc 7 build/a610.u16le
BLOOD_THREADS=9 build/test_chdk_physical "$LAMARAW_SAMPLES/A540.CRW" 2888 2136 strided 12acb4bdb6a029b8 7 build/a540.u16le
~~~

Use the exact SHA-pinned sample and compare packed u16 LE dumps with
an independently built LibRaw oracle; sample files and dumps stay
outside version control. Windows, macOS and Android execution remain
unverified.

## 12-bit profile and additional 10-bit proof

Exact extended decoder/consumer source
`7430eedcbd4d8bcceea399a10c14d2683c41e098`. Packing 2 was established by
a SHA-pinned A480 full-byte comparison with a generic independent
16-bit-word bitstream reader and freshly rebuilt LibRaw 0.22.3. Static
independent four-sample vectors (including width divisible by four but
not eight) and a 1036×513 independently encoded parallel/finite strided
case test every sample, pitch/extra-output canaries, wrong profile,
truncation, and finite budget one byte short. Existing 10-bit tests and
ABI signatures are preserved, and all four A610/A540 physical paths were
rechecked exactly.

Additional SHA-pinned public CC0 inputs below match all successful
manifest references (counts shown), freshly unpacked full sensor bytes
from LibRaw 0.22.3, and
direct parallel, forced serial, finite and strided output. The catalog
labels are not inferred by the decoder. A480 is identified as SX110 IS
by LibRaw's size heuristic; A550/A570 IS as A620.

| Manifest catalog label | Bits | Geometry | FNV-1a 64 | Agreeing manifest refs |
|---|---:|---:|---|---:|
| A480 | 12 | 3720 × 2772 | 140480a12165409f | 4 |
| A550 | 10 | 3152 × 2340 | 85e9ef4ca60650dd | 4 |
| A570 IS | 10 | 3152 × 2340 | 3868da1f11d156c4 | 4 |
| A620 | 10 | 3152 × 2340 | 25ad7b990fea632a | 4 |
| A640 | 10 | 3736 × 2772 | 6d9fb9962523d0c2 | 4 |
| A720 IS | 10 | 3336 × 2480 | 4db6ee815aaf02e4 | 4 |
| D10 | 12 | 4104 × 3048 | eb8adf6c5f3602dd | 3 |
| ELPH 130 IS | 12 | 4704 × 3504 | 61f605f233ff9f3b | 3 |
| ELPH 180 | 12 | 5248 × 3920 | 58811be2e5500911 | 2 |
| SX110 IS | 12 | 3720 × 2772 | 000955bf4d2e616d | 4 |
| SX150 IS | 12 | 4464 × 3276 | 18c67f9d3b32fc3c | 3 |
| SX160 IS | 12 | 4704 × 3504 | fc586212ac48e1c4 | 3 |
| SX20 IS | 12 | 4080 × 3048 | 3c9a7505c68e0692 | 2 |
| SX220 HS | 12 | 4168 × 3060 | 5483873690dee17e | 4 |
| SX260 HS | 12 | 4176 × 3060 | 898e954d1813ce6b | 3 |
| SX710 HS | 12 | 5344 × 3950 | 244956dff624d73b | 2 |

[Physical evidence](../bench/evidence/chdk12-physical-batch-linux-2027-01-01.tsv)
records exact SHA-256, full raw byte SHA-256, geometry, explicit packing,
and separate reference effective fields. [Paired evidence](../bench/evidence/chdk12-paired-batch-linux-2027-01-01.tsv)
records three alternating seven-decode rounds, same caller-owned and
LibRaw allocation-contract caveats as above, all exact. Combined with
A610/A540, all 18 requested manifest-consensus headerless CHDK files
are now proven individually (7 ten-bit and 11 twelve-bit). This does
not include blank-reference files or establish automatic camera
recognition, native calibration or capture metadata.

[10-bit profile regression controls](../bench/evidence/chdk10-profile-regression-linux-2027-01-01.tsv)
compare the original 10-bit source (ef68003) against the extended source
(7430eed), all 100 exact observations. Timing variation in the cloud is
material at sub-millisecond scale: paired median ratios range from
0.837 to 1.100 across these unchanged profile modes. The strict 1%
performance gate is not certified; a controlled host measurement is
required before a universal speed or no-regression claim.

Full release suite was rerun on source 7430eed after restoring public
Debian libtiff development headers and tiffcp tools
4.7.0-3+deb13u3 to a scratch prefix, using the installed libtiff 4.7.0
runtime. Dev package SHA-256
`06b5847f751423fa8dfe1a05dca9bdf1e6deb51fee254c5d2407ed4e32bb0a17`;
tools package SHA-256
`8f8028c123973249ec8928b1c081e103dab0b83d3339276df8dcfc1581d84cb1`.
The repo generated all 35 TIFF reference cases and all **105/105** release
tests passed, including four focused CHDK tests. Full C/C++ ABI consumer
suite and 41 exports passed. New-source ten-second general container
fuzz: 11,053 cases without findings (explicit API malformed controls
are covered separately). No system package was changed.

### Additional physical timing observations

These are medians of three per-process medians, seven warm calls each.
Candidate output buffers are preallocated; LibRaw unpack includes its
internal output allocation, so these columns have different ownership
contracts. Run-to-run cloud scheduler variation is visible; no universal
speed, memory reduction or strict no-regression claim follows. Every
timed output hash is exact; peak process RSS for all modes is in the TSV.

| Fixture | Parallel (9) ms | Forced serial ms | Finite ms | Strided (9) ms | LibRaw unpack ms |
|---|---:|---:|---:|---:|---:|
| A480 | 2.787 | 4.294 | 4.375 | 1.376 | 56.932 |
| A550 | 2.200 | 2.920 | 2.899 | 1.102 | 35.662 |
| A570 IS | 0.725 | 2.362 | 2.941 | 1.024 | 16.947 |
| A620 | 0.885 | 2.505 | 2.290 | 0.910 | 16.185 |
| A640 | 1.006 | 3.974 | 3.387 | 1.030 | 26.124 |
| A720 IS | 1.864 | 2.798 | 2.920 | 0.991 | 21.907 |
| D10 | 1.066 | 4.870 | 5.090 | 1.002 | 31.107 |
| ELPH 130 IS | 2.192 | 6.263 | 7.207 | 1.922 | 67.469 |
| ELPH 180 | 2.618 | 8.239 | 8.397 | 2.315 | 90.033 |
| SX110 IS | 1.189 | 3.733 | 3.676 | 0.809 | 50.074 |
| SX150 IS | 1.481 | 6.907 | 5.928 | 1.756 | 37.864 |
| SX160 IS | 2.296 | 6.722 | 6.294 | 1.377 | 48.079 |
| SX20 IS | 1.620 | 4.945 | 4.420 | 1.240 | 43.753 |
| SX220 HS | 1.106 | 4.995 | 4.449 | 1.034 | 31.253 |
| SX260 HS | 1.614 | 5.031 | 5.432 | 1.451 | 39.357 |
| SX710 HS | 2.782 | 7.477 | 7.606 | 2.122 | 64.842 |

[A480 12-bit scaling](../bench/evidence/chdk12-scaling-linux-2027-01-01.tsv)
contains 20 additional exact observations (five alternating seven-run
rounds for requested worker counts 1, 2, 4 and 9). Median direct
times were 3.941, 2.287, 1.690 and 1.311 ms respectively, with process
peak RSS ranges 38140–38320, 38204–38328, 38268–38452 and 38268–38468
KiB. No linear-scaling claim.

A further standalone deterministic explicit ABI property run (seed 12)
checked 2,000 valid random packed word streams (1,000 per bit depth)
against an independent bit-by-bit oracle, plus 2,000 malformed argument
variants (truncated/trailing data, fractional groups, short output,
short pitch, zero height, overflowing pitch and unsupported packing).
Every valid output and padding canary matched; every invalid case
failed before writing, with zero traps. The temporary oracle and
public raw dumps were not committed.

For the 12-bit physical consumer, select the bit depth explicitly:

~~~sh
BLOOD_THREADS=9 build/test_chdk_physical "$LAMARAW_SAMPLES/A480.CRW" 3720 2772 12 parallel 140480a12165409f 7 build/a480.u16le
~~~
