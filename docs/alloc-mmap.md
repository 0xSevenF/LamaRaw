# Allocation and memory-mapped I/O

This note describes the LamaRaw output allocator, mapped input path, and the
Linux measurements taken on the shared 4-vCPU box. Windows demand-zero
allocation is implemented in C and compiled to LLVM IR here; a native Windows
link needs the MSVC/Windows SDK on the owner PC.

## Why this exists

Blood 0.0.28 `Vec.filled<u16>` / `Vec.zeroed_u8` zero the whole buffer on the
calling thread. On Windows that memset is 4.7–13.8 ms and 30–35% of DNG decode
time (`docs/blood-issues.md`). On this Linux kernel the same `Vec.filled` is
already lazy, so the Linux decode win is mostly mmap input and the unsupported
file sniff. The Windows win is `VirtualAlloc` demand-zero pages first-touched
by decode workers.

Blood 0.0.28 cannot mint a `[u16]` from a raw pointer in user code
(`@intrinsic("rt_slice_from_parts")` is std/compiler only). C callbacks *can*
lend a bounds-checked `mut [u16]` for the duration of the call. That is the
narrow unsafe surface: `src/decoder/native/lamaraw_mem.c` plus
`src/decoder/alloc.blood`.

## API

### Output samples

```blood
provide { lamaraw.alloc.Mem } {
    let s = lamaraw.alloc.samples_u16(n)?          // 4 KiB demand-zero pages
    let h = lamaraw.alloc.samples_u16_ex(n, true)? // try 2 MiB pages, else 4 KiB
    let hash = s.hash()                             // FNV-1a, same as fnv1a_u16
    let copy = s.to_vec()
    s.close()
}
```

- Linux/macOS: `mmap(NULL, bytes, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0)` and `munmap`.
- Windows: `VirtualAlloc(NULL, bytes, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE)` and `VirtualFree(..., MEM_RELEASE)`.
- Huge pages are opt-in: `LAMARAW_HUGE_PAGES=1` (also `true`/`yes`). Linux tries `MAP_HUGETLB`, then `MADV_HUGEPAGE`. Windows tries `MEM_LARGE_PAGES` after enabling `SeLockMemoryPrivilege`. Failure falls back to normal pages.
- `RawImage.data` is a linear `lamaraw.alloc.Samples`. Call `img.close()` (or `img.data.close()`) exactly once.

Decode workers do not call `par_for_chunks_mut` on the mapping directly: a C
callback cannot use `std.tasks.Tasks`. `dng.decode` runs `par_for` over tile
bands; each worker asks C for that band as `mut [u16]` and writes with the
existing tile kernels.

### Mapped input

```blood
let img = lamaraw.decode_path(path)?   // sniff prefix, then map
img.close()
```

- Prefix sniff maps 16 bytes (`mmap_ro_prefix`) and rejects RAF (`FUJIFILM`),
  CR3 (`ftyp`), and non-TIFF magic without mapping the rest of the file.
- TIFF/DNG files are then mapped with `std.os.mmap_ro`. Decoders still take
  `bytes: [u8]` (`ReadMap.view_of()`).
- `decode_bytes` remains for callers that already have a byte view.

### LJ92 scratch

`TileDecoder` keeps `prev` (pred-7 row) and `scratch` (general LJ tile) and
reuses them across tiles on the same worker. Those buffers are tile-sized, not
full-frame.

## Linux measurements

Machine: 4 vCPU Linux server CPU, Linux 6.12, Blood 0.0.28, `BLOOD_CPU=native`,
`--release --opt 3 --lto thin`. Synthetic uncompressed 16-bit DNGs (no camera
samples downloaded). Median of 5, warm cache. Hash is FNV-1a of the u16 buffer.

| File | Raw samples | Before read ms | After read ms | Before decode ms | After decode ms | Hash |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| tiny 64×48 | 3,072 | 0.00 | 0.01 | 0.00 | 0.02 | `1b2e5dcaacf77bf1` |
| mid 2048×1536 | 3,145,728 | 3.61 | 0.02 | 4.68 | 5.24 | `80bf78463a05e325` |
| 1DX-like 5344×3584 | 19,152,896 | 25.70 | 0.03 | 36.87 | 32.03 | `23d4d889108e4465` |

Hashes match the pre-change CLI on every synthetic file.

Peak RSS (`/usr/bin/time -f maxrss_kb`, `--runs 1`):

| File | Before max RSS | After max RSS |
| --- | ---: | ---: |
| mid DNG | 14,664 KiB | 14,752 KiB |
| 1DX-like DNG | 77,256 KiB | 77,212 KiB |
| 40 MiB fake RAF (unsupported) | 43,396 KiB | 2,400 KiB |

DNG RSS stays similar because decode still touches the mapped input and the
full output. The RAF case is the sniff win: the old CLI `Fs.read` the whole
file before rejecting it.

Linux decode time does not drop the way Windows should: this kernel already
returns lazy `Vec.filled` pages. The 1DX-like decode median moved 36.87 →
32.03 ms (callback/`par_for` overhead is in the noise of a 4-core box).

## Windows status

- Blood accepted `--target x86_64-pc-windows-msvc --emit ir` for the CLI,
  including the `lamaraw_lazy_u16` import and the packaged
  `native/lamaraw_mem.c`.
- Native Windows link failed on this Linux VM: `lld-link` cannot open
  `kernel32.lib`, `msvcrt.lib`, `ucrt.lib`, and the other MSVC import libs.
- `clang -target x86_64-pc-windows-msvc -c native/lamaraw_mem.c` failed here
  because `windows.h` is not installed.

Treat the Windows path as **needing PC verification**.

## PC verification run

On the Windows 11 / 8-core desktop CPU machine, with Blood 0.0.28, Clang, `lld-link`,
and the Windows SDK:

1. `blood check` and `blood test` (must stay green, including the synthetic DNG
   decode and demand-zero sample tests).
2. `blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin`.
3. Confirm `lamaraw.exe bench --runs 7` hashes match `bench/BASELINE.md` on
   the seven supported DNGs (`withheld`, `withheld`,
   `withheld`, `withheld`, `withheld`,
   `withheld`, `withheld`).
4. Time `Vec.filled<u16>` vs decode: 1DX / 5DS / GX85 decode should drop by
   about the old serial memset (≈4.7 / 13.8 / 3.9 ms). Parallel LJ92 alone
   already beat RawSpeed on those files once that tax is gone.
5. Peak working set / private bytes (`bench/run_memory.ps1`): unsupported RAF
   and CR3 files must no longer commit the whole file; DNG private bytes
   should fall because input pages are mapped, not copied.
6. Optional: `LAMARAW_HUGE_PAGES=1`. Large pages need the lock-memory
   privilege; the decoder must still succeed on 4 KiB pages if that fails.
7. Confirm `--dump` still writes little-endian u16 and that JPEG XL DNGs still
   report `unsupported` without mapping as a DNG decode.

Rules for that run: no downloaded camera samples,
bit-exact output.
