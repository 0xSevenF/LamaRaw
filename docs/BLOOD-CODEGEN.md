# Blood codegen checklist

Blood 0.0.28. Inspect with `blood build --emit ir` (bootstrap IR, no `--opt`) and `llvm-objdump -d --symbols` on a `--release --opt 3 --symbols` binary.

## Checklist

1. Bounds checks the compiler cannot drop.
2. Overflow traps left in the hot loop (`@overflow(wrap)` missing).
3. Refill, extend, or Huffman slow paths that did not inline.
4. Slice length reloads on every sample.
5. Per-ISA intrinsics. Not allowed. Portable Blood or clang vector extensions only.

## LJ92 findings on `perf/lj92`

Hot function before the change: `decode_pred1_c1_direct`.

- The 11-bit Huffman LUT was already pre-sliced to 2048 entries. The inner lookup `buf >> 53` had no bounds check in the release asm.
- Every output store still compared the index with `dst.len()` and branched to `__blood_trap_bounds_check`.
- The fast 8-byte SWAR refill was inlined. `refill_slow` and `decode_diff_slow` stayed calls, which is correct for the rare path.
- Bit-reader `buf`, `bits`, and `pos` were stored back to the reader struct on every sample.

Changes:

- Predictor-1 one-component rows now write through a row slice helper. The release asm of `write_pred1_c1_row` stores with `movw` and no per-sample bounds check.
- The same helper keeps `buf`, `bits`, and `pos` in locals and runs the SWAR refill without touching the reader struct on the common path.
- Predictor-1, 4-component tiles now have a direct path. They previously fell through to the general row-buffer decoder.

`docs/BLOOD-CODEGEN.md` was not on `main` when this branch started. This file is the LJ92 pass of that checklist.
