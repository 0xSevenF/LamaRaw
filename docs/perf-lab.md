# LamaRaw speed lab

Systematic measurements of decode primitives for large RAW files. All payloads
are generated in the VM. No camera samples or photos were downloaded.

## Machine and method

| Item | Value |
| --- | --- |
| Lab box | 4 vCPU Linux server CPU (KVM), 1 thread/core, AVX2/AVX-512, 15 GiB RAM |
| Owner target | 8-core desktop CPU, 8C/16T, Windows 11 |
| Compiler | Blood 0.0.28, `blood build --release --opt 3`, default x86-64-v3 |
| Timing | median of 7, warm allocator, `std.perf.now_ns()` |
| Reproduce | `blood build lamaraw_lab.main -o lamaraw-lab --release --opt 3 && ./lamaraw-lab` |

The lab box is **not** the 8-core desktop CPU. Ratios travel better than absolute times.
Final format-decoder numbers still have to be taken on the owner's PC.

Headline competitor times to beat on that PC (decode only, median ms): GFX100
compressed RAF 197.8, 5DS CR2 213.7, 5DS R CR2 248.6, pixel-shift DNG 1515,
D7100 NEF 50.7, CR3 52–65. See `bench/BASELINE.md`.

## 0. Output allocation (first scenario)

Blood 0.0.28 has no uninitialized length-n `Vec<u16>`. A buffer that can be
index-written must come from `Vec.filled` or `Vec.from_fn`. `Vec.with_capacity`
returns length 0. There is no `set_len`, no typed reinterpret of `Vec<u8>` as
`[u16]`, and anonymous `mmap` is not a public std API (`std.rt.MAP_ANON` is
runtime-private). A decoder package without `ffi` cannot call `calloc` or
`VirtualAlloc`.

### Linux lab box, Blood APIs (median µs)

| samples | MiB | `Vec.filled<u16>` | `Vec.zeroed_u8(2n)` | `with_capacity` | filled + serial touch | filled + parallel touch (4 thr) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 19,152,896 | 36 | 8 | 3 | 6 | 16,424 | 5,779 |
| 52,664,320 | 100 | 9 | 2 | 5 | 47,370 | 15,476 |
| 103,370,000 | 197 | 8 | 2 | 5 | 94,195 | 30,347 |

On this Linux kernel the `filled` call itself is a few microseconds: the
allocator hands back lazy pages. The cost shows up on first write. Parallel
first-touch is about **2.8–3.1×** faster than serial first-touch.

C `mmap(MAP_ANONYMOUS)` first-touch matches that curve (36 MiB serial 17.7 ms,
4-thread 8.2 ms). Recycled glibc `malloc`/`calloc` pages often skip the fault
on later iterations, which is why a bench that frees and reallocates can report
a 0 µs touch.

Peak RSS of the whole lab process: **203 MiB**.

### Windows (owner PC, already recorded)

`docs/blood-issues.md`: `Vec.filled<u16>` / `Vec.zeroed_u8` do a single-threaded
malloc+memset, 4.72 ms on 38 MB up to 13.82 ms on 105 MB. That is 30–35% of
DNG decode time. Windows `calloc` is not the Linux lazy-zero path.

### Windows-applicable solution

1. Allocate with `VirtualAlloc(MEM_RESERVE|MEM_COMMIT)` (or a Blood std
   `Vec.zeroed` that uses it). Committed pages are demand-zero; the kernel
   does not memset the whole buffer on the allocating thread.
2. Let each decode worker write its own band (`par_for_chunks_mut`). First
   touch then happens on several cores, the same pattern measured above.
3. Keep the public output as `Vec<u16>`. Until Blood can wrap a
   `VirtualAlloc` region as a `Vec`, the decoder cannot switch without either
   an FFI package that copies (which throws the win away) or a stdlib change.

`calloc` on Windows typically `HeapAlloc` + zero, so it does **not** give
lazy pages. Prefer `VirtualAlloc` for buffers ≥ 1 MiB.

### Decoder patch in this branch

