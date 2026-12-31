# Engineering standards

These rules apply to every change to LamaRaw, from people and from AI agents.

## 1. Priorities

1. **Correctness and bit-exactness.** Decoded sensor data must match the reference exactly: every sample, the dimensions and the samples-per-pixel count.
2. **Speed.** Make decoding as fast as possible, especially for large files.
3. **Memory.** Keep peak memory as close as possible to mapped input plus output plus bounded scratch space.

A faster or smaller decoder that changes output bits is a regression. Prefer the lower-memory design when two correct designs are similarly fast; report both speed and memory whenever one trades against the other.

LamaRaw decodes only. It does not demosaic or render. Support the cameras covered by LibRaw and RawSpeed, and keep the library usable by large applications.

## 2. Tooling and CI

- **No Python anywhere**, including developer tools, generators, benchmarks and CI. Write developer tools in Blood (`tools/dev/`), with shell scripts for Linux/macOS and PowerShell for Windows.
- CI (`.github/workflows/ci.yml`) runs build, unit, truth and edge-case tests, a short fuzz smoke test and the privacy gate on Linux, Windows and macOS, plus an independent Android ARM64 cross-build, for every pull request. `.github/workflows/release.yml` builds releases for those platforms when a maintainer pushes a `vX.Y.Z` tag.
- Benchmarks, extended fuzzing and private-corpus validation run locally. Shared runners are too noisy for benchmarks, and private samples must never be uploaded.
- Workflows use read-only permissions by default, pin third-party actions to full commit SHAs, and never expose secrets to pull-request code. Use `pull_request`, not `pull_request_target`, for contributions.
- Every local runner should remain usable without CI. Keep a Windows PowerShell and a Unix shell entry point for shared test suites.

## 3. Performance

- **One portable SIMD source per kernel.** Use Blood or the portable Clang/GCC vector extensions in `src/native/lr_simd_kernels.h`. Per-ISA translation units only set the vector width and include that header. No hand-written per-ISA intrinsics. Keep a scalar path, and test that every available ISA gives identical output ([SIMD.md](SIMD.md)).
- **Cache-aware design.** Process data in order, finish as much work as possible while a tile or row is in cache, and reuse per-worker scratch. Pre-slice buffers in hot loops after validating their bounds. Avoid allocations, extra passes and false sharing between workers in hot paths.
- **Multi-core.** Split independent tiles, strips or row bands with `std.tasks` (`par_for`, `par_for_chunks_mut`). A chunk index is a chunk number, not a sample offset. Give each worker its own scratch and a disjoint output range. Reject zero-sized chunks. No global mutable decode state.
- **Zero-copy.** Memory-map input read-only and parse directly from the mapping or from the caller's byte view. Decode straight into the final output, and support caller-owned buffers through `decode_into` and `decode_into_strided`. Do not add full-frame copies. Any unavoidable copy must have a documented reason. TODO: decide how callers are protected when a mapped file is truncated during decoding; some existing paths copy the mapping first to avoid this fault.
- **Measure.** Profile with `scripts/profile_windows.ps1` or `scripts/profile_windows.sh`, and review [BLOOD-CODEGEN.md](BLOOD-CODEGEN.md) and [blood-issues.md](blood-issues.md). Benchmark only release builds.

### Performance gate

Optional new features, such as crop and EXIF metadata, must be **lazy**: parse them only when the caller asks. A new feature must not increase normal decode time by more than **1%**. Show before/after measurements in the PR for a decode that does not request the feature. TODO: no automated performance gate exists in the repository yet; reviewers currently check the reported numbers.

## 4. Memory use

- Budget every decode before allocating. `src/decoder/memory.blood` estimates output (`width * height * cpp * 2` bytes) plus 2 MiB of base scratch and 256 KiB per worker. Honor the caller's `max_memory` and fail with `Limit` when the budget is exceeded.
- Use demand-zero allocation for large outputs (`src/decoder/alloc.blood`) where appropriate, and make sure a successful decode writes every output sample.
- Report peak memory with performance results: peak working set and peak private memory on Windows (`bench/run_memory.ps1`), peak RSS on Linux. See [TESTING.md](TESTING.md).

## 5. Memory safety

- **Every input file is untrusted**, as is every runtime camera table.
- Bounds-check each read and write derived from input. Check offsets and lengths without overflow (`lamaraw.limits.range_ok`) and compute sizes with checked arithmetic (`lamaraw.limits.mul`, `add`, `lamaraw.memory.output_bytes`) before allocating.
- **Malformed files fail cleanly** with `lamaraw.DecodeError` or a mapped C error code. They must not crash, hang, exhaust memory or return a partial image. Bound loops over attacker-controlled structures and detect cycles.
- **No use-after-free, double free, data race or undefined behavior.** Views (`[T]`, `ReadMap.view_of()`) do not keep their owner alive. Wait for all workers before releasing buffers. Use explicit byte loads or `memcpy` for unaligned data and non-native byte orders.
- **Close resources on every path:** success, error and early return. Close mappings with `ReadMap.close`, release allocator buffers with `Samples.close`, and destroy C handles with `lamaraw_file_destroy` / `lamaraw_context_destroy`. Each owned resource is released exactly once.
- Keep unsafe and FFI code small and document the invariant that makes it safe. Do not use `@overflow(wrap)` to hide overflow in size or offset calculations from untrusted input.

