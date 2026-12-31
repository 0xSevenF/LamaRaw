# Blood 0.0.28 Issues & Limitations Observed in LamaRaw

Recorded during Milestone 1 (DNG decoder, Windows 11 x86-64, 8-core desktop CPU 8C/16T, Blood 0.0.28, LLVM 23.1.7).

## 1. `Vec.filled<u16>(n, 0u16)` and `Vec.zeroed_u8(n)` perform single-threaded zero-fill instead of `calloc`

**Impact:** High on large parallel image decoders. Allocating a raw sensor output buffer via `Vec.filled<u16>(n, 0u16)` triggers single-threaded Windows `VirtualAlloc` page faults across the entire buffer before `std.tasks.par_for_chunks_mut` can start.

Measured serial allocation time on Windows 11 (8-core desktop CPU):
- 19,152,896 `u16` (38 MB, Canon 1DX): **4.72 ms** (`zeroed_u8`: 4.76 ms)
- 36,578,304 `u16` (73 MB, iPhone 12 Pro): **10.19 ms** (`zeroed_u8`: 8.63 ms)
- 39,814,656 `u16` (80 MB, Fujifilm X-T50): **9.85 ms** (`zeroed_u8`: 9.53 ms)
- 52,664,320 `u16` (105 MB, Canon 5DS): **13.82 ms** (`zeroed_u8`: 12.44 ms)

By comparison, Rust's `vec![0u16; n]` lowers to `calloc` (lazy OS zero pages, ~0.05 ms upfront, with worker threads faulting pages in parallel during decode) and C++ RawSpeed uses uninitialized `alignedMalloc`. In LamaRaw's DNG decoder, this single-threaded zero-fill accounts for **30–35% of total decode time** on 1DX, 5DS, X-T50, iPhone, and GX85.

**Minimal repro:**
```blood
namespace repro

pub fn main() fails { std.sys.IoError } {
    provide { std.sys.Host } {
        let n: u64 = 52664320u64 // 105 MB
        let t0 = std.perf.now_ns()
        let v = Vec.filled<u16>(n, 0u16)
        let t1 = std.perf.now_ns()
        std.sys.Stdio.write_out("filled_u16: ${(t1 - t0) / 1000000u64} ms (first=${v[0u64]})
")?
    }
}
```

**Suggested fix in Blood stdlib:** Specialize `Vec.filled<T>(n, 0)` (or add `Vec.zeroed<T>(n)` / `Vec.zeroed_u16(n)`) to allocate via `calloc`, and/or provide a safe parallel initializer `Vec.par_filled` / `Vec.from_par_chunks`.

## 2. `blood profile --asm` is unsupported on `x86_64-pc-windows-msvc`

**Impact:** Medium during Windows hot-loop tuning. `blood profile --static` works on Windows (via `llvm-objdump.exe`), but `--asm` exits with:

```
UNSUPPORTED_TARGET: --asm symbol scanning for 'x86_64-pc-windows-msvc' is not supported yet (only ELF and Mach-O objects are supported)
```

**Minimal repro:**
```powershell
blood profile lamaraw_cli.main --release --asm --fn decode_pred1
```

## 3. Linux `Vec.filled<u16>` is lazy; the Windows memset is the outlier

Measured on the shared Linux box (Blood 0.0.28, 4 vCPU Linux server CPU) during the
speed lab. `Vec.filled<u16>` of 36–197 MiB returns in 8–16 µs. The cost is
first-touch: serial write 16–94 ms, 4-thread write 6–30 ms. So on this
kernel Blood already behaves like `malloc` of fresh pages. The Windows
numbers in section 1 are an eager single-threaded memset, not an inherent
cost of `Vec.filled`. A Windows fix is `VirtualAlloc` (demand-zero) plus
parallel first-touch, not a larger memset. See `docs/perf-lab.md`.

## 4. No uninitialized length-n `Vec<u16>`

`Vec.with_capacity<u16>(n)` returns length 0, so the decoder cannot
index-write without `filled` or `from_fn`. There is no public `set_len`,
no `Vec<u8>` to `[u16]` reinterpret, and no anonymous mmap. Until std
grows a lazy `zeroed`/`uninit` constructor, Windows decoders stay on
`Vec.filled`.


## 5. Native output callback cannot provide the task service in Blood 0.0.28

A demand-zero owned DNG output experiment using the existing alloc.Samples
owner and the native with_band_in trampoline was typechecked on Windows.
The full-frame callback was rejected by service_wiring when it tried to
provide Mem and PoolTasks. An exported callback was also rejected as a
function value and a mutable-slice capture exceeded the callback escape
ceiling. No full-frame callback implementation was retained.
The later mapped DNG owner provides services on the worker side and invokes
pure per-band or per-rectangle-row callbacks using a per-worker opaque
context. The existing typed caller-owned u16 ABI is unchanged.
Do not pretend that copying a mapped result into a Vec removes the allocation.
