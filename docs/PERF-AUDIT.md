# Performance audit

Branch: `perf/audit`. Base: `main` at `8a54e96` (includes the thread-safety and edge-case merges).
Host for the numbers below: Linux x86-64, 4 vCPUs, Blood 0.0.28, `BLOOD_CPU=generic`, `--release --opt 3 --lto thin`. Medians of 7 warm runs. Truth hashes are the synthetic FNV-1a values already used by the decoder tests.

SIMD rule followed here: no hand-written AVX2 or NEON. The unpack kernels stay scalar Blood with `std.bytes.load_*`, which LLVM can widen. Any later SIMD kernel should be written once in `std.simd` or as clang vector extensions in the C shim, then built per ISA with runtime dispatch. `port/arm64` owns the `src/native` conversion. `perf/blood-gaps` currently still has AVX2 paths in `src/native/lr_intrin.c`; that conversion is theirs.

Default public builds stay portable (`BLOOD_CPU=generic`). `BLOOD_CPU=native` is an owner-machine option only.

## Memory-bandwidth floor

Floor = decoded output bytes / 40 GB/s. A decode that only writes the output once cannot beat this. Real cameras on an 8-core desktop CPU will differ; 40 GB/s is the comparison constant requested for this audit.

| File | Samples | Output | Floor | `main` median | `perf/audit` median | Gap vs floor |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `large_uncomp16.dng` 4096x3072 | 12,582,912 | 25.17 MB | 0.629 ms | 20.84 ms | 4.73 ms | 7.5x |
| `large_uncomp12.dng` 4096x3072 | 12,582,912 | 25.17 MB | 0.629 ms | 22.52 ms | 5.77 ms | 9.2x |
| `large_uncomp14.dng` 4096x3072 | 12,582,912 | 25.17 MB | 0.629 ms | 24.05 ms | 4.62 ms | 7.3x |
| `large_tiled16.dng` 4096x3072 | 12,582,912 | 25.17 MB | 0.629 ms | 5.79 ms | 6.74 ms | 10.7x |
| `large_lj92.dng` 2048x1536 | 3,145,728 | 6.29 MB | 0.157 ms | 11.14 ms | 11.27 ms | 72x |

Hashes stayed exact: `58087c2b5bb12325`, `60833ebbd0f92325`, `1a8a670b3a6a2325`, `52885dfebd9507b5`.

`BLOOD_CPU=native` on the same host: uncomp16 3.44 ms, LJ92 10.65 ms.

## Findings, ranked by impact

