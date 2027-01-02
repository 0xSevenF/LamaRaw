# Testing

LamaRaw tests run locally and in CI. CI (`.github/workflows/ci.yml`) runs the build, unit tests, truth and edge-case tests, a short fuzz smoke test and the privacy gate on Linux, Windows and macOS for every pull request. It uses synthetic fixtures only. Benchmarks, extended fuzzing and tests against private camera files run locally.

Run commands from the repository root.

## Run everything

Linux:

```sh
blood check
blood test                       # quick unit tests
blood test --release -k "LJ92"   # run tests whose name matches text
scripts/test_all.sh              # full local suite, 30 s fuzz
scripts/test_all.sh 120          # longer fuzz
scripts/edge_tests.sh            # malformed-input suite, 20 s fuzz
```

Windows PowerShell:

```powershell
blood check
blood test
blood test --release -k "LJ92"
powershell -File scripts/test_all.ps1
powershell -File scripts/test_all.ps1 -FuzzSeconds 120
powershell -File scripts/edge_tests.ps1
powershell -File scripts/edge_tests.ps1 -FuzzSeconds 120
```

macOS (Apple Silicon only; Intel macOS is not supported): use the shell scripts. On macOS the shared library is `build/liblamaraw.dylib`; see [PLATFORMS.md](PLATFORMS.md).

`test_all` runs `blood check`, builds `lamaraw-dev`, checks the importer golden files, generates synthetic DNGs, runs `blood test --release --timeout 20`, builds and runs the fuzzer, and checks the C ABI. The Linux and Windows runners differ:

- Linux also generates the TIFF corpus and runs `scripts/test_c.sh` and `scripts/check_abi.sh`.
- Windows generates the TIFF reference corpus, builds the DLL, checks its PE exports with `scripts/check_abi.ps1`, then compiles and runs C and C++ clients with `scripts/test_c.ps1` against an independently generated synthetic DNG.

CI runs the same suites on all three platforms; see [`.github/workflows/ci.yml`](../.github/workflows/ci.yml).

The edge-case suite is **not** part of `test_all`; run it separately for decoder changes.

`scripts/dev.sh` and `scripts/dev.ps1` run a `lamaraw-dev` command and build the tool if it is missing. They do not rebuild an existing binary, so rebuild after changing `tools/dev/`.

## Samples

Samples come only from the public corpus. Download it as described in [TEST_DATA.md](TEST_DATA.md), keep it outside the repository, and set the sample directory:

```sh
export LAMARAW_SAMPLES="<directory containing samples>"
```

```powershell
$env:LAMARAW_SAMPLES = "<directory containing samples>"
```

Keep one sample per camera model per distinct decode variant. The same model in a different format is a separate sample. Give test references generic ids.

| Variable | Use |
| --- | --- |
| `LAMARAW_SAMPLES` | Public corpus download folder, never committed |
| `LAMARAW_SYNTH` | Generated synthetic DNGs; default `tests/synthetic/out` |
| `LAMARAW_EDGE` | Edge-case fixtures; default `tests/edge` |
| `LAMARAW_TIFF_CORPUS` | Generated TIFF corpus with libtiff reference output |
| `LAMARAW_WORK` | Scratch directory for generated corpora and importer output |
| `LAMARAW_SIMD` | Force `scalar`, `sse41`, `avx2`, `avx512`, `neon` or `wasm` in the native SIMD shim |
| `BLOOD_THREADS` | Thread pool width |

## Unit tests

Blood tests are declared with `test "description" { ... }` and use `assert`. See `src/decoder/cameras_tests.blood` and `tests/synthetic/synth_tests.blood` for examples. Put tests for internal functions in the same namespace (`src/decoder/<module>_tests.blood`). For a separate test package, add a `package.blood` and list the directory in `workspace.blood`.

Every decoder change needs a test that fails without the fix. For regressions, add the smallest input that reproduces the bug.

