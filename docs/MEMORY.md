# Peak memory

## Windows owned-input and CLI lifetime cleanup

The path and reader APIs now move an already-owned byte vector into the file
handle instead of copying it through the borrowed-memory open API. This
also applies to the C ABI's path opener; the memory opener still copies input
because its caller can release or change the supplied bytes after opening.
No ABI or budget-limit changes are needed. The CLI uses read-only mapped input
for ordinary decode, with the former read path as its fallback. The repeated
benchmark decodes keep only the final result for reporting or dumping, not
an earlier frame while a later one is being decoded.

Local synthetic verification: native Windows x64, Blood 0.0.28,
generic CPU release builds with optimization level 3 for the CLI. Before
is the pre-change branch base. The input is an uncompressed 8192 x 4096
16-bit DNG (64 MiB of pixels), generated with:

    lamaraw-dev gen-synth --out build/mem-fixture --width 8192 --height 4096

For each case, five fresh sequential processes per version were alternated
on the same machine. The table reports median process peaks in MiB
(Windows GetProcessMemoryInfo, PeakWorkingSetSize and PeakPagefileUsage).
The C ABI probe creates a context, opens the path, checks its width, height
and samples per pixel, then destroys both handles without decoding.

| Case | Peak working set before | After | Peak private memory before | After |
| --- | ---: | ---: | ---: | ---: |
| CLI bench, one run | 133.65 | 133.62 | 84.94 | 84.95 |
| CLI bench, five runs | 197.66 | 133.65 | 149.11 | 84.95 |
| CLI decode | 133.61 | 133.63 | 148.95 | 84.95 |
| C ABI path open, no decode | 134.12 | 70.16 | 136.83 | 72.72 |

The large fixture hash was unchanged (hex FNV-1a64 7fa3b84c184a2325).
Five-run decode timing medians were 25.31 and 25.45 ms; no speed improvement
is claimed. Mapped input reduces private memory but does not necessarily
reduce working set when all input pages are read.

This validates removal of redundant buffers on one synthetic DNG, not the
historical 1.4 GB camera DNG. The published camera baseline is unchanged.
Full-resolution camera-corpus results remain to be measured separately.

## Historical memory work

Goal: peak memory stays at mapped input + output + a small bounded overhead.
Mapped input and demand-zero output live on `perf/alloc-mmap` (PR #8). This
branch does not reimplement those paths. It removes extra full-size buffers,
bounds LJ92 scratch to a row pair, and adds a caller output buffer plus a
max-memory limit.

Camera samples were not used on this Linux box. Measurements below are from
synthetic DNGs generated locally (`lamaraw-dev gen-synthetic` and a
4096×4096 uncompressed fixture in `/tmp`). Published Windows numbers stay in
[`bench/BASELINE.md`](../bench/BASELINE.md).

## Budget

Library allocations for one decode, excluding the caller's input slice:

| Term | Size |
| --- | --- |
| Output | `width * height * cpp * 2` when the library allocates it |
| Scratch | 2 MiB + 256 KiB per worker |

`decode_bytes_with(..., DecodeOptions { max_memory })` fails with `Limit` when
that sum exceeds `max_memory`. `max_memory == 0` means unlimited.
`decode_into` writes into a caller buffer and counts only scratch against the
limit.

CLI: `lamaraw bench --max-memory BYTES <file>`.

## What changed on `main` / `perf/memory`

- LJ92 general decode keeps two rows (`row_a`, `row_b`) on the worker
  `TileDecoder` instead of allocating a full tile and copying it.
- Predictor-7 keeps its one-row buffer on the same reused scratch.
- DNG decode can write into a caller buffer (`decode_into`).
- Sample-count and dimension limits already on `main` are unchanged.

Huffman LUTs stay 11-bit (2048 × i32). Shrinking them would trade decode
speed for a few kilobytes.

## Linux measurements

Machine: cloud Linux VM, Blood 0.0.28, `--release --opt 3 --lto thin`.
Peak RSS from `/usr/bin/time -v`. Massif `--pages-as-heap=yes`.
Hashes are FNV-1a of the u16 buffer and match `origin/main`.

| File | Samples | Hash | `origin/main` max RSS | `perf/memory` max RSS |
| --- | ---: | --- | ---: | ---: |
| synthetic LJ92 8×4 | 32 | `486b952717fa21c6` | 2,336 KiB | 2,348 KiB |
| synthetic uncompressed 4096×4096 | 16,777,216 | `f45afa619bd69625` | 67,872 KiB | 67,948 KiB |

The 4096×4096 file is 32.0 MiB on disk and 32.0 MiB of output. RSS is about
file + output + ~4 MiB of runtime, which is already the target shape for an
uncompressed strip. The remaining CLI cost is `std.sys.Fs.read` of the whole
file; `perf/alloc-mmap` replaces that with a mapping.

Decode median of 7, same 4096×4096 file: `origin/main` 22.78 ms, this branch
19.89 ms. Output stayed bit-exact.

Massif peak for the tiny LJ92 DNG: 8,667,136 B on `origin/main`, 8,679,424 B
on this branch. The general LJ92 path no longer holds a second tile buffer;
the tiny file is dominated by runtime pages.

`--max-memory 1` on a 64×48 synthetic DNG returns
`limit: decode needs 3151872 bytes, max_memory is 1`.

## Windows baseline (from `bench/BASELINE.md`)

These figures were measured on an 8-core desktop CPU and are not re-run
here:

- LibRaw single-thread has the lowest peak working set on 39 of 45 files.
- LamaRaw CLI reads the whole file into a `Vec<u8>`.
- Pixel-shift DNG: LamaRaw 4383.7 MB working set vs RawSpeed 3766.6 MB.
  Overhead over the 2329.0 MB raw buffer is 2054.7 MB, 630.7 MB more than the
  1424.0 MB input. A diagnostic trace showed private memory growing in steps
  during the initial file read, consistent with `Vec` growth.
- On the six smaller supported DNGs, working-set overhead is 18.8–59.8 MB,
  mostly the input file; 4.6–6.3 MB remains above file + raw buffer.

## Format branches

These decoders are not on `main`. Memory work for them is committed on the
format branch itself. Camera samples were not available on this Linux box, so
those commits were checked with `blood check` and the unit tests that do not
need private files.

| Branch | Commit | Change |
| --- | --- | --- |
| `fmt/arw` | `910bd12` | ARW1 loads a small zero tail instead of copying the whole compressed payload |
| `fmt/rw2` | `90afb64` | serial decode reuses one 16 KiB chunk buffer |
| `fmt/cr3` | `828b00b` | tiles decode and scatter one at a time; plane buffers stay tile-sized |
| TIFF (merged to `main`, then `perf/memory`) | `9a3ca33` | `decode_into` writes into a caller buffer; unit test matches `decode_bytes` |
| `cursor/jpeg-decoder-facc` | already on branch | baseline decode streams MCU row bands into the output; progressive still keeps coefficient planes |

`fmt/nef`, `fmt/pef`, `fmt/cr2`, and `fmt/raf` were not present when this
note was written.

CR3 wavelet synthesis still allocates `tmp` and `out` at plane size inside one
tile. That scratch is bounded by the tile, not by the full frame times the
tile count.

## Reproduce

```sh
./lamaraw-dev gen-synthetic --out tests/synthetic/out
blood test
blood build lamaraw_cli.main -o lamaraw --release --opt 3 --lto thin
/usr/bin/time -v ./lamaraw bench --runs 1 tests/synthetic/out/lj92.dng
./lamaraw bench --runs 1 --max-memory 1 tests/synthetic/out/uncomp16.dng
```
