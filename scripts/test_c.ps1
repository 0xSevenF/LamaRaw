# SPDX-License-Identifier: LGPL-2.1-or-later
# Build and run real C and C++ consumers against the Windows DLL.
# The fixture is synthetic and kept separate from the Blood test fixtures.
param([switch]$SkipBuild)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
New-Item -ItemType Directory -Force build | Out-Null

if (-not $SkipBuild) {
    & powershell -NoProfile -File scripts/build_lib.ps1
    if ($LASTEXITCODE -ne 0) { throw "DLL build failed" }
}
if (-not (Test-Path build/lamaraw.dll) -or -not (Test-Path build/lamaraw.lib)) {
    throw "expected build/lamaraw.dll and its import library build/lamaraw.lib"
}
$cc = Get-Command clang.exe -CommandType Application -ErrorAction Stop
$cxx = Get-Command clang++.exe -CommandType Application -ErrorAction Stop

& $cc.Source -std=c11 -O2 tests/c/gen_uncomp16.c -o build/gen_uncomp16.exe
if ($LASTEXITCODE -ne 0) { throw "fixture generator build failed" }
& build/gen_uncomp16.exe build/abi-uncomp16.dng
if ($LASTEXITCODE -ne 0) { throw "fixture generation failed" }

& $cc.Source -std=c11 -Wall -Wextra -I include -c src/cabi/support/lamaraw_util.c -o build/lamaraw_util.obj
if ($LASTEXITCODE -ne 0) { throw "C helper compile failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_abi.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_abi.exe
if ($LASTEXITCODE -ne 0) { throw "C consumer link failed" }

# Compile the public example as C++ against the same C header/import library.
# Executables are beside the DLL, so the Windows loader uses this exact build.
& $cxx.Source -std=c++17 -Wall -Wextra -I include -x c++ examples/c/decode.c -x none build/lamaraw_util.obj build/lamaraw.lib -o build/lamaraw_decode_example.exe
if ($LASTEXITCODE -ne 0) { throw "C++ consumer link failed" }

& build/test_abi.exe build/abi-uncomp16.dng
if ($LASTEXITCODE -ne 0) { throw "C ABI consumer failed" }
& build/lamaraw_decode_example.exe build/abi-uncomp16.dng
if ($LASTEXITCODE -ne 0) { throw "C++ consumer failed" }
# Independent synthetic CR2 fixtures: equal, unequal and unsliced layouts.
& $cc.Source -std=c11 -O2 tests/c/gen_cr2.c -o build/gen_cr2.exe
if ($LASTEXITCODE -ne 0) { throw "CR2 generator build failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_cr2.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_cr2.exe
if ($LASTEXITCODE -ne 0) { throw "CR2 consumer link failed" }
& build/gen_cr2.exe build/cr2-equal.cr2 64 16 2 2 1 14
if ($LASTEXITCODE -ne 0) { throw "CR2 equal fixture generation failed" }
& build/gen_cr2.exe build/cr2-unequal.cr2 64 16 2 3 2 14
if ($LASTEXITCODE -ne 0) { throw "CR2 unequal fixture generation failed" }
& build/gen_cr2.exe build/cr2-unsliced.cr2 60 20 4 1 3 14
if ($LASTEXITCODE -ne 0) { throw "CR2 unsliced fixture generation failed" }
foreach ($mode in @("equal", "unequal", "unsliced")) {
    & build/test_cr2.exe "build/cr2-$mode.cr2" "build/cr2-$mode.cr2.expected"
    if ($LASTEXITCODE -ne 0) { throw "CR2 C ABI checks failed: $mode" }
}
& $cxx.Source -std=c++17 -Wall -Wextra -I include tests/c/test_cr2_threads.cpp build/lamaraw_util.obj build/lamaraw.lib -o build/test_cr2_threads.exe
if ($LASTEXITCODE -ne 0) { throw "CR2 threaded C++ consumer link failed" }
& build/test_cr2_threads.exe build/cr2-equal.cr2 build/cr2-unequal.cr2
if ($LASTEXITCODE -ne 0) { throw "CR2 threaded consumer failed" }
Write-Host "test_c.ps1: ok"