`lamaraw.perf.alloc.output_u16` is the single allocation site.
`src/decoder/dng.blood` and `TileDecoder.decode_general` now call it. On Linux
this is already the fast path. On Windows it still goes through
`Vec.filled` until the stdlib or an FFI-backed `Vec` exists. Parallel DNG
tile decode already first-touches bands on worker threads, so once the
allocator stops the serial memset, the Windows tax collapses to the parallel
page-fault cost.

Do **not** replace `filled` with `with_capacity` + serial `push`: that was
21–120 ms on the same sizes, worse than first-touch.

## 1. Bit readers

8 million 12-bit fields, median µs:

| reader | µs | vs 32-bit byte refill |
| --- | ---: | ---: |
| MSB 32-bit, byte refill | 16,005 | 1.00× |
| MSB 64-bit, byte refill | 10,432 | 1.53× |
| MSB 64-bit, 8-byte load refill | 9,441 | 1.70× |
| LSB 64-bit, 8-byte load refill | 5,723 | 2.80× |
| MSB 64-bit, always refill | 22,041 | 0.73× |

JPEG stuffed vs unstuffed, 4 million 8-bit reads of an LJ-like payload:

| reader | µs |
| --- | ---: |
| unstuffed 64-bit word | 3,035 |
| JPEG stuffed 64-bit + SWAR 0xFF check | 4,051 |

**Adopt:** 64-bit accumulator, conditional 8-byte refill, pad the input by 8
bytes, keep peek/consume branchless. Do not refill on every field. JPEG
stuffing costs about 33% on this payload; keep the SWAR fast path and a cold
byte-wise slow path (already in `src/decoder/bits.blood`).

LSB is faster here because the lab generator writes MSB packed fields and the
LSB reader still uses the same word refill; use LSB only for formats that
actually store bits LSB-first (RW2, some Sony).

## 2. Huffman LUTs and fused LJ92 predictor

4 million LJ92-like differences, median µs:

| LUT bits | table bytes | diffs only | fused pred-1 |
| ---: | ---: | ---: | ---: |
| 8 | 1 KiB | 18,399 | 17,002 |
| 11 | 8 KiB | 18,015 | 16,779 |
| 12 | 16 KiB | 18,152 | 16,832 |
| 16 | 256 KiB | 22,525 | 20,789 |

11- and 12-bit combined tables fit in L1 and win. A 16-bit single-level table
is 256 KiB and misses L1 (32 KiB L1D on the 8-core desktop CPU; 48 KiB on this server CPU).
Fusing the left predictor is slightly faster than decoding differences and
predicting later, because it removes a second pass over the samples.

**Adopt:** 11-bit combined LUT as in RawSpeed (`LookupDepth = 11`) and the
current LamaRaw decoder. Pack entries so a negative difference cannot set
the slow-path flag (`(diff << 6) | (consumed << 1) | 1`).

## 3. Speculative parallel Huffman

RAWmakase (`codec/speculative.rs`, MIT) splits a serial prefix-code stream,
decodes each chunk from a guessed bit offset, then stitches by finding a
resync point. This lab ports that idea for one table, unstuffed bits, and a
known symbol count. Unit tests check bit-exact equality against serial
decode, including predictor reconstruction.

2 million symbols, 4 threads, median µs:

| path | µs |
| --- | ---: |
| serial | 18,840 |
| speculative + Mutex publish + stitch | 23,523 |

On this 4-core box the speculative path is **slower**. Causes: each chunk
over-decodes, the stitcher walks serial symbols until a meeting point, and
`Mutex<Vec<ChunkSpec>>` is required because Blood workers cannot write a
shared `Vec` of structs. RAWmakase uses the same algorithm on large Nikon /
Pentax / single-slice LJ streams where the serial Huffman loop is the
bottleneck and there are more cores.

**Recommendation:** keep serial Huffman inside a strip/tile/slice. Use
speculation only for large single-slice CR2, NEF and PEF after a 8-core desktop CPU
measurement, and only with a fallback to serial when stitch fails. Do not
turn it on for tiled DNG or sliced CR3.

## 4. Strip / chunk scheduling

64 independent LJ strips × 262,144 samples:

| threads | serial µs | parallel µs | speedup |
| ---: | ---: | ---: | ---: |
| 1 | 89,074 | 90,349 | 0.99× |
| 2 | 89,768 | 48,590 | 1.85× |
| 4 | 89,871 | 23,877 | 3.76× |

