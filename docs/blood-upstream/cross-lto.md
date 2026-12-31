# Cross-language LTO

**Observed:** Blood `--lto full` and a C shim compiled by the Blood FFI
driver still leave `callq lr_prefetch` / `callq lr_add1` in the binary.
`-flto` is rejected in `Ffi.c_flags`. Tiny C helpers therefore cannot be
inlined into Blood hot loops.

**Ask:** compile `Ffi.c_sources` to LLVM bitcode when `--lto thin|full` is
set, and run the LTO pipeline across Blood IR and C bitcode. Allow
`-flto` in `c_flags`, or turn it on automatically with `--lto`.

**LamaRaw workaround:** whole row kernels in C (`lr_unpack_row`,
`lr_lj92_pred1_c1`). Call overhead is once per row or tile, not per pixel.
The LJ C kernel lost to Blood's already-inlined Huffman loop on this VM,
so production LJ stays in Blood.
