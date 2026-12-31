# Unchecked indexing and raw pointers

**Observed:** `v[i]` traps on a bounds miss. A package without `ffi` cannot
hold `std.Unsafe`, so it cannot use `std.ffi.Ptr.read`. Pre-slicing
(`lut[0..2048]`) lets LLVM drop some checks, but data-dependent packed
unpack still needs either proven slices or a C kernel.

**Ask:** a safe `get_unchecked` gated on a `requires` clause that the
compiler can prove, or a first-class `buf` view with a constant length.
Raw pointers should stay behind `ffi` / `std.Unsafe`.

**LamaRaw workaround:** pre-slice Huffman LUTs to 2048 entries; packed
unpack runs in `lr_unpack_row` once per row.