12-bit unpack of 24 million samples, parallel chunk size in samples:

| chunk | µs |
| ---: | ---: |
| 64 | 42,545 |
| 1,024 | 18,173 |
| 16,384 | 8,603 |
| 262,144 | 8,149 |
| 1,048,576 | 8,089 |

**Adopt:** `par_for_chunks_mut`, one job per independent strip/tile/slice,
chunk ≥ 16K samples. Tiny chunks lose to scheduling. Work-stealing
(`par_for_chunks_mut` already steals) matters when strip sizes vary
(GFX RAF, DNG tiles). Static split is enough for equal RW2 0x4000-byte
chunks.

This box has 4 cores, so 16-thread scaling was not measured here. On the
8-core desktop CPU, 16 threads want at least 32–64 chunks.

## 5. Memory: read vs mmap, intermediates, RSS

40 MB synthetic file, open + scan every 4096th byte, median µs:

| path | µs |
| --- | ---: |
| `Fs.read` + scan | 26,218 |
| `mmap_ro_os` + scan + close | 21 |

mmap wins by three orders of magnitude on open+scan because `read` copies
the file. Decode from the mapped view; do not build a second full-image
intermediate. LJ `decode_general` still allocates a tile buffer; the DNG
path already writes tiles straight into the output.

Huge pages: this VM has `HugePages_Total = 0` and THP `madvise`. No
measurable Blood API for large pages in 0.0.28. On the 8-core desktop CPU, THP or
`VirtualAlloc` large pages are worth a follow-up once allocation is lazy.

## 6. Packed unpack

24 million samples, median µs:

| kernel | µs |
| --- | ---: |
| 12-bit byte loop, no pre-slice | 33,868 |
| 12-bit pre-sliced | 24,990 |
| 10-bit pre-sliced | 27,302 |
| 14-bit pre-sliced | 33,115 |
| 12-bit parallel, 4 threads | 8,290 |

Pre-slicing is required for LLVM to vectorize. Parallel 12-bit unpack is
about 3.0× the serial sliced kernel on 4 cores. Production
`src/decoder/uncompressed.blood` still uses a bit-accumulator byte loop; that
is the next unpack win for DNG/NEF/ARW uncompressed.

## 7. Competitor hot loops

Sources read from shallow clones of RawSpeed, LibRaw, dnglab/rawler and
RAWmakase. rawler was used as a reference only; no rawler code was copied.

| Library | Bit reader | Huffman | Parallelism | Allocation | Notes for LamaRaw |
| --- | --- | --- | --- | --- | --- |
| RawSpeed (LGPL-2.1) | `BitStreamerMSB` / JPEG, 32-bit fill (`MaxProcessBytes = 4`) | `PrefixCodeLUTDecoder`, 11-bit LUT, fused LJ diff | OpenMP over DNG tiles, Fuji strips, Panasonic chunks, CR2 slices | `vector::resize` (uninitialized) | Beat the 32-bit fill with a 64-bit Blood reader. Match the 11-bit fused LUT. CR2 is sliced, so independent slices beat speculation when the file has them. |
| LibRaw (LGPL-2.1/CDDL) | `getbithuff`, byte-at-a-time `fgetc` | `ljpeg_diff` tree/`huff` table | OpenMP only on some unpackers (Fuji, CRX); CR2/NEF LJ mostly serial | `calloc` row buffers | Easy to beat on large serial LJ. Do not copy the `fgetc` reader. |
| rawler (LGPL-2.1, reference only) | `pumps.rs` BitPump | 13-bit decode cache + 16-bit table | tiles | Rust `vec!` | 13-bit cache is an idea to measure later; do not copy the code. |
| RAWmakase (MIT) | 64-bit `Msb` pump | 16-bit table `(len, symbol)` | rayon; **speculative** decode of serial streams | Rust `vec!` | Adopt speculation only where strips do not exist. Their 16-bit table lost to 11-bit in this lab. Keep the MIT notice if any of `speculative.rs` is adapted. |

LamaRaw already beats several of these on tiled DNG (see `bench/BASELINE.md`).
The remaining large-file gaps are serial bitstreams (5DS CR2, D7100 NEF) and
Windows output allocation.

