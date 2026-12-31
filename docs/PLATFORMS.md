# Platforms and Blood 0.0.28 targets

LamaRaw supports **Linux x64, Linux arm64, Windows x64 and macOS Apple Silicon (arm64)**. Intel macOS is not supported. LamaRaw builds **dynamically linked libraries only** (`liblamaraw.so`, `liblamaraw.dylib`, `lamaraw.dll` with its import library); static libraries are not built or released. The tables below describe what the Blood 0.0.28 compiler can emit, including targets and output kinds that LamaRaw does not support.

This matrix is from Blood 0.0.28 on a Linux x86-64 host (`blood 0.0.28`).
`--emit ir` accepts a target even when a later link needs an SDK that this
machine does not have. Short names and LLVM triples both work unless noted.

## Supported triples

Blood 0.0.28 reports:

```text
macos-arm64, macos-x64, linux-x64, linux-arm64, windows-x64, windows-arm64,
wasm32-unknown, wasm32-wasi, ios-arm64, ios-sim-arm64, maccatalyst-arm64,
tvos-arm64, tvos-sim-arm64, visionos-arm64, visionos-sim-arm64,
watchos-arm64, watchos-sim-arm64, android-arm64
```

plus LLVM triples such as `x86_64-unknown-linux-musl` and
`aarch64-unknown-linux-musl`. `armv7`, `i686`, and `riscv64` are rejected.

Canonical triples used by LamaRaw:

| Short name | Triple | `--emit` (Blood docs) |
| --- | --- | --- |
| `linux-x64` | `x86_64-unknown-linux-gnu` | exe, cdylib, staticlib, dylib, ir |
| `linux-arm64` | `aarch64-unknown-linux-gnu` | exe, cdylib, staticlib, dylib, ir |
| `macos-arm64` | `aarch64-apple-darwin` | exe, cdylib, staticlib, dylib, ir |
| `macos-x64` | `x86_64-apple-darwin` | exe, cdylib, dylib, ir (no staticlib) |
| `windows-x64` | `x86_64-pc-windows-msvc` | exe, cdylib, dylib, ir |
| `windows-arm64` | `aarch64-pc-windows-msvc` | exe, cdylib, dylib, ir |
| `android-arm64` | `aarch64-unknown-linux-android28` | exe, cdylib, dylib, ir (Blood 0.0.28 docs: no staticlib) |
| `wasm32-unknown` | `wasm32-unknown-unknown` | exe, cdylib, ir |
| `wasm32-wasi` | `wasm32-wasip1` | exe, cdylib, ir |
| *(triple)* | `x86_64-unknown-linux-musl` | exe, staticlib, ir |
| *(triple)* | `aarch64-unknown-linux-musl` | exe, staticlib, ir |
| `ios-arm64` | `arm64-apple-ios17.4` | staticlib, ir (needs Xcode SDK) |

The user-facing Android spelling `aarch64-linux-android` is accepted and
normalizes to the API 28 triple.

## Support matrix (this Linux x86-64 VM)

Status key: **builds** = artifact produced; **tests pass** = ran here;
**emulated only** = qemu-aarch64 user-mode; **blocked** = Blood accepted the
target but the link or SDK is missing on this host.

| Target | IR | Library / CLI link | Tests | Notes |
| --- | --- | --- | --- | --- |
| linux-x64 | yes | builds cdylib, staticlib, header, CLI | tests pass | host |
| linux-arm64 | yes | builds cdylib, staticlib, header, CLI | emulated only | qemu hashes match x86; qemu `blood test` native lane is blocked by Blood (`dlopen` of host x86 `libLLVM`) |
| linux-x64 musl | yes | staticlib builds | not run | needs `musl-dev` |
| linux-arm64 musl | yes | blocked | — | needs an aarch64 musl sysroot |
| macos-arm64 | yes | blocked | — | needs Apple SDK / macOS host |
| macos-x64 | yes | blocked | — | needs Apple SDK / macOS host |
| windows-x64 | yes | blocked | — | needs MSVC headers and import libs |
| windows-arm64 | yes | blocked | — | needs MSVC ARM64 headers and import libs |
| android-arm64 | yes | blocked | — | needs Android NDK API 28+ |
| wasm32-wasi / unknown | yes | blocked | — | C shim compile needs a wasm sysroot; Blood IR still emits |
| ios / tvos / watchos / visionos | blocked | — | — | Blood asks for the Xcode SDK |
| armv7 / i686 / wasm32 without SIMD | rejected | — | — | Blood 0.0.28 does not list these triples |

Public library artifacts are built from `lamaraw-cabi` (`--emit cdylib` /
`--emit-header`), which is the C ABI already on `main`. Static libraries are not shipped.

## Android arm64 cross-build (Windows host)

The Android API 28 shared library is now cross-built with Blood 0.0.28 and
Android NDK r28c on Windows. The produced ELF is AArch64 with Android
identification, Bionic dependencies, the stable C ABI and 16 KiB-compatible
LOAD segments. The C ABI consumer also cross-links. Runtime execution on an
ARM64 Android device and packaging into an APK are not yet verified.
See [ANDROID.md](ANDROID.md) for the reproducible build and device smoke test.
The earlier Linux-host matrix above remains historical.

## What still needs real hardware

- Apple Silicon decode timings and a native `macos-arm64` link
- Snapdragon / Windows on ARM timings and a native `windows-arm64` link
- Android device timings
- big.LITTLE thread scaling (`std.tasks.Tasks.width()` follows the host)

qemu-aarch64 is for bit-exact correctness only.

## Build

```sh
scripts/build_all_targets.sh
scripts/test_arm64_qemu.sh
```