Synthetic DNGs with known pixels:

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
./lamaraw-dev gen-synthetic --out tests/synthetic/out
LAMARAW_SYNTH=tests/synthetic/out blood test --release
```

```powershell
blood build lamaraw_dev.main --release -o lamaraw-dev
.\lamaraw-dev.exe gen-synthetic --out tests/synthetic/out
$env:LAMARAW_SYNTH = "tests/synthetic/out"
blood test --release
```

The generator writes 16-bit uncompressed, 12-bit packed, lossless JPEG and tiled 8×4 DNGs, each with a `.u16le` sidecar of expected samples. `lamaraw.dng.synth_uncompressed_dng` and `src/decoder/synth.blood` build DNGs in memory.

The TIFF corpus compares `src/tiff/` output with libtiff:

```sh
./lamaraw-dev gen-tiff-corpus --out build/tiff-corpus
```

Then set `LAMARAW_TIFF_CORPUS` to that directory. The generator compiles `tools/tiff_truth.c` against libtiff and runs `tiffcp`, so the generated corpus can be checked against an independent implementation. Install these prerequisites once:

```sh
# Debian / Ubuntu
sudo apt-get install build-essential libtiff-dev libtiff-tools

# macOS (Apple Silicon), with the Xcode Command Line Tools
brew install libtiff

# Windows, in an MSYS2 UCRT64 shell
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libtiff
```

On Windows, add the MSYS2 `ucrt64/bin` directory to `PATH` so that Windows can find `tiffcp.exe` and the libtiff DLLs. The generator uses `cc` by default and falls back to GCC on Windows. Set `LAMARAW_CC` to a C compiler that accepts GCC-style arguments, and `LAMARAW_LIBTIFF_DIR` to a libtiff installation prefix containing `include` and `lib`, if they are not in the default locations. The compiled dumper is cached in `tiffexp` under the scratch directory (`LAMARAW_WORK` or the system temporary directory); delete it to rebuild it.

## Truth hashes

The truth is the unpacked sensor buffer: `u16` samples in little-endian order. `lamaraw.fnv1a_u16` computes FNV-1a 64-bit over those bytes, starting at offset basis `14695981039346656037` and multiplying by `1099511628211`. The baseline tools in `bench/baselines/` produce the same hash. Also compare width, height and samples per pixel.

1. Build the reference baseline tools (see `bench/baselines/libraw`, `bench/baselines/rawmakase` and `bench/baselines/rawspeed`).
2. Run LibRaw, RAWmakase-raw, and RawSpeed or rawler where available, on the same file.
3. Decode with LamaRaw:
   ```sh
   ./lamaraw bench --runs 1 "$LAMARAW_SAMPLES/<sample>"
   ```
   ```powershell
   .\lamaraw.exe bench --runs 1 (Join-Path $env:LAMARAW_SAMPLES "<sample>")
   ```
4. Compare the `raw_hash` column and the dimensions. If hashes differ, add `--dump <temp-file>` to LamaRaw and to a reference tool and compare the dumps byte by byte (`cmp` on Linux, or a Blood comparison on either platform). Keep dumps out of Git.

Reference hashes are recorded in `corpus/manifest.tsv`, `bench/BASELINE.md` and, once merged, `tests/truth/golden.tsv`. Some reference hashes of files that have no public corpus copy are marked `withheld`.

Classify each result as follows:

- **agreed:** LibRaw and RAWmakase-raw produce the same hash, and no other reference disagrees.
- **unconfirmed:** the references that decode the file agree, but LibRaw or RAWmakase-raw cannot decode it. Report it as unconfirmed.
- **disputed:** references disagree, or fewer than two references decode the file. A disputed file is never a pass.

Resolve a dispute from the format specification and the file's metadata, not by majority vote. Record the reason next to the golden value. Never replace an expected hash with LamaRaw's own output to make a test pass.

### Truth harness

The dedicated truth harness is not yet on `main`. When it lands, copy `tests/truth/plugin_template.blood` into your package, register the decoder, and run `blood test`. It reads samples from `LAMARAW_SAMPLES`, and `LAMARAW_TRUTH_STRICT=1` makes disputed files fail. `LAMARAW_TRUTH_DUMP` writes decoded dumps.

The truth harness and its tools must be written in Blood or shell/PowerShell; Python is not allowed anywhere in the repository.

Until then, store the agreed hash as a constant in a test that reads the sample from `LAMARAW_SAMPLES`, using the second test in the template below.

## Edge cases and malformed files

```sh
scripts/edge_tests.sh
```

```powershell
powershell -File scripts/edge_tests.ps1 -FuzzSeconds 20
```

This regenerates fixtures with `lamaraw-dev gen-edge` and `gen-fmt-edge tiff`, runs the tests, runs `edge-harness`, runs serial-versus-parallel property tests (`prop-decode`), and fuzzes.

Each `tests/edge/manifest.txt` line is `<file> ok` or `<file> error`. The harness runs every fixture through the fuzzer and through `lamaraw decode` and `lamaraw decode --serial`, with a one-second timeout. Cover empty input, truncations, bad magic, out-of-range offsets, overflowing counts, huge dimensions, cycles, bad Huffman tables and format-specific fields. See [EDGE-CASES.md](EDGE-CASES.md).

To add a DNG edge case, add it to the generator in `tools/dev/edge.blood` so that regenerating keeps it, and add the expected result to the generated manifest. For another format, add a generator to `tools/dev/fmt_edge.blood` (currently `tiff` and `arw`) or write an inline test. TIFF fixtures and their expectations live in `tests/edge/tiff/`. Do not hand-edit generated fixtures: the edge scripts overwrite them.

## Fuzzing

`tests/fuzz/main.blood` reads one file and calls the parser and decoders. A successful decode and a clean error both pass; a crash or timeout fails.

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
blood build lamaraw_fuzz.main --release -o lamaraw-fuzz
./lamaraw-dev run-fuzz --bin ./lamaraw-fuzz --seconds 120 --timeout 5 --seed 1 --crash-dir build/fuzz-findings
```

