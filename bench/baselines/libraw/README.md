# LibRaw baseline

`libraw_baseline.c` calls LibRaw's public C API only (LibRaw is LGPL; no LibRaw code is copied).

Two binaries are built from LibRaw 0.22.3 source:

- `bin\libraw_st_baseline.exe`: LibRaw without OpenMP (single-threaded decode), label `libraw-st`.
- `bin\libraw_omp_baseline.exe`: LibRaw with OpenMP, label `libraw-omp`.

`build_libraw.sh` (or `build_libraw.bat`) clones LibRaw 0.22.3 into a temp dir and builds `lib/st/libraw.a` and `lib/omp/libraw.a`. The OpenMP build uses `-fopenmp -DLIBRAW_FORCE_OPENMP`, because on MinGW `-fopenmp` alone does not enable LibRaw's OpenMP paths (`libraw/libraw_types.h`). Placeholder sources `*_ph.cpp` are skipped because they define duplicate symbols. The source build compiles in parallel with 16 jobs by default; set the `JOBS` environment variable to change this. Then:

    bench\baselines\libraw\build.bat

compiles the tool twice with MSYS2 mingw64 g++, `-O3 -march=x86-64-v3`, linking LibRaw statically. The OpenMP binary needs `libgomp-1.dll` (copied into `bin/`).

Note: the MSYS2 package ships `libraw-25.dll` and `libraw_r-25.dll`; `_r` is the reentrant build, not a non-OpenMP build. Both package DLLs depend on `libgomp-1.dll`.

Run:

    bench\baselines\libraw\bin\libraw_st_baseline.exe [--runs N] [--dump out.raw] <file>...
    bench\baselines\libraw\bin\libraw_omp_baseline.exe [--runs N] [--dump out.raw] <file>...

Each run reads the whole file into memory (`read_ms`), then times `libraw_init` + `libraw_open_buffer` + `libraw_unpack` (`decode_ms`). The tool prints raw dimensions, bits per sample, black/white levels, CFA pattern, which raw buffer was hashed, an FNV-1a 64-bit hash of that buffer, process CPU time per decode, thread count, and median/min times over N runs. Output is tab-separated with a header line.