## Recommendations by format

| Format | Hot path | Do this |
| --- | --- | --- |
| DNG tiled LJ | independent tiles | Keep tile-parallel pred-1 kernels. mmap the file. `output_u16`. 11-bit fused LUT. Windows: lazy alloc. |
| DNG pixel-shift | tens of thousands of small tiles, 3 cpp | Same, plus enough chunks for 16 threads. Avoid a full-image intermediate. Peak RSS is the 3-cpp u16 frame. |
| CR2 | LJ slices; some bodies are one slice | Parallelize Canon slices first (RawSpeed does this). Speculate only for a true single slice, with serial fallback. JPEG stuffed 64-bit reader. |
| CR3 | CRX slices / wavelet | Slice-parallel; not an LJ Huffman problem. Allocation still matters on the large output. |
| NEF | often one Huffman/LJ stream | Serial 11-bit Huffman today. Speculation is the candidate speedup after a 8-core desktop CPU run. Uncompressed NEF: sliced 12/14-bit unpack. |
| ARW | uncompressed 16-bit or ARW2 packed | mmap + vectorized 16-bit swap / ARW2 unpack. Parallel bands. |
| RAF | independent compressed strips (GFX) | Strip-parallel Fuji decode, chunk = one strip. This is the path to beat 197.8 ms. |
| PEF | Pentax Huffman, often one stream | Same as NEF: serial Huffman, speculation candidate. |
| RW2 | independent 0x4000-byte chunks | Already parallel on `fmt/rw2`. Keep one job per chunk; `@inline(always)` on the bit extractor paid off there. |

## Biggest wins for large files

1. **Windows output allocation.** On the owner PC this is 5–14 ms of serial
   memset before any decode. Linux already returns lazy pages in ~10 µs.
   The Windows fix is `VirtualAlloc` + parallel first-touch, not `calloc`.
2. **Independent units in parallel.** 64 LJ strips: 3.76× on 4 cores. GFX
   RAF and tiled DNG scale with strip/tile count. Chunk size ≥ 16K samples.
3. **mmap instead of `Fs.read`.** 40 MB open+scan: 26 ms vs 0.02 ms.
4. **64-bit bit reader.** 1.7× vs a 32-bit byte-refill reader on 8M fields.
5. **11-bit fused Huffman LUT.** 16-bit tables lose ~25% to L1 misses.
6. **Sliced unpack.** Pre-slice, then parallelize. Production uncompressed
   decode still uses the slow bit loop.

Speculative parallel Huffman is implemented and bit-exact in the lab, and it
is **not** a win on this 4-core box. Re-measure on the 8-core desktop CPU before using it
in CR2/NEF/PEF.

## Blood 0.0.28 limitations found in this lab

- No uninitialized length-n `Vec<T>`. `with_capacity` leaves length 0.
- `Vec.filled` / `Vec.zeroed_u8` zero eagerly on Windows and lazily on this
  Linux kernel.
- No public anonymous mmap or large-page API.
- Decoder packages cannot hold `std.Unsafe` or call libc without `ffi`.
- Workers cannot publish a `Vec` of structs without `Mutex`.
- `blood bench` functions cannot `needs { Tasks }`, so parallel timings live
  in `bench/lab/main.blood`.
- `load_u64_be` needs 8 readable bytes; 14-bit unpack cannot use it on a
  7-byte group without padding.
- Combined Huffman LUT entries must not store a signed difference in the
  high bits of an `i32` that is also used as a flag field.

## Files

| Path | Role |
| --- | --- |
| `src/decoder/perf_alloc.blood` | output allocation and first-touch helpers |
| `src/decoder/perf_bits.blood` | 32/64-bit MSB/LSB and JPEG readers |
| `src/decoder/perf_huff.blood` | combined Huffman LUTs and fused pred-1 |
| `src/decoder/perf_unpack.blood` | 10/12/14-bit unpack |
| `src/decoder/perf_synth.blood` | synthetic packed and LJ payloads |
| `src/decoder/perf_par.blood` | speculative Huffman and strip decode |
| `bench/lab/main.blood` | benchmark runner |
| `docs/blood-issues.md` | Windows allocation issue plus Linux notes |
