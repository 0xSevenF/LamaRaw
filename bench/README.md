# Benchmarks

Goal: measure single-file decode time (container parse + metadata + decompress to raw CFA array) and verify bit-exact output.

- `baselines/libraw/` - C tool using LibRaw 0.22.3 built from source, twice: `libraw-st` (no OpenMP) and `libraw-omp` (OpenMP).
- `baselines/rawler/` - Rust tool using the rawler crate.
- `baselines/rawspeed/` - C++ tool using RawSpeed (built from source with OpenMP).
- `baselines/rawmakase/` - Rust tool using RAWmakase `rawmakase-raw` (git dependency, pinned commit).
- `BASELINE.md` - timing table, thread notes and hash comparison.
- `../corpus/tiers/standard.txt` - default benchmark list (public corpus files, paths relative to $LAMARAW_SAMPLES).
- Any other list of public corpus paths can be passed to the runners with `-List`.
- `run_baselines.ps1` - runs all built baselines over `corpus/tiers/standard.txt` and writes a common TSV to `bench/results/baselines.tsv`.
- `run_memory.ps1` - runs every decoder in a fresh process per file over the benchmark list and writes peak working set and peak private memory to `bench/results/memory.tsv`.

Rules for fair numbers: same machine, release builds, median of several runs, file cache state noted (warm cache unless stated), one file at a time. File read time and decode time are reported separately.