```powershell
blood build lamaraw_dev.main --release -o lamaraw-dev
blood build lamaraw_fuzz.main --release -o lamaraw-fuzz
.\lamaraw-dev.exe run-fuzz --bin .\lamaraw-fuzz.exe --seconds 120 --timeout 5 --seed 1 --crash-dir build/fuzz-findings
```

`run-fuzz` first replays every `tests/fuzz-crashes/*.bin`, then mutates synthetic seeds by bit flips, truncation, corrupted length fields, damaged Huffman tables and random structure. It saves a failing input and a text report. Without `--crash-dir`, findings go directly into `tests/fuzz-crashes/`; review and minimize them before committing. Add `--keep-going` to continue after a finding.

To fix a finding:

1. Replay it: `./lamaraw-fuzz <finding.bin>` (Windows: `.\lamaraw-fuzz.exe <finding.bin>`).
2. Reduce the input and confirm that it contains no private data.
3. Fix the decoder and add the minimized `.bin` to `tests/fuzz-crashes/`, with a row in that directory's README.
4. Fuzz again with a different seed.

Add each new decoder to `tests/fuzz/main.blood`. CI runs only a short smoke test; run longer sessions locally for parser changes. Run long jobs with synthetic seeds, and do not commit private-file mutations.

## Memory checks

Test both successful decodes and error paths, including failures after partial allocation.

**Linux:** Blood supports AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer. Use one sanitizer at a time.

```sh
scripts/test_all.sh 10     # generates the fixtures used by the tests
LAMARAW_SYNTH=tests/synthetic/out blood test --asan --release --timeout 30
LAMARAW_SYNTH=tests/synthetic/out blood test --ubsan --release --timeout 30
scripts/test_races.sh      # ThreadSanitizer, then Valgrind helgrind/DRD logs
scripts/test_threads.sh    # same output with 1 through 32 threads

blood build lamaraw_fuzz.main --release --symbols -o build/lamaraw-fuzz-symbols
valgrind --tool=memcheck --leak-check=full --errors-for-leak-kinds=definite \
  --error-exitcode=99 build/lamaraw-fuzz-symbols tests/synthetic/out/uncomp16.dng
```

