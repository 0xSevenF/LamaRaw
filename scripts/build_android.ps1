# SPDX-License-Identifier: LGPL-2.1-or-later
# Build and verify the Android API 28 / arm64-v8a shared library on Windows.
param(
    [string]$NdkRoot = $env:ANDROID_NDK_HOME
)
$ErrorActionPreference = "Stop"
if (-not $NdkRoot) { $NdkRoot = $env:ANDROID_NDK_ROOT }
if (-not $NdkRoot) { throw "Specify -NdkRoot or ANDROID_NDK_HOME pointing to an installed Android NDK r28 or newer." }
$NdkRoot = (Resolve-Path -LiteralPath $NdkRoot).Path
$Bin = Join-Path $NdkRoot "toolchains/llvm/prebuilt/windows-x86_64/bin"
$Clang = Join-Path $Bin "aarch64-linux-android28-clang.cmd"
$ClangXX = Join-Path $Bin "aarch64-linux-android28-clang++.cmd"
$ReadElf = Join-Path $Bin "llvm-readelf.exe"
$Nm = Join-Path $Bin "llvm-nm.exe"
foreach ($tool in @($Clang, $ClangXX, $ReadElf, $Nm)) {
    if (-not (Test-Path -LiteralPath $tool -PathType Leaf)) { throw "NDK tool missing: $tool" }
}
$Root = Split-Path -Parent $PSScriptRoot
$Out = "build/android/arm64-v8a"
$Lib = "$Out/liblamaraw.so"
$SavedNdkHome = $env:ANDROID_NDK_HOME
$SavedNdkRoot = $env:ANDROID_NDK_ROOT
$SavedPath = $env:PATH
$SavedCpu = $env:BLOOD_CPU
Push-Location $Root
try {
    # Pin the compiler and native linker to the requested NDK for this build.
    $env:ANDROID_NDK_HOME = $NdkRoot
    $env:ANDROID_NDK_ROOT = $NdkRoot
    $env:PATH = "$Bin;$SavedPath"
    $env:BLOOD_CPU = "generic"
    New-Item -ItemType Directory -Force $Out | Out-Null
    & blood build lamaraw-cabi --target android-arm64 --emit cdylib --emit-header "$Out/lamaraw_gen.h" -o $Lib --release --opt 3
    if ($LASTEXITCODE -ne 0) { throw "Android shared-library build failed" }
    & (Join-Path $PSScriptRoot "filter_generated_header.ps1") -Header "$Out/lamaraw_gen.h"

    # Check the ELF, not a host .so or an x86 binary, and the Android/Bionic tags.
    $Elf = & $ReadElf -h -l -d -n $Lib
    if ($LASTEXITCODE -ne 0) { throw "Cannot inspect Android shared library" }
    $Info = $Elf | Out-String
    foreach ($pattern in @("Class:\s+ELF64", "Machine:\s+AArch64", "Type:\s+DYN", "NT_ANDROID_TYPE_IDENT", "description data:\s+1c 00 00 00", "Library soname: \[liblamaraw\.so\]", "Shared library: \[libc\.so\]")) {
        if ($Info -notmatch $pattern) { throw "Android ELF validation failed: $pattern" }
    }
    if ($Info -match "libc\.so\.6|ld-linux|GLIBC_") { throw "Unexpected glibc dependency" }
    $Loads = @($Elf | Where-Object { $_ -match "^\s*LOAD\s" })
    if ($Loads.Count -eq 0) { throw "No LOAD program headers found" }
    foreach ($Line in $Loads) {
        $Fields = $Line.Trim() -split "\s+"
        $Offset = [Convert]::ToUInt64(($Fields[1] -replace "^0x", ""), 16)
        $Address = [Convert]::ToUInt64(($Fields[2] -replace "^0x", ""), 16)
        $Alignment = [Convert]::ToUInt64(($Fields[-1] -replace "^0x", ""), 16)
        if ($Alignment -lt 16384 -or ($Offset % 16384) -ne ($Address % 16384)) {
            throw "LOAD segment is not 16 KiB-compatible: $Line"
        }
    }

    # Use the shared Unix ABI checker's canonical symbol list.
    $Required = @(Get-Content "scripts/check_abi.sh" | Where-Object { $_ -cmatch "^lamaraw_[a-z0-9_]+$" })
    if ($Required.Count -eq 0) { throw "Could not read required ABI symbols" }
    $Required += @("blood_thread_enter", "blood_thread_leave", "blood_last_trap_code", "blood_last_trap_msg", "blood_cdylib_last_trap")
    $Sym = & $Nm -D --defined-only $Lib
    if ($LASTEXITCODE -ne 0) { throw "Cannot inspect Android exports" }
    $Exports = @($Sym | ForEach-Object { ($_.Trim() -split "\s+")[-1] })
    foreach ($Name in $Required) {
        if ($Name -cnotin $Exports) { throw "Missing Android ABI export: $Name" }
    }
    Write-Host "Android ELF/16 KiB alignment check ok; $($Required.Count) ABI exports present"

    # A cross-linked consumer and fixture generator for running on an ARM64 device.
    & $Clang -std=c11 -O2 "tests/c/gen_uncomp16.c" -o "$Out/gen_uncomp16"
    if ($LASTEXITCODE -ne 0) { throw "Android fixture generator link failed" }
    & $Clang -std=c11 -Wall -Wextra -I include "tests/c/test_abi.c" "src/cabi/support/lamaraw_util.c" -L $Out -llamaraw -o "$Out/test_abi"
    if ($LASTEXITCODE -ne 0) { throw "Android C ABI consumer link failed" }
    & $Clang -std=c11 -O2 "tests/c/gen_cr2.c" -o "$Out/gen_cr2"
    if ($LASTEXITCODE -ne 0) { throw "Android CR2 fixture generator link failed" }
    & $Clang -std=c11 -Wall -Wextra -I include "tests/c/test_cr2.c" "src/cabi/support/lamaraw_util.c" -L $Out -llamaraw -o "$Out/test_cr2"
    if ($LASTEXITCODE -ne 0) { throw "Android CR2 C ABI consumer link failed" }
    & $Clang -std=c11 -Wall -Wextra -I include "tests/c/test_cr3_tracks.c" -L $Out -llamaraw -o "$Out/test_cr3_tracks"
    if ($LASTEXITCODE -ne 0) { throw "Android CR3 indexed C ABI consumer link failed" }
    & $Clang -std=c11 -O2 "tests/c/gen_canon_tif.c" -o "$Out/gen_canon_tif"
    if ($LASTEXITCODE -ne 0) { throw "Android Canon TIFF RAW fixture generator link failed" }
    & $Clang -std=c11 -O2 -Wall -Wextra -I include "tests/c/test_canon_tif.c" "src/cabi/support/lamaraw_util.c" -L $Out -llamaraw -o "$Out/test_canon_tif"
    if ($LASTEXITCODE -ne 0) { throw "Android Canon TIFF RAW C ABI consumer link failed" }
    & $Clang -std=c11 -O2 -Wall -Wextra -I include "tests/c/test_pro70.c" -L $Out -llamaraw -o "$Out/test_pro70"
    if ($LASTEXITCODE -ne 0) { throw "Android Canon Pro70 consumer link failed" }
    & $Clang -std=c11 -O2 -Wall -Wextra -I include "tests/c/test_dng_float.c" -L $Out -llamaraw -o "$Out/test_dng_float"
    if ($LASTEXITCODE -ne 0) { throw "Android native float DNG consumer link failed" }
    # These standalone tests own their C++ runtime, while LamaRaw is dynamic.
    # Static libc++ keeps the separate device test package self-contained.
    foreach ($test in @("test_cr2_indexed", "test_cr2_reduced", "test_mixed_context_threads")) {
        & $ClangXX -std=c++17 -O2 -Wall -Wextra -pthread -static-libstdc++ -I include "tests/c/$test.cpp" -L $Out -llamaraw -o "$Out/$test"
        if ($LASTEXITCODE -ne 0) { throw "Android C++ consumer link failed: $test" }
    }
    Write-Host "Android native C/C++ consumers linked; runtime and independent-context tests still require a device (see docs/ANDROID.md)."
    Get-FileHash -Algorithm SHA256 $Lib | Format-List
} finally {
    Pop-Location
    $env:ANDROID_NDK_HOME = $SavedNdkHome
    $env:ANDROID_NDK_ROOT = $SavedNdkRoot
    $env:PATH = $SavedPath
    $env:BLOOD_CPU = $SavedCpu
}
