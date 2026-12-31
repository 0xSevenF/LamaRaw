# Blood upstream drafts

Blood 0.0.28 is MIT-licensed (`anomalyco/blood`). These notes are draft
issue / patch text. They are not submitted from this branch.

| File | Gap |
| --- | --- |
| `prefetch.md` | no prefetch instruction |
| `simd-bitcast.md` | no SIMD lane-type reinterpret |
| `unchecked-index.md` | no raw pointers / unchecked indexing without ffi |
| `windows-profile-asm.md` | `blood profile --asm` unsupported on Windows |
| `vec-filled-memset.md` | serial memset in `Vec.filled` on Windows |
| `cross-lto.md` | C FFI does not LTO-inline into Blood |

The Windows memset / allocation work is also tracked on `perf/alloc-mmap`.
This branch does not change allocation or mmap.
