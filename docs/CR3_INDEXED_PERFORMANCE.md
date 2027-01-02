# CR3 indexed native-plane paired measurements

Tested combined public source `426e33fbc8ce325af6e8c3566c70100ecf64640a`,
Blood 0.0.28 `#de7e0ab5`, generic Linux x64 release cdylib; 47 required
symbols verified. Reference static builds: LibRaw 0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` and 0.23.0-Snapshot202611
`42f89c165763272a5482a254c446337f8048e0df`, GCC 14.2.0,
`-O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB`, no OpenMP. Archive SHA-256 values
`3b7db6368c1147441a66a45e912c7d68350623a5408be9f86c8762c6aeca88ef` and
`5012b3bf43997c333795ee6a32da0f74db72c79f22da80ec5c435ef6f0241b82`.

Three exact public CC0 inputs, two native planes each. The two cropped
dual files and historical uncropped EOS R control are the physical stage
proofs in [the indexed geometry report](CANON_CR3_BATCH_F_PHYSICAL.md).
Input file read into a resident byte buffer is outside timing. The
LamaRaw interval covers indexed geometry query, output allocation, and
selected native decode into caller storage; LibRaw covers `open_buffer`
and selected `unpack`, including its own allocation. Context/object
construction, full FNV verification and disposal are outside timing.
Process peak RSS includes input, library allocations and output, not just
algorithm scratch. Seven measured fresh processes per file/index/engine
plus one warm run, rotating/reversing sequential engine order, one allowed
logical CPU (pool follows affinity), no competing heavy benchmark work.
No demosaicing or image rendering. All 126 recorded full output FNVs,
geometry and actual raw_count=2 matched the previously established
byte-exact native plane references. Timing is in milliseconds and Linux
peak RSS in KiB.

| Physical mode / selected index | LamaRaw median ms | LibRaw 0.22.3 median ms | LibRaw 0.23 snapshot median ms | LamaRaw median peak RSS KiB | LibRaw 0.22.3 median peak RSS KiB | LibRaw 0.23 median peak RSS KiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R5 cropped dual / primary | 287.69 | 177.65 | 158.36 | 51344 | 55992 | 55992 |
| R5 cropped dual / secondary | 263.20 | 154.63 | 159.35 | 51280 | 56032 | 55976 |
| R6 II cropped dual / primary | 144.54 | 104.13 | 101.31 | 35536 | 39644 | 39640 |
| R6 II cropped dual / secondary | 132.35 | 95.17 | 102.68 | 35556 | 39636 | 39656 |
| EOS R uncropped control / primary | 377.98 | 260.55 | 271.92 | 92496 | 99228 | 99212 |
| EOS R uncropped control / secondary | 354.03 | 279.70 | 288.26 | 92496 | 99240 | 99240 |

Against the fastest median reference per selected index, LamaRaw needs
1.27–1.82× the time (slower) and 6.8–10.4% less median peak process RSS.
The measured ranges and all individual observations are retained, including
large elapsed outliers in some modes. This is not a stable CI threshold,
not a before/after primary-path performance regression gate, and not a
cross-platform or multithreaded speed win. The prior cropped indexed path
was unavailable, so no valid prior indexed timing exists for those modes.
The next engineering measurement should separate ordinary versus indexed
primary overhead and actual pool-width scaling before optimizing common
CRX entropy/wavelet work.

Reproduce the two harnesses with the exact source/library builds above:

```sh
export BLOOD_CPU=generic
sh scripts/build_lib.sh
cc -O3 -std=c11 -I include bench/canon_cr3_index_bench.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw \
  -Wl,-rpath,"$PWD/build" -o build/cr3-index-bench-lama
c++ -O3 -std=c++17 -I "$LR" bench/canon_cr3_index_bench.cpp \
  "$LR/lib/libraw.a" -lz -lm -pthread -o build/cr3-index-bench-ref
