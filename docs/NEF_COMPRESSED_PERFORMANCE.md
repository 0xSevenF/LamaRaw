# Nikon deterministic compressed native mosaic performance

Three previously proved SHA-pinned public CC0 Nikon NEF files, at the
deterministic native coded/curve-mapped mosaic stage. Exact joint source
a0ad9c3f502f2039a8eeed21fdef95021985290d, frozen rebuilt release shared
library SHA-256 026d4cbcf1c7b71a512558ac9e62c5a69ddf53296d25a3fe4f328a1912ae4fed.
Linux x86_64, Blood0.0.28, release build (default CPU target), Clang/Lld19.1.7.
Native-stage independent build and pixel evidence in NEF.md and
[the joint proof](../bench/evidence/nikon-compressed-native-joint-linux-2027-01-01.tsv).

Core reference libraries are pinned LibRaw 0.22.3
cf02d66eb5c19d4e46df7aee0582e47a4918509a, archive SHA-256
d7198928c319a8b15db58aa2a4547a66dd30f7c0cb852af0206842ce99b1b717,
and official 0.23 snapshot 42f89c165763272a5482a254c446337f8048e0df,
archive SHA-256 407e529b82fea434efd29534c7c3ab72da1888a84397a0698c68a5ad3c142a5a.
Actual recovered reference build logs confirm GCC14.2 -O3 -DLIBRAW_NOTHREADS
-DUSE_ZLIB, no RawSpeed/OpenMP. Benchmark consumers GCC14.2 -O3, with
OpenSSL3.5.10 digest verification; executable SHA-256s:
LamaRaw 2194125da14653147a18c0e1af894ac6a1a70f050031c92670b43f3ac9f91254;
LibRaw0223 de5dc3110c4cca928cd208374b732a0b2d821bae7b7dcc4d17987cb080b36393;
LibRaw023 d82d260600a2a54f33ea6807bd85cad4e5400d8f30cea1c4885d20aab81a15b7.
The actual dynamic-link path was checked against the immutable frozen
LamaRaw library before running.

All three files were independently reacquired after cloud reset at exact
manifest sizes and SHA-256. Input file reads and context/object
construction are excluded from timed interval. LamaRaw interval includes
borrowed full shape query, caller-owned aligned output allocation and
native decode. LibRaw interval includes open_buffer and full native
unpack including its own storage allocation; unpack-only time is also
recorded separately. All processes on same CPU affinity 0, BLOOD_THREADS=1,
LamaRaw context threads=1; pinned LibRaw single-thread builds.
Exclusive slot, no other heavy CPU/network work. One fresh-process warm
group plus seven fresh-process measured groups per exact physical file,
rotating/reversing all four variants. Finite LamaRaw max_memory=256MiB
(includes supplied input/output and scratch), unlimited path separate.

Every run checked full native geometry, directly serialized u16 LE
FNV-1a and SHA-256 against already independent same-stage native proof
(complete words, not a partial checksum, no raster dump). Candidate also
checked coded 12-bit shape and both surrounding guards. Reference respects
actual row pitch; coded-bits table value is independently proven input
precision, not metadata parity. Digest computation excluded from timing.
Process peak RSS is measured after decode before digest, and includes
resident input/output/runtime/decoder storage, not isolated algorithm
scratch or a hard RSS cap. All 96/96 process calls exact (84 measured,
12 warm; full warm observations retained but excluded from summary).
No D500 timing: the physical correctness proof exists, but this timing
cohort intentionally did not reacquire or measure its file after reset.

| Native physical mode | LamaRaw unlimited ms | LamaRaw 256MiB ms | LibRaw 0.22.3 full / unpack-only ms | LibRaw 0.23 full / unpack-only ms | Peak RSS KiB LamaRaw unlimited / finite / LibRaw0223 / LibRaw023 |
| --- | ---: | ---: | --- | --- | --- |
| D2H direct recorded curve 2496x1648 | 15.106 | 14.382 | 52.945 / 52.675 | 51.456 / 51.213 | 15992 / 16008 / 16036 / 16044 |
| Nikon 1 J2 interpolated 3904x2606 | 40.113 | 40.223 | 135.019 / 134.677 | 137.084 / 136.794 | 32904 / 32904 / 32860 / 33012 |
| D3 identity 4288x2844 | 50.491 | 42.702 | 157.246 / 156.960 | 158.490 / 158.222 | 39140 / 39168 / 39116 / 39232 |

Ratios of faster pinned reference full-stage median to LamaRaw unlimited
median are 3.41x, 3.37x and 3.11x respectively; finite medians 3.58x,
3.36x and 3.68x. The unlock versus finite variation is not a demonstrated
code improvement. Even fastest-reference unpack-only medians exceed
both LamaRaw full-stage medians for each file. Seven paired ratios for
each candidate/reference comparison have medians 3.195–3.750x, minimum
individual observed paired ratio 2.308x; full ranges and paired RSS
differences retained. Process RSS medians essentially equal across
engines on these files; no material memory reduction claim. This is
three measured physical modes on one cloud CPU, not a general release
speed claim, multi-thread scaling result, target-machine CI threshold
or comparison with unlike outputs.

The separate Rawler dithered native output differs from the deterministic
curve/identity stage even for lossless-labelled files. No Rawler or
RawSpeed performance comparison is reported here because no matching
output-stage timing with those engines was established. The pre-existing
disputed normal consensus rows stay disputed. This does not change camera
coverage or calibration evidence.

## Reproduce

Build only these benchmark consumers against the exact named release and
pinned references; do not commit the CC0 files or decoded pixels:

- [LamaRaw consumer](../bench/nef-native-perf/nikon_native_stage_perf_lama.cpp)
- [LibRaw consumer](../bench/nef-native-perf/nikon_native_stage_perf_libraw.cpp)
- [Common streaming full native digest](../bench/nef-native-perf/native_digest.hpp)

Compile C++17 -O3 -Wall -Wextra with public header include, candidate
shared library and -lcrypto; reference consumers with pinned static
LibRaw, -lz -lpthread -lm -lcrypto. Candidate arguments:
input path, native width, native height, bits, FNV hex, full native
SHA256 hex, memory budget bytes (0 unlimited or 268435456 finite).
Reference arguments same excluding budget. Verify input manifest
size and SHA, expected exact native FNV and SHA from joint proof TSV.
Use taskset -c 0 on an allowed CPU and BLOOD_THREADS=1, same affinity
and builds, rotate/reverse all fresh process group orders as in raw TSV.
Any failure, mismatch, guard or trap excludes timing and must be diagnosed.

- [96 raw rows including group-zero warmup](../bench/evidence/nikon-compressed-native-perf-linux-2027-01-01.tsv)
- [12 seven-run summary medians/ranges](../bench/evidence/nikon-compressed-native-perf-summary-linux-2027-01-01.tsv)
- [12 paired ratios and RSS differences](../bench/evidence/nikon-compressed-native-perf-pairs-linux-2027-01-01.tsv)
