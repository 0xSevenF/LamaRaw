# Prefetch intrinsic

**Observed:** Blood 0.0.28 has no `std` prefetch and no `@intrinsic("prefetch")`.
`blood map --sig '*prefetch*'` returns no match. C/C++ RAW decoders emit
`prefetcht0` ahead of packed rows and JPEG scan data.

**Ask:** add

```blood
@intrinsic("prefetch")
pub fn std.mem.prefetch_t0<T>(xs: [T], at: u64)
```

Lower to LLVM `@llvm.prefetch` with rw=0, locality=3, cache=1. Bounds-check
`at` the same way `std.bytes.load_u64_be` does, or document that an
out-of-range prefetch is a no-op.

**LamaRaw workaround:** `src/native/lr_intrin.c` `lr_prefetch_t0`. Cross-language
LTO does not inline the call, so prefetch lives inside the C row kernels.
