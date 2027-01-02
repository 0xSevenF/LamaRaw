# Recent CR3 native stage single-CPU paired measurements

Final joint tested release source
`23d8767881de982721f42f0f27e0c57eb41e75b5`, immutable copied release
shared library SHA-256
`bc6e507b1b937f7ecf9e4607d57c74870816b5adbdfd38046e7a1914c11fc5e3`.
Linux x86_64, Blood 0.0.28, Clang/Lld 19.1.7. The benchmark consumer
GCC14.2 -O3, executable SHA-256
`fa574a76e6b025907d184f9a6995e8ea34ec3684159aed520946f13687e16a16`.
Pinned live single-thread reference binaries previously built against
LibRaw 0.22.3 `cf02d66eb5c19d4e46df7aee0582e47a4918509a` and official
0.23 snapshot `42f89c165763272a5482a254c446337f8048e0df`, GCC14.2,
-O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB, no OpenMP. Reference consumer hashes
`20b69a15669931a147eef567f9fb65dc7eef2c500a7c9b5cd4d4e58b8653579b`
and `35fa53f3aed6fe4bc18224c6f04a169683a58615e1289f93fa48853a2872cf30`.
The native RawSpeed manifest reference fails these CR3 inputs, so there
is no directly comparable RawSpeed timing here.

Six SHA-pinned public CC0 files already physically proved exact against
both full native reference arrays. Three ordinary CRAW cropped inputs,
two CRAW dual inputs, and one RAW dual control. Input SHA and size
checked before each group. The LamaRaw interval covers ordinary or
indexed geometry query, native caller-output allocation and decode,
and the LibRaw interval covers open_buffer and selected unpack,
including internal allocation. Input file I/O, context construction,
full output FNV, and cleanup are excluded from both timing intervals.
Every run pins to the same allowed logical CPU 0 using taskset,
BLOOD_THREADS=1; native caller context threads=1. No concurrent heavy
CPU work in the exclusive measurement slot. One fresh-process warm-up
group then seven fresh-process measured groups per file, rotated/reversed
path/engine order. All 264 observed geometry/count/full native FNV
checks (231 measured + 33 warm) matched the prior exact native stage
references; LamaRaw trailing output guard was checked each run.
RSS is whole process peak getrusage, not isolated decoder scratch.

| Physical mode and path | LamaRaw median ms | LibRaw 0.22.3 ms | LibRaw 0.23 ms | LamaRaw / 0.22.3 / 0.23 median peak RSS KiB |
| --- | ---: | ---: | ---: | --- |
| EOS-R6-CRAW-crop indexed primary | 141.37 | 90.16 | 84.75 | 24876 / 29368 / 29284 |
| EOS-R6-CRAW-crop ordinary primary | 123.49 | 90.16 | 84.75 | 24932 / 29368 / 29284 |
| EOS-R5-CRAW-crop indexed primary | 278.22 | 182.11 | 180.75 | 46636 / 51584 / 51712 |
| EOS-R5-CRAW-crop ordinary primary | 276.42 | 182.11 | 180.75 | 46548 / 51584 / 51712 |
| EOS-R3-CRAW-crop indexed primary | 124.74 | 91.09 | 92.15 | 32408 / 37028 / 37052 |
| EOS-R3-CRAW-crop ordinary primary | 128.67 | 91.09 | 92.15 | 32484 / 37028 / 37052 |
| EOS-R5-C-CRAW-dual indexed secondary | 608.42 | 378.26 | 383.14 | 124076 / 130456 / 130320 |
| EOS-R5-C-CRAW-dual indexed primary | 598.71 | 383.47 | 380.50 | 124076 / 130396 / 130392 |
| EOS-R5-C-CRAW-dual ordinary primary | 591.72 | 383.47 | 380.50 | 124012 / 130396 / 130392 |
| PowerShot-V1-CRAW-dual indexed secondary | 324.41 | 258.61 | 237.41 | 78636 / 83908 / 83976 |
| PowerShot-V1-CRAW-dual indexed primary | 328.50 | 230.82 | 239.21 | 78612 / 83960 / 83976 |
| PowerShot-V1-CRAW-dual ordinary primary | 314.76 | 230.82 | 239.21 | 78572 / 83960 / 83976 |
| EOS-R7-RAW-dual indexed secondary | 244.49 | 279.42 | 289.51 | 148156 / 149628 / 149628 |
| EOS-R7-RAW-dual indexed primary | 237.63 | 272.12 | 307.03 | 148140 / 149704 / 149732 |
| EOS-R7-RAW-dual ordinary primary | 236.56 | 272.12 | 307.03 | 148080 / 149704 / 149732 |

Against the faster median pinned reference for each native plane, the
five CRAW inputs currently require **1.36–1.67× as much single-CPU wall
time** in LamaRaw, while reducing median process RSS by approximately
5–15%. The R7 full RAW dual control takes about 0.87× the reference
time for all three LamaRaw paths (about 1.15× faster), with around
1% lower process RSS. These are case- and stage-specific results,
not a general engine lead. Ordinary and indexed primary measurements
are broadly comparable except some cloud variation (R6 crop in
particular). Together with the earlier measured negligible shape-query
cost, this points to common CRAW decode work as the performance target,
not a demonstrated large indexed API tax. No function-level profile,
throughput claim, stable target-machine regression threshold, or
multithread-reference speed ratio is established by these results.
The planned reduced second ten timing cases were explicitly deferred
to release the exclusive CPU slot; earlier reduced measurements remain
separate evidence, not remeasured at this final source.

Reproduce with
[`canon_cr3_recent_bench.c`](../bench/canon_cr3_recent_bench.c)
linked to the exact named joint shared library and the two existing
[`canon_cr3_index_bench.cpp`](../bench/canon_cr3_index_bench.cpp)
pinned static reference builds. The LamaRaw consumer takes input,
`o` (ordinary primary) or explicit index, expected FNV hex; the
reference consumer takes input and selected index. Run on the same
allowed single logical CPU with BLOOD_THREADS=1, verify input SHA and
full expected native geometry/FNV/count for every call, and rotate
fresh process group order. Ordinary consumer's image_count output
is zero because it does not query indexed count; independent indexed
consumer reports exact 1/2 and prior physical proof verifies shape.
No photos or decoded arrays are committed.

- [All 264 raw observations, including warm-up group zero](../bench/evidence/canon-cr3-recent-joint-singlecpu-perf-linux-2027-01-01.tsv)
- [All 33 seven-run summaries including ranges](../bench/evidence/canon-cr3-recent-joint-singlecpu-perf-summary-linux-2027-01-01.tsv)
