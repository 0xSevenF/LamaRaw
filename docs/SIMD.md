# Portable SIMD unpack

LamaRaw keeps one source for each packed-unpack kernel. Hand-written AVX2
and NEON copies of the same loop are not maintained separately.

## Why C vector code

Blood 0.0.28 `std.simd` can load, store, swizzle `u8` lanes, and convert
some float lanes. Integer `u16` vectors have no shifts and no bitwise
AND/OR, and there is no lane-type bitcast. Packed 10/12/14-bit unpack needs
those operations, so the kernels live in the C shim (`src/native/`).

The C kernels use Clang/GCC portable vector extensions only:

- `__attribute__((vector_size(N)))`
- `__builtin_shufflevector`
- `__builtin_convertvector`

No Highway, no C++, no SVE, no per-ISA intrinsic loops.

## One header, several translation units

`src/native/lr_simd_kernels.h` is the single kernel source. Each ISA TU
sets the vector width and includes that header:

| TU | Width | When it is live |
| --- | --- | --- |
| `lr_simd_sse41.c` | 16 bytes | x86-64, `target("sse4.1")` |
| `lr_simd_avx2.c` | 32 bytes | x86-64, `target("avx2")` |
| `lr_simd_avx512.c` | 64 bytes | x86-64, `target("avx512f,avx512bw")` |
| `lr_simd_neon.c` | 16 bytes | ARM64, NEON is mandatory |
| `lr_simd_wasm.c` | 16 bytes | wasm32 |
| scalar in `lr_intrin.c` | none | always present |

x86 selects the widest available ISA at runtime (AVX-512BW, then AVX2, then
SSE4.1, then scalar). ARM64 uses NEON at compile time. Tests can force an
ISA with `lr_simd_force` or `LAMARAW_SIMD=scalar|sse41|avx2|avx512|neon|wasm`.

Loads copy the exact packed byte count into a zeroed temporary, so a vector
never reads past the row. Unaligned destinations are stored with `memcpy`.

## What Blood SIMD is still used for

On current `main`, uncompressed DNG decode uses the Blood kernels in
`src/decoder/uncompressed.blood`. Those kernels use `std.bytes` loads that LLVM
widens, and a same-file measurement on `main` found the older scalar C
unpack slower, so decode does not call the shim. The portable SIMD kernels
still implement `lr_unpack_row` for the C entry point, tests, and a later
switch if an end-to-end decode measurement beats the Blood path.

On this VM, serial C SIMD unpack of a 2048×1536 12-bit frame is 0.54 ms
(best of 9). The current Blood decode of the same synthetic file is 1.61 ms
median including allocation and parallel setup, so the kernels are ready
to wire back if a full decode comparison wins.

## Correctness

`src/native/lib.blood` forces every available ISA and checks that 8/10/12/14/16-bit
unpack matches the scalar result. `LAMARAW_SIMD=scalar` is the forced-scalar
decode mode. Synthetic DNG hashes must stay identical across ISAs and across
x86-64 and ARM64.

## Speed

On the 4-vCPU Linux server CPU lab box (Blood 0.0.28, `-O3`), a 4096×3072 row unpack,
best of 9, milliseconds:

| Kernel | Old PR #9 shim | Portable AVX2 | Portable AVX-512 | Scalar |
| --- | ---: | ---: | ---: | ---: |
| 16-bit LE | 1.71 | 1.74 | 1.75 | 1.76 |
| 16-bit BE | 1.71 | 1.74 | 1.75 | 1.75 |
| 12-bit | 4.29 | 1.91 | 2.09 | 4.28 |
| 14-bit | 8.45 | 3.66 | 2.83 | 8.31 |
| 10-bit | 12.82 | 1.50 | 1.53 | 12.83 |
| 8-bit | 1.32 | 1.32 | 1.32 | 1.36 |

16-bit stays within measurement noise of the old AVX2 path. Packed 10/12/14-bit
is faster because the old 12-bit "AVX2" path unpacked in scalar and only
vector-stored the result, and 10/14-bit had no SIMD path.

Do not treat qemu-aarch64 times as hardware speed. Apple Silicon and
Snapdragon timings need those machines.

## Reproduce

```sh
blood test --release
LAMARAW_SIMD=scalar blood test --release
scripts/test_arm64_qemu.sh
```