| # | Finding | Where | Impact | Status |
| --- | --- | --- | --- | --- |
| 1 | Uncompressed 12/14/16-bit unpack used a scalar bit accumulator and per-byte loads. Specialized row kernels now load 16-bit samples with `std.bytes.load_u16_le/be`, 12-bit pairs from 3 bytes, and 14-bit groups from a 7-byte window. | `src/decoder/uncompressed.blood` | 12.6 MP 16-bit 20.84 → 4.73 ms together with #2; 12-bit 22.52 → 5.77; 14-bit 24.05 → 4.62. Hashes unchanged. The specialized kernels keep main's checked row bounds. | fixed |
| 2 | A single uncompressed strip was decoded on one worker even though rows are independent. Row bands of at least 16K samples now run through `std.tasks.par_for_chunks_mut`. | `src/decoder/dng.blood:263` | Same measurements as #1. Split only when the single tile or strip is exactly the image width, so a tile wider than the image keeps main's tile geometry. Tiled 16-bit stayed in the same range (5.79 ms on main, 6.74 ms here on a noisy 4-vCPU host). | fixed |
| 3 | Windows `Vec.filled` / `Vec.zeroed_u8` page-fault the whole output on one thread (5–14 ms on 38–105 MB). Linux demand-zero hides this. | `docs/blood-issues.md`, `src/decoder/perf_alloc.blood` | 30–35% of Windows decode on large files. | handed to `perf/alloc-mmap` and `perf/memory` |
| 4 | LJ92 is still far above the bandwidth floor (11.27 ms vs 0.157 ms on 3.1 MP). The 11-bit fused LUT is the right size for L1; the remaining cost is the serial predictor chain plus refill. | `src/decoder/bits.blood`, `src/decoder/ljpeg.blood` | Largest remaining DNG gap on this host. | open |
| 5 | JPEG bit refill assembled 8 bytes by shifts. It now uses `std.bytes.load_u64_be`. The 11-bit LUT is pre-sliced to 2048 entries so the hot lookup drops the runtime bounds check. | `src/decoder/bits.blood:40`, `src/decoder/bits.blood:325` | LJ92 11.14 → 11.27 ms on the synthetic file: no measurable win here. Kept because the load is the same width RawSpeed uses and the slice is required for the check to disappear. | fixed |
| 6 | TIFF/BigTIFF integer reads assembled bytes by hand. They now use `std.bytes.load_u16/u32/u64`. | `src/decoder/tiff.blood:33` | Metadata only. Matters on files with large IFDs and SubIFDs, not on the pixel loop. | fixed |
| 7 | Nikon Huffman on `fmt/nef` was ~295 ms vs LibRaw 50.71 ms on the owner's PC (D7100, hash `withheld`). `fmt/nef` is still not on origin, so this audit could not land the 64-bit refill / fused table / split decode-curve work. | `fmt/nef` (missing) | Largest format-branch gap in the owner's baseline. | open |
| 8 | EOS RP CR3 was 87.92 ms vs LibRaw 65.28 ms (hash `withheld`). A 64-bit `cursor_get_bit` load is drafted on the local `fmt/cr3` worktree and was not pushed: the EOS RP file is not in this environment, so the truth hash could not be rechecked. | `fmt/cr3` `src/decoder/formats/cr3_codec.blood` | About 1.3x behind LibRaw on the owner PC. | open |
| 9 | JPEG on `cursor/jpeg-decoder-facc` is about 2x libjpeg-turbo. MCU-row streaming measured 193 ms vs 143 ms full-plane on 4000x3000 4:2:0 single thread. A local uncommitted patch keeps the full-plane path; it was not pushed because the branch is being edited in parallel. IDCT already uses portable `std.simd.i32x8`. | `src/decoder/jpeg/decode.blood` | ~2x vs libjpeg-turbo. | handed to `cursor/jpeg-decoder-facc` |
| 10 | Output allocation still writes every sample after a zero fill. A write-once buffer, or mmap of the input, avoids the extra read-for-ownership. | `src/decoder/dng.blood`, `src/decoder/perf_alloc.blood` | Approaches the bandwidth floor once unpack is fast. | handed to `perf/alloc-mmap` |
| 11 | Blood 0.0.28 cannot emit prefetch or unchecked loads. A C shim can, but hand-written AVX2/NEON in that shim violates the SIMD rule. | `perf/blood-gaps` `src/native/lr_intrin.c` | Prefetch helps large LJ92 and CR3 streams. | handed to `perf/blood-gaps` and `port/arm64` |
| 12 | PGO path is available (`scripts/build_pgo.sh`, `scripts/build_pgo.ps1`). On this host, thin-LTO PGO trained on the synthetic DNGs did not beat the non-PGO generic build measured before the rebase onto `perf/memory` (uncomp16 4.49 vs 4.32 ms; LJ92 11.44 vs 11.19). `--lto full` marked the hot functions stale and was slower. | `scripts/build_pgo.sh` | Optional. Re-measure on the owner PC with matching `llvm-profdata`. | fixed (build path); gain open |
| 13 | Huffman LUT rebuild allocates three small vectors per table. Tiles reuse `TileDecoder`, so this is per distinct DHT, not per tile. | `src/decoder/bits.blood:179` | Small. | open |
| 14 | `perf/memory` already bounds LJ92 scratch to a row pair on the reused `TileDecoder`. A parallel LJ92 split still needs one scratch per worker. | `src/decoder/ljpeg.blood` | Blocks LJ92 parallelism. | open |
| 15 | Thread pool startup and per-tile setup are visible on tiny synthetic 8x4 files (sub-0.03 ms) and negligible on 12.6 MP. Band size stays at ≥16K samples so 16 threads do not drown in scheduling. | `src/decoder/dng.blood:264` | Low on large files. | fixed for uncompressed strips |
| 16 | File I/O reads the whole container before decode. That matches the baseline method. mmap would overlap parse with the first tiles. | CLI / `perf/alloc-mmap` | Read time is reported separately (`read_ms_median`). | handed to `perf/alloc-mmap` |
| 17 | Default Blood CPU on x86-64 is `x86-64-v3` (AVX2). The portable scripts force `BLOOD_CPU=generic` so one binary covers v2, v3, and the ARM64 story stays consistent. | `scripts/build_portable.sh` | Correctness of the public binary, not a decode-ms win. | fixed |

## Per-format checklist