## 6. Public API and ABI

The Blood API (`lamaraw`, `lamaraw.api`) and the C ABI (`include/lamaraw.h`) are public. Details: [API.md](API.md), [RELEASING.md](RELEASING.md).

- Use semantic versioning. Before 1.0, minor versions may add API; patch versions fix bugs and add cameras.
- Existing C symbols keep their names, argument lists and meaning within an ABI version. New functions may be added. C structs crossing the ABI start with `size`; append new fields and keep existing ones.
- Error codes 0–12 are frozen for ABI 1. C handles remain opaque.
- To remove a public entry, mark it deprecated in [API.md](API.md) and [CHANGELOG.md](../CHANGELOG.md), keep it for at least one minor release, and remove it only with an ABI version bump.
- Camera-data releases use `db_build` and do not change the library ABI.
- Run the ABI checks for any C-facing change. They verify that required symbols are exported; they do not compare full signatures, so review the header diff as well.

## 7. Privacy

- Never commit user photos, RAW samples, dumps of decoded samples, local paths, email addresses, original photo filenames, machine names, camera serial numbers or other personal data. This applies to source, tests, fixtures, docs, benchmark results and commit messages.
- Keep samples outside the repository and locate them only through `$LAMARAW_SAMPLES`. Do not add fallback paths to specific machines. Store samples under generic labels and commit only generic ids, camera models and hashes.
- Commit only tiny synthetic fixtures. Put generated files and benchmark output in ignored directories.
- Check `git status`, `git diff --cached` and `git log` for the full outgoing range before every push. CI runs the privacy gate as well.
- Required third-party license notices stay; preserve them unchanged in ported files.

## 8. Camera data

`cameras/src/*.toml` is the only camera-data source. Every value has an origin (`libraw`, `rawmakase` or `measured`). Regenerate `cameras/cameras.rbcd` with `lamaraw-dev compile-cameras`. Never import RawSpeed `cameras.xml` (CC-BY-SA 3.0). See [CONTRIBUTING.md](../CONTRIBUTING.md).

## 9. Style and naming

- Every source file starts with the license header, followed by any upstream notices:

  ```blood
  // SPDX-License-Identifier: LGPL-2.1-or-later
  ```

  Add the copyright line used by neighboring files. Ported files add the upstream copyright and license on the following lines.
- Use LF line endings (`.gitattributes`) and four-space indentation.
- File names are lowercase snake_case. Unit tests live next to the code as `<module>_tests.blood`, or in a `tests/` package.
- Namespaces follow the module: `lamaraw`, `lamaraw.dng`, `lamaraw.limits`. Other packages use underscores: `lamaraw_cli`, `lamaraw_dev`.
- Functions, variables and fields: `snake_case`. Types and enum variants: `PascalCase`. Constants: `UPPER_SNAKE_CASE`. C exports: `lamaraw_*`; C macros: `LAMARAW_*`. Environment variables: `LAMARAW_*`.
- Use `pub` for exported items and `priv` for internal helpers. Document public APIs with `///` comments.
- `let` declares a mutable binding. Do not use `as` casts; use conversions such as `.to_u16()`. Put `mut` before the parameter name. Suffix numeric literals with their type (`0u64`, `8u32`). Interpolate strings with `$name` or `${expr}`.
- Public decode entry points fail with `lamaraw.DecodeError`; map format-specific errors at the API boundary.
- Decoder kernels that intentionally wrap predictor or bit arithmetic use `@overflow(wrap)`.
- Keep functions small enough to test. Benchmark-related changes update the relevant docs in the same PR.

## 10. Evidence and completion criteria

A change is only as verified as its evidence. For each PR:

- Record the exact commit, toolchain, platform, reproducible command, inputs (synthetic or public corpus, with hashes where applicable), expected result, observed result and pass/fail counts.
- Distinguish **implemented** (code exists), **built** (compiler/linker succeeded), **tested** (assertions exercised), **reference-verified** (agreed truth), **runtime-verified** (executed on the target), and **merged** (verified Git ref). Mark skipped, unavailable or unfinished checks explicitly.
- A matching pixel hash alone does not prove metadata parity, format coverage, device behavior or performance. Test metadata fields separately, including malformed and absent metadata, and verify the public API that applications actually call.
- A speed or memory improvement requires before/after evidence on the same machine, input, release configuration, warm/cold cache policy and methodology. Publish no invented numbers or changes to existing benchmark measurements without a new run.
- Imported camera metadata, cross-compilation and synthetic fixtures are useful but cannot stand in for real-camera reference tests or target-device execution.
- Merge only after required checks on the actual PR head pass. Never report full CI success until independently verified on that head. Use the pull request template to record remaining gaps, and keep the support matrix scoped to the evidence.
