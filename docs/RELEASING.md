# Versioning, ABI, and releases

GitHub Actions run CI on every pull request (`.github/workflows/ci.yml`). Pushing a `vX.Y.Z` tag runs `.github/workflows/release.yml`, which builds and publishes release packages with checksums and build provenance. The same builds and tests can also run from the local scripts.

## Semantic versions

- Library / Blood packages: `0.2.0` (`lamaraw.version()`).
- C ABI: `LAMARAW_ABI_VERSION = 1`. The ABI version changes only when a
  released C signature or error code meaning breaks.
- Camera data: `db_build` in the RBCD v2 header. Data releases do not bump
  the library ABI.

Before 1.0, a minor bump may add API. Patch bumps fix bugs and add cameras
to the built-in table.

## Compatibility rules

- C structs that cross the ABI start with `size`. New fields append.
- New C functions may be added. Existing symbols keep their names and
  argument lists for the life of ABI 1.
- Error codes 0–12 are frozen for ABI 1.
- Blood `DecodeError` variants may gain messages; integer codes stay stable.

## Deprecation

1. Mark the Blood function or C symbol deprecated in `docs/API.md` and
   `CHANGELOG.md`.
2. Keep the old entry for at least one minor release.
3. Remove it only on an ABI bump, with a note in `docs/RELEASING.md`.

## ABI check

```sh
scripts/build_lib.sh
scripts/check_abi.sh build/liblamaraw.so
```

The script fails if any required `lamaraw_*` symbol is missing.

## Changelog

See [CHANGELOG.md](../CHANGELOG.md).

## Local release checklist

1. `blood check` and `blood test --release`
2. `scripts/test_c.sh`
3. `scripts/check_abi.sh build/liblamaraw.so`
4. Optional short fuzz: `scripts/test_all.sh 30`
5. Tag the library (`v0.2.0`) separately from a camera-data tag
   (`cameras-YYYYMMDD` / `db_build`)

Never commit sample RAW files. Tests read public samples only from `$LAMARAW_SAMPLES` ([TEST_DATA.md](TEST_DATA.md)).

LamaRaw ships dynamically linked (shared) libraries only: `liblamaraw.so` on Linux, `liblamaraw.dylib` on macOS, and `lamaraw.dll` with its import library on Windows. Static libraries are not built or released. Supported platforms are Linux x64, Linux arm64, Windows x64 and macOS Apple Silicon.

## What Blood 0.0.28 can ship today

| Artifact | Status |
| --- | --- |
| Linux x86-64 `.so` | Works (`scripts/build_lib.sh`) |
| Linux arm64 | Blood supports the target; this VM did not cross-build it |
| Windows x64 `.dll` (plus its import library) | Blood Windows support is experimental; needs `lld-link` |
| Windows ARM64 | Not demonstrated on Blood 0.0.28 here |
| macOS arm64 `.dylib` | Blood supports Darwin arm64 hosts |
| macOS Intel | Not supported |
| Android ARM64 | Experimental [CI cross-build](ANDROID.md); no device/runtime validation or release packages |
| iOS | [Static-only compiler target](PLATFORMS.md#ios-feasibility-not-a-supported-build); no verified SDK build or release package |

## Packaging plan

- **pkg-config:** `src/cabi/support/lamaraw.pc.in`
- **vcpkg / Conan:** wrap the local `scripts/build_lib.sh` artifacts; both
  consume the C ABI. Feasible once tagged binaries exist.
- **crates.io:** a Rust crate should bind `include/lamaraw.h` (or `libloading`).
  No crate is published from this tree yet.
- **Language bindings:** C ABI only. C++, C#, Swift, Go, and Java bind
  `lamaraw.h` themselves.

Python bindings and PyPI wheels are out of scope.
