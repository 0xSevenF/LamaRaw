# Serial memset in `Vec.filled` on Windows

**Observed:** `docs/blood-issues.md` records 4.72–13.82 ms of serial
zero-fill for 38–105 MB output buffers on the 8-core desktop CPU. That is
30–35% of DNG decode time. Linux `Vec.filled` is already lazy.

**Ask:** specialize `Vec.filled<T>(n, 0)` / add `Vec.zeroed<T>(n)` using
`calloc` on Linux and `VirtualAlloc(MEM_COMMIT)` on Windows so pages stay
demand-zero and worker threads can first-touch in parallel.

**This branch:** does not change allocation. `perf/alloc-mmap` owns that
work. Decode still calls `Vec.filled<u16>` so the two branches stay
compatible.
