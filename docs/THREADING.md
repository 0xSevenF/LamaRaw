# Threading and parallel decode

LamaRaw decodes on the caller-provided `std.tasks.Tasks` service. The CLI and tests install `std.tasks.PoolTasks`. Pool width follows the CPUs the process may run on; `BLOOD_THREADS` (`1..=4096`) overrides it.

This document records the concurrency model, the audit of `main` and the in-progress format branches, and the bugs that were fixed.

## Model

- Public decode (`lamaraw.decode_bytes`) needs `std.tasks.Tasks` and holds no global mutable state. Concurrent callers may decode different buffers, or the same immutable bytes, at the same time.
- Parallel work uses `std.tasks.par_for_chunks_mut`. The callback receives a **0-based chunk index** and a disjoint mutable slice. Treating that index as a sample offset is a known pitfall; every kernel in this tree multiplies the index by the chunk size (or uses it as a tile/strip/band number).
- Each worker owns its scratch: LJ92 `TileDecoder` and Huffman LUTs, TIFF LZW/inflate tables, RW2 packet buffers. Shared inputs (`bytes`, offset tables, tone curves) are read-only views.
- Output bands do not overlap. Adjacent bands can share a cache line at the boundary (false sharing) when a row is shorter than a cache line; typical RAW rows are thousands of samples, so the cost is negligible next to decode work.
- `par_for_chunks_mut` joins every worker before returning. A failed band stores an error flag; the decoder then fails and **does not return** the output buffer. Workers that have not yet seen the flag may still finish their own band; they never publish a partial `RawImage`.
- `chunk_len == 0` traps inside `par_for_chunks_mut`. Decode paths must reject zero row stride / zero tile size before entering the pool.

## Thread-count edge cases

Covered by `src/decoder/thread_tests.blood` and `threadcheck`:

| Case | What is tested |
| --- | --- |
| 1 thread | `BLOOD_THREADS=1` |
| 2 threads | `BLOOD_THREADS=2` |
| Odd width | `BLOOD_THREADS=3` and the 1..32 sweep |
| More threads than rows/tiles | 16×16 image with 16 one-row strips, pool of 32 |
| Image smaller than one chunk | 1×1 and 4×2 frames |
| Last partial band | 7×5 with 3 strips; 10×7 tiled 4×4 |
| Concurrent callers | 16 overlapping `decode_bytes` calls |
| Error injection | zero `SamplesPerPixel`, truncated payload, out-of-range strip offset, truncated LJ92, empty input |

Run locally (no sample downloads):

```sh
sh scripts/test_threads.sh
sh scripts/test_races.sh
```

`scripts/test_threads.sh` runs `blood test`, builds `threadcheck`, and repeats the binary for `BLOOD_THREADS=1..32`. `scripts/test_races.sh` runs `blood test --tsan`, then Valgrind helgrind and DRD on `threadcheck`.

## Audit by branch

### `main` (DNG / LJ92 / uncompressed)

Parallel site: `src/decoder/dng.blood` splits the output into bands of `tile_h * row_stride` samples. The callback index `ty` is the tile-row / strip-band number.

| Finding | Status |
| --- | --- |
| `ty` used as band index, not sample offset | Correct |
| Per-worker `TileDecoder` / Huffman LUTs | Correct; no shared mutable scratch |
| Error flag used `Relaxed` stores | Tightened to `Release` store + `Acquire` load after join |
| `SamplesPerPixel == 0` made `band_samples == 0` and trapped | Fixed: reject zero cpp / zero stride before the pool |
| `width * height * cpp` could overflow or allocate unbounded frames | Main now uses `memory.output_bytes` and a 1.6e9 sample cap; this branch also rejects a zero band size |
| LJ92 fast paths returned without failing on a short destination, so a band could stay zero while decode reported success | Fixed: those paths now fail |
| LJ92 general copy skipped short decoded rows | Fixed: fail instead of leaving a partial tile |
| No global mutable state; concurrent `decode_bytes` | Confirmed by the 16-way stress test |

### `fmt/arw`

Parallel sites: `decode_arw2_par`, `decode_uncompressed_par`, `decode_packed12_par`. Each uses `chunk_idx * rows_per_chunk` or `chunk_idx * chunk_samples`. The ARW2 tone-curve LUT is built once and read by every worker.

| Finding | Status |
| --- | --- |
| Chunk index math | Correct on the branch as written |
| Shared LUT | Read-only after `build_arw2_curve` |
| Existing test `multi-chunk parallel decode (>262144 samples)` | Already checks chunk offsets |
| Truncated rows stop early and leave zeros | Pre-existing decode behaviour; header path already rejects a short strip |

No chunk-index bug. Follow-up commit `fdba763` adds a concurrent decode identity test.

### `fmt/rw2`

Parallel site: `decode_blocks` assigns one Panasonic 0x4000-byte chunk per callback. Index `k` selects both the source chunk and the destination slice.

