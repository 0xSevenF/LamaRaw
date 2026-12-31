# SIMD lane-type bitcast

**Observed:** 0.0.28 `std.simd` can `u8x32.swizzle` / `store` into `[u8]` and
`u16x16.store_slice` into `[u16]`, but there is no `u16x16.from_u8_bits` or
`u8x32.bitcast_u16`. A `u8x32` unpack result cannot be stored straight into a
`[u16]` without going through memory as bytes or falling back to scalar.

Dev sources on GitHub mention bitcasts that are not in the installed 0.0.28
signatures.

**Ask:**

```blood
pub fn std.simd.u16x16.from_u8x32(v: simd<u8, 32>) -> simd<u16, 16>
pub fn std.simd.u8x32.from_u16x16(v: simd<u16, 16>) -> simd<u8, 32>
```

These are LLVM `bitcast <32 x i8> to <16 x i16>` and the reverse.

**LamaRaw workaround:** `lr_bitcast_u8x32_to_u16` in the C shim copies the
32 bytes. The shim stays scalar so a later clang vector-extension rewrite
can cover x86-64 and arm64 without hand-written AVX2 or NEON.
