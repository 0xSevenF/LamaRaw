# Android ARM64 shared library (experimental)

LamaRaw's Android cross-build targets `arm64-v8a` / API 28 using Blood
0.0.28 and an Android NDK r28 or newer. The API floor is the current Blood
`android-arm64` target; it is not an assertion that all Android configurations
have been tested.

## Build on Windows

Install Blood 0.0.28 and the Android NDK, then run:

```powershell
powershell -NoProfile -File scripts/build_android.ps1 -NdkRoot $env:ANDROID_NDK_HOME
```

Set `ANDROID_NDK_HOME` (or pass the installed NDK directory explicitly).
The script selects this NDK only for the build process, builds the release
shared object, validates the architecture, API 28 Android note, Bionic
dependencies, stable ABI exports and 16 KiB LOAD alignment, and links a C ABI
consumer and synthetic DNG generator. It does not install the NDK or package
an app.

Outputs in `build/android/arm64-v8a/`:

- `liblamaraw.so`: AArch64 Android shared library; SONAME `liblamaraw.so`.
- `lamaraw_gen.h`: generated ABI declarations; consumers use `include/lamaraw.h`.
- `test_abi`: cross-linked test using the public C API.
- `gen_uncomp16`: cross-linked synthetic 8 x 4 DNG generator.
- `gen_cr2` and `test_cr2`: cross-linked synthetic CR2 generator and native metadata/ABI consumer; not device-executed.
- `test_cr3_tracks`: cross-linked indexed CR3 ABI consumer; not device-executed.
- `gen_canon_tif` and `test_canon_tif`: cross-linked legacy Canon TIFF RAW synthetic generator and C ABI tests (both full-size layouts); not device-executed.

The equivalent shared-library build on Linux/macOS, with an installed
Android NDK configured for Blood, is:

```sh
mkdir -p build/android/arm64-v8a
BLOOD_CPU=generic blood build lamaraw-cabi --target android-arm64 --emit cdylib \
  --emit-header build/android/arm64-v8a/lamaraw_gen.h \
  -o build/android/arm64-v8a/liblamaraw.so --release --opt 3
sh scripts/filter_generated_header.sh build/android/arm64-v8a/lamaraw_gen.h
```

## GitHub Actions

The **Android ARM64 (API 28)** job in the unified CI workflow
(`.github/workflows/ci.yml`) runs for every pull request and push to main. It runs independently of the desktop matrix. The Windows Server 2025 runner uses the
checksum-pinned Blood 0.0.28 setup and installs NDK r28c (28.2.13676358) via the
Android SDK manager if absent. It runs the unchanged history privacy gate
before building and validates the Android ELF, 16 KiB alignment, public ABI
exports and C consumer cross-link via the same Windows build script.

After a successful run, download the `lamaraw-android-arm64-v8a-api28`
workflow artifact for the shared library, public and generated headers,
cross-linked C/C++ test programs (including Pro70, native float DNG, indexed and reduced CR2, and mixed independent contexts), C API utilities, baked camera metadata, and license. The standalone C++ test executables use the [NDK static libc++ option](https://developer.android.com/ndk/guides/cpp-support); LamaRaw remains dynamically linked. CI does not execute ARM64 Android
binaries or certify APK integration; the device test below remains necessary.

## Runtime smoke test (ARM64 device)

Run only on an authorized, connected ARM64 Android device at API 28+.
Confirm `adb shell getprop ro.product.cpu.abi` reports `arm64-v8a` and
`adb shell getprop ro.build.version.sdk` is at least 28. When more than one
device is connected, select one using `adb -s SERIAL ...`.

Create a unique scratch directory with `adb shell mktemp -d /data/local/tmp/lamaraw.XXXXXX`.
Set `$remote` to the returned path. The files here are only the built library,
test executables and checked-in camera metadata database; the test generates
its own synthetic input on-device.

```powershell
adb shell "mkdir -p $remote/cameras $remote/tests/synthetic/out"
adb push build/android/arm64-v8a/liblamaraw.so "$remote/"
adb push build/android/arm64-v8a/gen_uncomp16 "$remote/"
adb push build/android/arm64-v8a/test_abi "$remote/"
adb push build/android/arm64-v8a/test_cr3_tracks "$remote/"
adb push build/android/arm64-v8a/test_pro70 "$remote/"
adb push build/android/arm64-v8a/test_dng_float "$remote/"
adb push build/android/arm64-v8a/test_cr2_indexed "$remote/"
adb push build/android/arm64-v8a/test_cr2_reduced "$remote/"
adb push build/android/arm64-v8a/test_mixed_context_threads "$remote/"
adb push cameras/cameras.rbcd "$remote/cameras/"
adb shell "cd $remote && chmod +x gen_uncomp16 test_abi test_cr3_tracks test_pro70 test_dng_float && ./gen_uncomp16 && LD_LIBRARY_PATH=. ./test_abi && LD_LIBRARY_PATH=. ./test_cr3_tracks && LD_LIBRARY_PATH=. ./test_pro70 && LD_LIBRARY_PATH=. ./test_dng_float"
adb shell "cd $remote && chmod +x test_cr2_indexed test_cr2_reduced test_mixed_context_threads && LD_LIBRARY_PATH=. ./test_cr2_indexed && LD_LIBRARY_PATH=. ./test_cr2_reduced && LD_LIBRARY_PATH=. ./test_mixed_context_threads"
```

Expected exit code 0 and summary `c abi tests: ok`. No RAW photos are needed.
This command has not yet been run on an actual device.

## Application integration

Package the shared object under the application's `arm64-v8a` ABI (for example,
an Android JNI/CMake imported library). Compile the public C header and
`src/cabi/support/lamaraw_util.c` with the application's native bridge. Ship
`cameras/cameras.rbcd` as data and load its bytes via
`lamaraw_context_load_baked`; relying on the process working directory is
not appropriate for APK assets.

The cross-build has 16 KiB-compatible ELF segments; the APK/AAB must also
preserve compatible native-library alignment, and device testing is still
required. Android support is experimental, not yet a guaranteed release
platform. Existing LGPL obligations apply; application packaging may need
additional arrangements for users to replace or relink the shared library.