| Finding | Status |
| --- | --- |
| Chunk index math | Correct |
| Per-worker `buf` | Correct |
| Serial fallback when `chunks <= 1` or `n < 4 * cs` | Correct |
| Truth tests need a local GX85 sample | Not run here (samples are never downloaded) |

No threading bug required a code change on `fmt/rw2` (re-checked at `90afb64`).

### `fmt/cr3`

At audit start the branch scattered row pairs with `par_for_chunks_mut` and `base_pair = chunk_idx * chunk_pairs`. At `828b00b` it decodes one tile at a time: `all_n` over the four planes, then a serial scatter into `out`.

| Finding | Status |
| --- | --- |
| Earlier chunk-index scatter | Replaced by serial per-tile scatter |
| Header rejects odd width/height | Correct |
| `all_n` returns `Err` if any plane fails; scatter does not run | Correct; no partial image |
| Plane results indexed by `p_idx` order | Relies on `all_n` preserving index order |

No threading bug required a code change on `fmt/cr3`.

### `cursor/tiff-bigtiff-decoder-594b` (PR #3)

Parallel sites: tiled decode (one full tile per chunk) and strip decode (equal-sized full strips, last short strip serial).

| Finding | Status |
| --- | --- |
| Tile/strip index math | Correct |
| Per-worker LZW / inflate / predictor scratch | Correct |
| Error flag used `Relaxed` | Tightened to `Release`/`Acquire`; the same fix is now on this PR so it can reach `main` |
| Zero strip size could trap `par_for_chunks_mut` | Rejected on this PR |
| `threads <= 1` or a single strip takes the serial path | Correct |

### `cursor/jpeg-decoder-facc` (PR #4)

Parallel sites: restart-interval `par_map` into private packed buffers, then serial scatter; IDCT `par_for_chunks_mut` over 8-row bands; later commits also parallelise upsample (`par_map`) and YCbCr rows (`y` is the row / chunk index). Default `DecodeOptions.threads` is 1; `threads == 0` means pool width.

| Finding | Status |
| --- | --- |
| IDCT callback index `by` is the block-row / chunk index; writes are relative to the band | Correct |
| Colour callback index `y` is the row number; `off = y * width` | Correct |
| Restart workers write private buffers; scatter runs only after the error flag is clear | Correct |
| Error flag used `Relaxed` | Tightened to `Release`/`Acquire` in `bfd5529` |
| IDCT `band == 0` or colour `row == 0` would trap | Guarded in `bfd5529` |
| DNG `SamplesPerPixel == 0` on this branch | Rejected in `bfd5529` |

### `perf/lab` (PR #2)

Parallel sites: `parallel_touch_u16`, `unpack12_parallel`, strip `par_for_chunks_mut`, mutex-backed speculative Huffman decode.

| Finding | Status |
| --- | --- |
| `unpack12_parallel` uses `ci * c * 3` with `ci` as chunk index | Correct |
| Speculative decode publishes through a `Mutex` | Correct |
| `parallel_diffs_mutex` computes `(data.len() - 16) * 8` | Guarded in `fc8aef8` |
| DNG error flag used `Relaxed` | Tightened to `Release`/`Acquire` in `fc8aef8` |

### Branches not present

`fmt/nef`, `fmt/pef`, `fmt/cr2`, `fmt/raf`, and extra `perf/*` branches were not on the remote at audit time.

## Sanitizers

Blood 0.0.28 supports `blood test --tsan` and `blood build --tsan` when Clang compiler-rt (`libclang_rt.tsan`) is installed. The audit run of `blood test --tsan --release` passed all 10 tests, and a TSan `threadcheck` binary printed `ok`.

Valgrind 3.22 helgrind and DRD were run on the release `threadcheck` binary with `BLOOD_THREADS=4`. Both tools reported thousands of conflicts. Two patterns dominate:

1. Blood runtime internals (`std.rt` pool mutex unlock, worker park, telemetry).
2. A worker store in `uncompressed.decode_tile_into` (or LJ92) versus the main thread reading `img.data` after `par_for_chunks_mut` returns, or versus `Vec.filled` / allocator reuse.

Pattern 2 is a missing happens-before annotation: the pool join is invisible to helgrind/DRD. TSan, which understands the same synchronisation, reported no race. Output hashes also match for every `BLOOD_THREADS` value from 1 to 32. Treat TSan as the pass/fail detector; keep helgrind/DRD logs as a secondary record.

## Rules for new parallel kernels

1. Treat the `par_for_chunks_mut` index as a chunk number.
2. Give each worker its own scratch and LUTs.
3. Write only the disjoint destination slice.
4. On error, set a shared flag, let the pool join, then fail. Never return the output buffer.
5. Reject zero chunk sizes and overflowing dimensions before `par_for_chunks_mut`.
6. Keep decode re-entrant: no global mutable caches.
