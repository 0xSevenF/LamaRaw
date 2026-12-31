# Portability audit

Decode output is a `u16` CFA buffer hashed as little-endian bytes
(`lamaraw.fnv1a_u16`). These are the hazards checked on `port/arm64`.

## Endianness

TIFF/DNG already carry `II` / `MM` byte order. The C shim loads 16-bit
samples with explicit shifts, not by casting a host `uint16_t*`. 64-bit
loads `memcpy` eight bytes and bswap when the host order does not match the
requested order (`lr_load_u64_le` / `lr_load_u64_be`). The hash always
writes little-endian sample bytes, including on a hypothetical big-endian
host.

## Unaligned access

Packed rows and mmap'd files are not guaranteed to be 2- or 16-byte aligned.
C kernels load and store with `memcpy` into vector temporaries. Blood
`std.bytes.load_u16_*` is defined for unaligned slices.

## Strict aliasing

The shim does not type-pun through `uint16_t*` / `__m256i*`. Vector values
are filled and spilled with `memcpy`.

## 32-bit `size_t`

Blood 0.0.28 rejects `armv7` and `i686`. wasm32 is supported and has a
32-bit `size_t`. `lr_unpack_row` rejects sample counts that do not fit in
`size_t` and checks `samples * bps` overflow before computing the row byte
count. Slice lengths from Blood arrive as `size_t`.

## Windows vs POSIX FFI

On `main` / this branch, file I/O goes through Blood `std.sys.Fs`. The
unmerged `perf/alloc-mmap` branch maps files with POSIX `mmap` and allocates
output with `mmap` or Windows `VirtualAlloc`. That C file already splits
`_WIN32` from POSIX. Windows ARM64 uses the same `VirtualAlloc` path as
Windows x64; it still needs a machine with the MSVC ARM64 SDK to link.
Android and Linux ARM64 use the POSIX `mmap` path. This branch does not
merge `perf/alloc-mmap`.

## Threads and big.LITTLE

DNG tiles use `std.tasks.par_for_chunks_mut`, which already work-steals.
The CLI reports `std.tasks.Tasks.width()` and does not assume every core
has the same speed. `BLOOD_THREADS` can pin the pool. Do not size a static
split from "all cores are equal" on Snapdragon or Apple Silicon efficiency
cores. Measure on the device.

## Prefetch and bit tricks

Prefetch is `__builtin_prefetch`. `lzcnt` / `tzcnt` use `__builtin_clz` /
`__builtin_ctz`. `lr_rbit32` uses `__builtin_bitreverse32` on Clang. These
are portable across x86-64 and ARM64.

## Forced scalar

`LAMARAW_SIMD=scalar` disables SIMD unpack so the scalar fallback stays
tested on every host.
