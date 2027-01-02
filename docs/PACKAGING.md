# Packaging and platforms

LamaRaw 0.2.0 ships as a Blood library plus a C ABI shared library. LamaRaw builds dynamically linked libraries only; static libraries are not provided.
Consumers who are not writing Blood should link `liblamaraw` and include
`lamaraw.h`.

## Local builds

```sh
scripts/build_lib.sh          # Linux .so (shared library only)
scripts/test_c.sh             # C example + C tests
scripts/check_abi.sh
```

Windows (when Blood and `lld-link` are available):

```powershell
blood build lamaraw-cabi --emit cdylib --release -o build/lamaraw.dll --emit-header build/lamaraw_gen.h
.\scripts\filter_generated_header.ps1 -Header build/lamaraw_gen.h
```

## Platforms

See the feasibility table in [RELEASING.md](RELEASING.md). Android ARM64
has an experimental [CI cross-build](ANDROID.md), not a released or
device-tested platform. [iOS](PLATFORMS.md#ios-feasibility-not-a-supported-build)
is blocked pending an SDK build and a decision on static linking. Release packages for Linux x64, Linux arm64, Windows x64
and macOS Apple Silicon are built by `.github/workflows/release.yml`. Intel macOS is not supported.

## Package managers

| Channel | Plan |
| --- | --- |
| pkg-config | Install `lamaraw.pc` from `src/cabi/support/lamaraw.pc.in` |
| vcpkg | Portfile that runs the local Blood build and installs the C ABI |
| Conan | Recipe that packages `liblamaraw` + `lamaraw.h` |
| crates.io | Future Rust binding over the C ABI |

PyPI wheels are not planned.
