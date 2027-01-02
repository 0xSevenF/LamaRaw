# Six additional native reduced CR2 timing controls

Same-stage full native packed Y/chroma output; no RGB conversion or
rendered color4_image comparison. Physical sample input SHA was checked
before each group. Joint candidate runtime source
`426e33fbc8ce325af6e8c3566c70100ecf64640a`, release shared library SHA-256
`ae8f81a006ca35f531b8a5b6a228883a9cdbdf4b5cccc4a0e28121a0f7c25f7d`.
Ordinary baseline runtime `d9fd44cba279a64be294392ef3bb6a1ec564149b`,
release shared library SHA-256
`74e494cafb4a55c685163325397eddc1dd2933e7005ec43d7202a733200cc967`.
Linux x86_64 cloud, Blood 0.0.28, Clang/Lld 19.1.7,
BLOOD_CPU=native, BLOOD_THREADS=8. Timing consumers GCC14.2 -O3.
Other heavy workloads were paused with all active workers coordinated.

The explicit Lamaraw native API is internally serial for these reduced
scans; it is measured in the normal unlimited context and a 256 MiB
finite context with threads=1. LibRaw pinned 0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` uses NO_INTERPOLATE,
release -O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB, RawSpeed disabled.
Input and packed output buffers are resident/preallocated. LamaRaw timing
includes borrowed validation and decode; LibRaw includes open_buffer,
native unpack and actual repacking into the identical row-major native
groups, with unpack-only timing separately captured. All reference
storage dimensions equal the native raster; LibRaw effective margins
are not silently applied (6D II and 80D). No forced width normalization was
needed on these six files.

Three fresh process groups per case, each rotating the order of unlimited,
finite and reference. Each process performs one warmup plus seven measured
calls and checks exact whole native FNV after each call, excluded from
timing. All 54 measured-process reduced results and 24 ordinary-control
results completed with exact FNV (624 full-output FNV checks including
warmups). Timing medians are medians of three process medians.
Process peak RSS from getrusage includes all resident allocations,
not isolated decoder scratch. The complete rows and ranges are in the
[raw TSV](../bench/evidence/cr2-reduced-expansion-perf-linux-2027-01-01.tsv)
and [summary TSV](../bench/evidence/cr2-reduced-expansion-perf-summary-linux-2027-01-01.tsv).

| Native file | LamaRaw unlimited ms | Finite ms | LibRaw same-stage ms | LibRaw unpack-only ms | Same-stage ratio unlimited/finite | Peak RSS KiB unlimited/finite/LibRaw |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| EOS 40D sRAW | 44.69 | 50.05 | 71.09 | 69.72 | 1.59x / 1.42x | 18,980 / 18,856 / 38,888 |
| EOS 5D III sRAW | 102.18 | 95.45 | 174.87 | 170.81 | 1.71x / 1.83x | 36,956 / 37,004 / 80,356 |
| EOS 6D II mRAW | 228.89 | 207.94 | 408.73 | 387.46 | 1.79x / 1.97x | 74,608 / 74,728 / 189,156 |
| EOS 80D mRAW | 192.33 | 199.34 | 365.83 | 348.33 | 1.90x / 1.84x | 72,616 / 72,692 / 179,732 |
| EOS 5DS mRAW | 410.22 | 399.97 | 773.56 | 738.39 | 1.89x / 1.93x | 127,528 / 127,604 / 346,232 |
| EOS 7D mRAW | 150.59 | 148.40 | 279.51 | 262.54 | 1.86x / 1.88x | 48,936 / 48,936 / 127,760 |

For these six full native stages, the observed unlimited process peak RSS
median is approximately 51–63% below this reference's expanded intermediate
storage. Both context variants are faster than the reference unpack-only
median for all six. Cloud medians vary; e.g. 5DS unlimited process
medians span 379.76–533.82 ms. The finite/unlimited differences do not
demonstrate a reliable speed optimization.

## Ordinary native CR2 controls

The same borrowed ordinary mosaic API (group-height argument zero) was
timed on two physical inputs already independently exact: EOS T1i
4832x3204, FNV 74e653f0acd1e3e8 and EOS-1D Mark IV 5120x3318,
FNV da978f13a35b978f. Three fresh four-process groups alternating
baseline/candidate and unlimited/finite, seven warm runs each.

| File | d9fd baseline unlimited / finite ms | 426e candidate unlimited / finite ms |
| --- | --- | --- |
| EOS T1i | 48.41 / 103.48 | 52.63 / 102.99 |
| EOS-1D Mark IV | 49.27 / 121.61 | 56.07 / 125.57 |

Unlimited median drift is +8.7% / +13.8%, while finite is -0.5% /
+3.3%. Process ranges overlap substantially and paired contrasts vary
in sign/magnitude, so **do not conclude no regression** or claim a
stable regression from this cloud sample. A stable target-machine
paired gate remains required. Preserve all timing rows including drift.

Reproduce from the two test consumers
[LamaRaw](../bench/baselines/cr2-reduced-native/lamaraw_expansion_perf.cpp)
and [LibRaw](../bench/baselines/cr2-reduced-native/libraw_expansion_perf.cpp).
Compile against the pinned shared library/manual header and reference static
archive with -lz -pthread -lm. Verify exact input SHA and size using the
physical proof TSV. LamaRaw accepts input, native width, native height,
group height 1/2 (0 ordinary mosaic), expected FNV hex, 7, and max_memory
bytes (0 unlimited, 268435456 finite; use the baseline/candidate library
link path for ordinary). LibRaw takes the first six arguments only.
Rotate process order as in the raw TSV, keep other CPU work paused and
verify every run. No raw images or reference pixel dumps are included.

Only the six selected physical native modes and two ordinary controls
were timed here. This does not imply speed parity against RawSpeed, other
decoder stages, other formats, every reduced mode, device runtime or
linear thread scaling. The other ten expansion inputs were proven
correctness-only at this point.