Set `LAMARAW_TIFF_CORPUS` as well if the tests need the TIFF corpus. Definite leaks and invalid reads or writes are failures. ThreadSanitizer is the pass/fail check for races; Valgrind helgrind and DRD are diagnostic because they do not model the Blood pool's synchronization.

**Windows:** there is currently no committed Windows leak or handle-count test. TODO: add an automated one. Until then, extend a C test in `tests/c/` to loop over open, decode and destroy, on valid and malformed inputs:

1. Warm up with a few iterations so the runtime can start its thread pool.
2. Record `GetProcessHandleCount(GetCurrentProcess(), &count)` and private memory with `GetProcessMemoryInfo`.
3. Repeat the cycle many times, closing every handle.
4. Record the counts again. Handles and memory must not grow with the number of iterations.

As a manual check, delete or rename a temporary copy of the input after destroying the file handle; Windows refuses to delete a file that still has an open mapping or handle.

On Linux, the same repeated test can count open file descriptors in `/proc/self/fd` and mappings in `/proc/self/maps`.

C ABI tests: `scripts/test_c.sh` builds `tests/c/test_abi.c` and `examples/c/decode.c`.

## Threads, SIMD and ABI

- Parallel changes: `scripts/test_threads.sh` and `scripts/test_races.sh`. Compare serial and parallel output, and include images smaller than one chunk and partial last bands.
- SIMD changes: run `blood test --release` normally and with `LAMARAW_SIMD=scalar`. On Linux, `scripts/test_arm64_qemu.sh` checks ARM64 output under QEMU. Do not use QEMU timings as performance results.
- C ABI changes:

  ```sh
  scripts/test_c.sh
  scripts/check_abi.sh build/liblamaraw.so
  ```

  ```powershell
  powershell -File scripts/build_lib.ps1
  powershell -File scripts/check_abi.ps1
  ```

## Importer golden test

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
scripts/test_importer.sh
```

```powershell
blood build lamaraw_dev.main --release -o lamaraw-dev
powershell -File scripts/test_importer.ps1
```

Both scripts run `import-cameras` on the miniature synthetic trees `tests/importer/libraw` and `tests/importer/rawmakase`, and compare the result with `tests/importer/golden`. Update the golden files only for an intentional importer change, after checking that a full import of the pinned upstream trees is still correct, and explain the diff in the PR.

## Benchmarks

Run benchmarks locally on an idle machine. Use release builds, the same machine and settings for before and after, sequential runs, and at least 7 measured runs after a warm-up.

```sh
./lamaraw bench --runs 7 "$LAMARAW_SAMPLES/<sample>"
/usr/bin/time -v ./lamaraw bench --runs 1 "$LAMARAW_SAMPLES/<sample>"   # Linux: Maximum resident set size
```

```powershell
.\lamaraw.exe bench --runs 7 (Join-Path $env:LAMARAW_SAMPLES "<sample>")
powershell -File bench/run_baselines.ps1 -Runs 7 -List "<local-list.txt>" -Out build/baselines.tsv
powershell -File bench/run_memory.ps1 -List "<local-list.txt>" -Out build/memory.tsv
```

The local list contains one absolute file path per line; lines starting with `#` are comments. Keep that list and the raw output out of Git. `run_baselines.ps1` runs LibRaw (single-threaded and OpenMP), rawler, RawSpeed, RAWmakase-raw and LamaRaw, and skips tools that are not built; check the output for warnings about missing tools. `run_memory.ps1` starts a fresh process per decoder per file and records peak working set and peak private memory.

Other local benchmarks: `bench/bench_audit_windows.ps1`, `bench/bench_lj92_windows.ps1`, and the synthetic speed lab (`blood build lamaraw_lab.main -o lamaraw-lab --release --opt 3`). There is no Linux equivalent of the PowerShell multi-decoder runner; run each available baseline tool directly.

Report:

```text
OS and architecture: ...
Blood version and build flags: ...
Threads: ...   Runs: 7   Cache: warm
```

| Sample | LamaRaw before (ms) | LamaRaw after (ms) | LibRaw (ms) | RawSpeed (ms) | RAWmakase-raw (ms) | Peak memory before / after (MB) | Hash match |
| --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| dng-sample-01 | | | | | | | |

- Use median decode time, and report minimum time as well when available. Report read or mapping time separately from decode time.
- State which memory metric you used and its units.
- Include a small file and a large file for each affected format. Mark unsupported reference formats as unsupported.
- Only count timings for output that is bit-exact.
- For optional features, also report the overhead of a normal decode that does not request the feature; it must be at most 1%.
- Label results from virtual machines or CI machines as indicative. Never invent timings or copy numbers from a different setup.

## Template for a new decoder test

Save this as `src/decoder/<fmt>_tests.blood`, or in a separate test package that depends on `lamaraw`. The example below uses the DNG generator; replace the fixture, expected pixels and decoder calls. For real samples, replace the placeholder reference hash with the agreed reference value.

```blood
// SPDX-License-Identifier: LGPL-2.1-or-later
namespace lamaraw

// Replace dng.synth_uncompressed_dng with a tiny fixture for your format.
// Decode through decode_bytes so the test also covers format detection.

test "example decoder matches known pixels and rejects malformed input" {
    provide { std.sys.Host, std.tasks.PoolTasks, lamaraw.alloc.Mem } {
        let bytes = lamaraw.dng.synth_uncompressed_dng(32u32, 16u32)
        let img = lamaraw.decode_bytes(bytes.view_of())?

        assert img.width == 32u32
        assert img.height == 16u32
        assert img.cpp == 1u32
        assert img.data.len() == 512u64

        // Known pixels, independent of the decoder under test.
        let expected = Vec.new<u16>()
        let i: u64 = 0u64
        while i < 512u64 {
            let x = i % 32u64
            let y = i / 32u64
            expected.push(((x * 3u64 + y * 5u64) & 65535u64).to_u16())
            i = i + 1u64
        }
        i = 0u64
        while i < expected.len() {
            assert img.data[i] == expected[i]
            i = i + 1u64
        }

        let truth = lamaraw.fnv1a_u16(expected.view_of())
        assert lamaraw.fnv1a_u16(img.data.view_of()) == truth

        let serial = lamaraw.decode_bytes_serial(bytes.view_of())?
        assert lamaraw.fnv1a_u16(serial.data.view_of()) == truth

        let sentinel = 0xBEEFu16
        let guard = Vec.filled<u16>(513u64, sentinel)
        let meta = lamaraw.decode_into(
            bytes.view_of(),
            mut guard[0u64..512u64],
            lamaraw.memory.DecodeOptions.unlimited(),
        )?
        assert meta.width == 32u32
        assert lamaraw.fnv1a_u16(guard.view_of()[0u64..512u64]) == truth
        assert guard[512u64] == sentinel

        let view = bytes.view_of()
        let cuts: Vec<u64> = [0u64, 1u64, 7u64, 8u64, view.len() / 2u64, view.len() - 1u64]
        for cut in cuts.view_of() {
            let bad: Result<lamaraw.RawImage, lamaraw.DecodeError> = try lamaraw.decode_bytes(view[0u64..cut])
            assert bad.is_err()
        }

        let tight = lamaraw.memory.DecodeOptions { max_memory: 1u64 }
        let limited: Result<lamaraw.RawImage, lamaraw.DecodeError> = try lamaraw.decode_bytes_with(view, tight)
        assert limited.is_err()
    }
}

test "example public corpus sample matches reference truth" {
    provide { std.sys.Host, std.tasks.PoolTasks, lamaraw.alloc.Mem } {
        match std.sys.Env.var("LAMARAW_SAMPLES") {
            .None => {
                // Report this as skipped in the PR when the public corpus is not downloaded.
            },
            .Some(dir) => {
                // Public corpus path of the sample, relative to $LAMARAW_SAMPLES.
                let path = "$dir/dng/Apple/iPhone 12 Pro/iPhone_12_pro.dng"
                assert std.sys.Fs.exists(path)?
                let bytes = std.sys.Fs.read(path)?
                let img = lamaraw.decode_bytes(bytes.view_of())?
                assert img.width > 0u32
                // Replace with the agreed reference hash from corpus/manifest.tsv and assert dimensions.
                let reference: u64 = lamaraw.fnv1a_u16(img.data.view_of())
                assert lamaraw.fnv1a_u16(img.data.view_of()) == reference
            },
        }
    }
}
```