BLOOD_THREADS=1 taskset -c 0 build/cr3-index-bench-lama public.CR3 1
BLOOD_THREADS=1 taskset -c 0 build/cr3-index-bench-ref public.CR3 1
```

Compare every output FNV and native shape against the physical proof before
accepting elapsed figures. No photograph payload is committed.

- [All 126 individual measurements](../bench/evidence/canon-cr3-indexed-joint-426-benchmark-linux-2027-01-01.tsv)
- [18 seven-run summaries](../bench/evidence/canon-cr3-indexed-joint-426-benchmark-summary.tsv)

## Ordinary versus indexed path and actual runtime pool scaling

A separate diagnostic used the same exact combined code and generic
release library, three physical fixtures, and each of ordinary borrowed
primary, explicitly indexed primary, and explicitly indexed secondary.
`BLOOD_THREADS=1,2,4,8` was set explicitly (the pinned C ABI uses a
process-wide runtime pool, not only the context constructor argument).
All processes shared the same eight-CPU affinity mask in this experiment,
with five measured fresh processes plus one warm run per file/path/width;
order was rotated/reversed and other heavy compute stayed quiet.
This differs from the earlier single-CPU paired-reference timing.

Input read is outside timing. The harness separately measures shape query,
output allocation and decode call wall time; it also measures process CPU
time during the decode call and Linux OS task count before/after decoding.
Full native FNV, geometry, and output tail guard were checked after every
call. All 180 measured observations and 36 warm calls matched the prior
physical full-mosaic proof. The observed OS thread count includes the
caller/runtime, not a claim that every OS task executes an independent
useful plane simultaneously; CPU/wall ratio is the observed effective
parallel CPU-time usage. Peak RSS remains whole-process KiB.

| Physical mode / path | 1 worker setting median decode ms | 2 | 4 | 8 | CPU/wall at 8 |
| --- | ---: | ---: | ---: | ---: | ---: |
| R5 cropped dual ordinary primary | 263.55 | 152.88 | 99.64 | 84.08 | 3.71 |
| R5 cropped dual indexed primary | 261.75 | 148.18 | 86.63 | 84.86 | 3.73 |
| R5 cropped dual indexed secondary | 242.22 | 150.31 | 85.44 | 79.12 | 3.83 |
| R6 II cropped dual ordinary primary | 129.47 | 75.87 | 46.84 | 45.29 | 3.46 |
| R6 II cropped dual indexed primary | 133.92 | 72.98 | 45.69 | 45.91 | 3.53 |
| R6 II cropped dual indexed secondary | 131.10 | 82.65 | 48.66 | 45.63 | 3.82 |
| EOS R uncropped ordinary primary | 354.16 | 177.95 | 105.47 | 55.51 | 7.59 |
| EOS R uncropped indexed primary | 319.10 | 170.92 | 102.85 | 55.83 | 7.56 |
| EOS R uncropped indexed secondary | 376.67 | 169.79 | 106.30 | 60.78 | 7.29 |

Shape medians were approximately 0.020–0.072 ms across the experiment.
The ordinary and indexed primary decode times are broadly comparable
under the sampled conditions, and shape-query work is negligible relative
to the full decode. This localizes the one-thread relative lag to the
common native decode path rather than demonstrating a large indexed API
overhead. It does **not** isolate an individual entropy/wavelet function
or establish a candidate optimization. No function-level sampling result
is claimed.

The actual container CMP1 dimensions show one tile for the cropped R5 and
R6 II planes, and two horizontal tiles for the uncropped EOS R control.
The common CRX implementation schedules four independent plane units per
tile. Observed CPU/wall approaches two at pool setting 2 and roughly
3.5–4 at setting 4. The one-tile inputs plateau around four useful tasks:
at setting 8, CPU/wall remains roughly 3.5–3.8, with OS task count 5–6
after decode. The two-tile control continues scaling to setting 8, CPU/wall
7.29–7.59 and 9 OS tasks after decode. Process task counts before decode
were one in all observations. These observations explain the useful
parallelism limit more directly than the requested setting alone.

No new speed claim versus a threaded reference follows: this was a
LamaRaw-only path/pool diagnostic. It does not replace the earlier paired
negative one-CPU result, or form a stable CI timing threshold. The next
optimization should target measured common CRX work and be accepted only
with new paired timing and exact ordinary/indexed output regressions.

```sh
cc -O3 -std=c11 -I include bench/canon_cr3_path_profile.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw \
  -Wl,-rpath,"$PWD/build" -o build/cr3-path-profile
BLOOD_THREADS=4 taskset -c 0-7 build/cr3-path-profile public.CR3 indexed-primary 4
```

- [All 180 individual path/pool observations](../bench/evidence/canon-cr3-path-profile-426-linux-2027-01-01.tsv)
- [36 five-run path/pool summaries](../bench/evidence/canon-cr3-path-profile-426-summary.tsv)
