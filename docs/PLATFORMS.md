# Platforms and Blood 0.0.28 targets

LamaRaw supports **Linux x64, Linux arm64, Windows x64 and macOS Apple Silicon (arm64)**. Intel macOS is not supported. Supported LamaRaw library builds are **dynamically linked only** (`liblamaraw.so`, `liblamaraw.dylib`, `lamaraw.dll` with its import library); static libraries are not supported or released (manual feasibility probes are not release artifacts). The tables below describe what the Blood 0.0.28 compiler can emit, including targets and output kinds that LamaRaw does not support.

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
`--emit-header`), which is the C ABI already on `main`. When emitting a header manually, use `scripts/filter_generated_header.sh` (or `.ps1` on Windows) to remove private compiler-generated roots; `include/lamaraw.h` is the supported public header. Static libraries are not shipped.

## Android arm64 cross-build (Windows host)

The Android API 28 shared library is now cross-built with Blood 0.0.28 and
Android NDK r28c on Windows. The produced ELF is AArch64 with Android
identification, Bionic dependencies, the stable C ABI and 16 KiB-compatible
LOAD segments. The C ABI consumer also cross-links. Runtime execution on an
ARM64 Android device and packaging into an APK are not yet verified.
See [ANDROID.md](ANDROID.md) for the reproducible build and device smoke test.
The earlier Linux-host matrix above remains historical.

## iOS feasibility (not a supported build)

Blood 0.0.28's installed compiler and `blood guide ffi` expose
`ios-arm64` and `ios-sim-arm64` static archive targets. Both were probed
on Windows using the actual LamaRaw C ABI package. The observed results:

| Target | Emit | Observed result |
| --- | --- | --- |
| Device and simulator | `cdylib` | Rejected: Apple app targets build static archives only |
| `ios-arm64` | `staticlib`, `ir` | Blocked: no iPhoneOS SDK; requires Xcode or `BLOOD_IOS_SDK` |
| `ios-sim-arm64` | `staticlib`, `ir` | Blocked: no iPhoneSimulator SDK; requires Xcode or `BLOOD_IOS_SIMULATOR_SDK` |

On Linux x64 at merged commit `26f26de`, both static archive probes also exited
with status 1 for the missing corresponding SDK, while both `cdylib` probes
exited with status 1 because Apple application targets are static-only.

No iOS library, simulator run, on-device test, or app integration has been
verified. A macOS arm64 GitHub-hosted runner has Xcode and iOS SDKs available
([runner image inventory](https://github.com/actions/runner-images/blob/main/images/macos/macos-26-arm64-Readme.md)),
but actual compilation with Blood 0.0.28 must be demonstrated before adding
a supported target. The minimum target triple in Blood's documented device
target is iOS 17.4; application compatibility has not been tested.

The opt-in [iOS feasibility workflow](../.github/workflows/ios_feasibility.yml)
can be run manually from GitHub Actions or on pull requests changing the probe workflow, script or platform documentation. It does not run on normal pushes or unrelated pull requests. It
uses the pinned Blood 0.0.28 toolchain and Apple Silicon macOS runner.
Two independent jobs use the actual iPhoneOS and iPhoneSimulator SDKs,
build distinct static archives with generated headers, reject the wrong
Mach-O platform, check the frozen ABI symbols, and link the existing C
synthetic DNG test consumer for each target. The workflow does not upload
static binaries, sign or run an app, alter required CI or change releases.

Reproduce the build and link experiment locally on an Apple Silicon Mac
with Xcode and both SDKs installed:

```sh
sh scripts/build_ios_feasibility.sh ios-arm64
sh scripts/build_ios_feasibility.sh ios-sim-arm64
```

The experiment remains unverified until both jobs succeed on a real macOS
runner. Even a successful build and link would not constitute runtime proof;
the synthetic decode assertions still need to execute in a simulator and
on a real ARM64 device. Apple documents bundling separate slices in an
[XCFramework](https://developer.apple.com/documentation/xcode/creating-a-multiplatform-binary-framework-bundle).
This would require a deliberate exception to LamaRaw's shared-library-only
policy, not simply renaming an archive to a dynamic library. Static linkage
and distribution in an App Store application also require an LGPL compliance
review; no proprietary-app licensing conclusion follows from compiler support.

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
