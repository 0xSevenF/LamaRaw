# Huge-file decode

This branch started from `perf/alloc-mmap` and was merged with current `main`
(public API, row-band LJ scratch, `decode_into`). Numbers below are from the
shared Linux 4-vCPU box, not an 8-core desktop CPU. Files were generated
under `/tmp/lamaraw-huge`. No camera samples were downloaded.

## What this branch adds on current main

- CLI bench maps the input again instead of `Fs.read`.
- Tile byte ranges are prefetched with `madvise(MADV_WILLNEED)` /
  `PrefetchVirtualMemory` (`LAMARAW_PREFETCH=0` disables).
- Large outputs request transparent huge pages (`LAMARAW_HUGE_PAGES=0`
  disables). Explicit `MAP_HUGETLB` / `MEM_LARGE_PAGES` stay in the C shim.
- Parallel first-touch is implemented and opt-in (`LAMARAW_PREFAULT=1`).
  On this box the extra pass slowed warm decode, so it is off by default.
- `decode_plane_bytes` / `lamaraw bench --plane N` decode one LinearRaw
  plane. `stream_tiles_bytes` walks tiles in raster order without a full frame.
- Synthetic LJ generators wrap 16-bit differences, so 100 MP gradients stay
  bit-exact.

RAF decode is still unimplemented. JPEG remains on PR #4.

## Linux measurements versus current `main`

Warm `bench --runs 5`, decode ms. Hashes match the generated truth
(`d34e1534d83e9952`, `6ead6f1b409a2325`).

| File | main decode ms | this branch decode ms | main read ms | this branch read ms |
| --- | ---: | ---: | ---: | ---: |
| GFX LJ DNG 11808×8754 | 129.07 | 132.15 | 62.81 | 67.77 |
| GFX uncomp DNG | 79.05 | 81.56 | 102.56 | 109.07 |
| 3-cpp LJ DNG 8192×4096×3 | 122.68 | 121.00 | 69.30 | 70.97 |
| 3-cpp uncomp DNG | 76.43 | 73.43 | 91.83 | 92.68 |

Cold LJ decode, cache dropped first, `--runs 3`:

| File | main decode ms | this branch decode ms |
| --- | ---: | ---: |
| GFX LJ DNG | 126.69 | 125.80 |
| 3-cpp LJ DNG | 118.94 | 117.91 |

`--plane 0` on the 3-cpp LJ file returns 33,554,432 samples instead of
100,663,296. The plane hash is `f44128c2827e2325` and matches every third
sample of the full frame. Plane decode is serial, about 426 ms on this box.

On current `main`, warm decode of these synthetic files is already close to
this branch. The durable wins here are plane/tile streaming, restored mmap
input, and the opt-in page/prefetch controls. Owner-PC timings are still
required for the real pixel-shift DNG.

An earlier pass on `perf/alloc-mmap` before this `main` merge measured GFX LJ
123.48 → 111.18 ms. Those numbers do not describe current `main`.

## Owner PC timing

```powershell
blood check
blood test
$env:BLOOD_CPU = "native"
blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin

(no public corpus file)
(no public corpus file)
(no public corpus file)
(no public corpus file)

# GFX 100 compressed RAF is still unsupported. RawSpeed baseline: 197.81 ms.
raf/Fujifilm/GFX 100/GFX 100_ISO_100_Bitdepth_14_101 MiB.RAF
```

Confirm the pixel-shift hash `withheld`. Compare full-frame peak
working set with the BASELINE 4383.7 MB figure, and compare `--plane 0`
working set with RawSpeed's 3766.6 MB. Windows large pages need
`SeLockMemoryPrivilege`; decode must still succeed without it.