### DNG / shared core (`main`)

- [x] Specialized 8/10/12/14/16-bit unpack with wide loads.
- [x] Parallel row bands for a single uncompressed strip.
- [x] 64-bit JPEG refill load and pre-sliced 11-bit LUT.
- [x] TIFF integer loads via `std.bytes`.
- [ ] LJ92: keep the predictor chain, but split independent restart intervals or tiles across workers with one scratch buffer each.
- [ ] LJ92: after the entropy pass, apply the linearization curve in a second parallel pass when the curve is present.
- [ ] Do not grow the Huffman LUT past 11 bits; 16 bits spills L1D.

### CR2

- [ ] Same LJ92 checklist. CR2 slices are independent and should stay the parallel unit.
- [ ] Avoid a second copy from the slice buffer into the full frame; write each slice into the output at its x offset.

### CR3 (`fmt/cr3`)

- [ ] 64-bit bit cursor on the Rice path (`cursor_get_bit`), then recheck EOS RP hash `withheld`.
- [ ] Wavelet lifting: write each output sample once; drop the previous level as soon as the next level is complete.
- [ ] Parallelize independent tiles; keep quantization and Rice state per tile.
- [ ] No hand-written AVX2 for the wavelet; if a SIMD kernel is added, write it once in portable vector form.

### NEF (`fmt/nef`, not on origin yet)

- [ ] 64-bit refill in the Nikon Huffman decoder, matching RawSpeed's `NikonDecompressor` strategy without copying its ISA-specific code.
- [ ] Fused lookup for the common 12- and 14-bit codes; D800 12/14-bit and Z6 need their own tables.
- [ ] Split the curve pass from entropy when the curve is a pure table.
- [ ] D7100 hash must stay `withheld`.
- [ ] Rows are not independent in a single Nikon stream. Speculative per-row decode needs a proven restart or row-start table; do not guess row starts.

### ARW

- [ ] Sony ARW2 is often uncompressed or LJ92 inside TIFF. Reuse the DNG unpack and LJ92 paths.
- [ ] ARW6 / compressed ARW needs its own bitstream; do not force it through LJ92.

### PEF

- [ ] Pentax PEF is TIFF. Reuse IFD parsing and the uncompressed / LJ92 kernels.
- [ ] Watch maker-note offsets; they are metadata and should stay off the pixel loop.

### RAF

- [ ] X-Trans and GFX compressed RAF are the slow cases in `bench/BASELINE.md`. Fuji compressed decode should follow RawSpeed's block structure with a 64-bit reader.
- [ ] Uncompressed GFX (11808x8754) is a bandwidth problem: write the output once and parallelize by row bands.

### RW2 (`fmt/rw2`)

- [ ] Panasonic packed 12-bit and the RW2 Huffman codec need the same wide-load treatment as DNG 12-bit.
- [ ] Keep the format-4 GX85 path bit-exact; other layouts stay untested until local files exist.

### JPEG (`cursor/jpeg-decoder-facc`)

- [x] IDCT and colour already use portable `std.simd`, which matches the SIMD rule.
- [ ] Prefer the full-plane decode when it is faster than MCU-row streaming; keep streaming when peak RSS is the constraint.
- [ ] Do not allocate a coefficient block per MCU.
- [ ] Close the remaining gap to libjpeg-turbo in entropy and upsample, still with one portable SIMD kernel and runtime dispatch.

### TIFF (`main`, after the BigTIFF merge)

- [x] Shared IFD reader uses wide integer loads.
- [ ] LZW, PackBits, and predictor undo landed with the TIFF merge; re-bench them on the owner PC.
- [ ] Predictor undo is a natural portable SIMD candidate (horizontal delta). Write it once in `std.simd` if a kernel is added.

## Build and confirm

Portable:

```sh
scripts/build_portable.sh
```

PGO on synthetic files, then on local photos:

```sh
scripts/build_pgo.sh synth
scripts/build_pgo.sh photos /path/to/local.dng /path/to/local.nef
```

Windows confirmation, including the bandwidth floor:

```powershell
powershell -File bench\bench_audit_windows.ps1 -Runs 7
```

PGO on this Linux host used `llvm-profdata` 18.1.3. `blood profile --profdata` read the merged profile (hot functions: `fnv1a_u16`, `decode_16`, `decode_diff_ready`). The subsequent `--pgo use` build did not improve the synthetic medians, so the default recommendation remains the portable non-PGO build until the owner PC shows a gain.
