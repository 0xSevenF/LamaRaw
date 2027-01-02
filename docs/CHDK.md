# Explicit headerless CHDK sensor dumps

These inputs are not self-identifying CIFF CRW containers. The caller must
know the encoding and full raw geometry; automatic probe/open does not
identify a camera from a byte length. No make/model, crop, CFA, white
balance, EXIF, optical black, or effective calibration is invented.

The Blood entry `lamaraw.api.decode_headerless_into` and additive ABI-1
`lamaraw_decode_headerless_u16_v1` currently support packing ID 1,
`LAMARAW_HEADERLESS_CHDK10_LE16_MSB`: eight consecutive MSB-first 10-bit
samples in five little-endian 16-bit words. Width must be divisible by 8.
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
MSB- or LSB-first pack. All 10-bit bit patterns are valid samples; a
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