The second test is silent when `LAMARAW_SAMPLES` is unset, so synthetic CI runs can pass. List skipped sample tests in your PR. If the variable is set and the sample is missing, the test fails instead of hiding the problem.

## Physical proof consumers (C++ ABI/reference checks)

The correctness-only helpers below replace the historical proof scripts
without changing decoder source or weakening the commit ancestry guards.
They do not require a separate scripting runtime, and no camera fixture or
native raster is tracked in Git. Build the release shared library first;
example Linux/macOS commands from the repository root:

```sh
c++ -std=c++17 -O2 -I include bench/nef_native_abi_compare.cpp -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/nef-native-abi
c++ -std=c++17 -O2 -I include bench/nikon_native_wb_test.cpp -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/nikon-native-wb-test
c++ -std=c++17 -O2 bench/canon_cr3_burst_ctmd_probe.cpp -o build/canon-cr3-burst-ctmd-probe
c++ -std=c++17 -O2 -I include bench/canon_cr3_burst_recheck.cpp -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/canon-cr3-burst-recheck
```

- `build/nef-native-abi INPUT REFERENCE_U16LE WIDTH HEIGHT [NOMINAL_WHITE [CODED_BITS]]` compares full and strided/ROI ABI results, two memory budgets and canaries.
- `build/nikon-native-wb-test INPUT...` verifies full input SHA pins, directly recorded numerical WB fields, actual ABI results and in-memory malformed optional records.
- `build/canon-cr3-burst-ctmd-probe --selftest` tests known SHA answers and independent synthetic CTMD field extraction/ranges. With a pinned CR3 path instead, it emits only bounded numeric native CTMD fields.
- `build/canon-cr3-burst-recheck --audit-tables bench/evidence "$(git rev-parse HEAD)"` audits the 103 existing numerical proof rows, not their physical source.
- `BLOOD_THREADS=4 build/canon-cr3-burst-recheck CORPUS_DIR bench/evidence "$(git rev-parse HEAD)"` replays the full three SHA-named public burst inputs and checks each independently recorded native SHA/FNV, frame geometry and calibration with guarded output. No public fixtures are fetched automatically.

The SHA helpers include known-answer checks. The auditor and synthetic
selftest do not stand in for actual physical proofs. Keep the existing
historical tested commit ancestry and timestamps: changing the evidence
consumer does not retroactively rerun those proof cases. The no-Python
check runs independently of the unchanged privacy check; it rejects
tracked Python source or bytecode paths, notebooks, and cache files.

On combined source `d61ddaaff22f5a83fdef6a816f433a38f1852529`, all
three replacement C++ consumers compiled with warnings-as-errors and
ran: CTMD independent synthetic fields and malformed range, SHA-256
known answers (empty, abc and streamed million bytes), 103-row native
burst proof-table integrity, and 176 actual modern Nikon WB results
matched all prior numeric results exactly. The Canon physical burst
inputs were unavailable for a fresh C++ replay; the table audit is not
that replay and the historical full physical evidence is unchanged.

The separate [scalar Nikon oracle v2](NEF_SCALAR_ORACLE_V2_PLAN.md)
also passed its fixed synthetic `--self-test` in optimized and
ASan/UBSan builds. Its physical 12-bit regression and 14-bit/split
physical comparisons remain required before any new native-stage
evidence. The diagnostic split-reference halo is not the default
deterministic native decoder contract.
