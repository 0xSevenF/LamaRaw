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
# Match Windows C++ standard-library headers to their native compiler. A
# runner may ship LLVM older than its MSVC STL (e.g. clang 20 vs STL requiring
# clang 22). Keep Clang for C; use the x64 MSVC toolset for both C++ consumers.
$vswhere = Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'MSVC installer discovery tool vswhere.exe not found' }
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $vs) { throw 'MSVC x64 compiler not found' }
$vcvars = Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars)) { throw 'MSVC x64 environment script not found' }
$setup = 'call "' + $vcvars + '" >nul && set'
$vars = & cmd.exe /d /s /c $setup
if ($LASTEXITCODE -ne 0) { throw 'MSVC x64 environment setup failed' }
foreach ($line in $vars) {
    if ($line -match '^([^=]+)=(.*)$') {
        [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
    }
}
$cxx = Get-Command cl.exe -CommandType Application -ErrorAction Stop
Write-Host "C++ consumers use MSVC: $($cxx.Source)"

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
& $cxx.Source /nologo /std:c++17 /EHsc /W4 /Iinclude /Tpexamples/c/decode.c /Fobuild/lamaraw_decode_example.obj /Febuild/lamaraw_decode_example.exe build/lamaraw_util.obj build/lamaraw.lib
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
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_restart_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_restart_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Restart fixture test build failed" }
& build/gen_cr2.exe build/cr2-rst-equal.cr2 64 20 2 2 17 14 1
if ($LASTEXITCODE -ne 0) { throw "Restart equal fixture failed" }
& build/gen_cr2.exe build/cr2-rst-unequal.cr2 64 20 2 3 18 14 2
if ($LASTEXITCODE -ne 0) { throw "Restart unequal fixture failed" }
& build/gen_cr2.exe build/cr2-rst-unsliced.cr2 60 20 4 1 19 14 1
if ($LASTEXITCODE -ne 0) { throw "Restart unsliced fixture failed" }
foreach ($mode in @("equal", "unequal", "unsliced")) {
    & build/test_restart_synth.exe "build/cr2-rst-$mode.cr2" "build/cr2-rst-$mode.cr2.expected"
    if ($LASTEXITCODE -ne 0) { throw "Restart CR2/DNG fixture failed: $mode" }
    & build/test_cr2.exe "build/cr2-rst-$mode.cr2" "build/cr2-rst-$mode.cr2.expected"
    if ($LASTEXITCODE -ne 0) { throw "Restart CR2 C ABI checks failed: $mode" }
}
# Generated nonrestart scans large enough to cross entropy-window boundaries.
& build/gen_cr2.exe build/cr2-bounded-same.cr2 1600 1200 2 2 23 14
if ($LASTEXITCODE -ne 0) { throw "Bounded CR2 same-table fixture failed" }
& build/gen_cr2.exe build/cr2-bounded-distinct.cr2 1600 1200 2 3 24 14 0 1
if ($LASTEXITCODE -ne 0) { throw "Bounded CR2 distinct-table fixture failed" }
foreach ($mode in @("same", "distinct")) {
    & build/test_cr2.exe "build/cr2-bounded-$mode.cr2" "build/cr2-bounded-$mode.cr2.expected"
    if ($LASTEXITCODE -ne 0) { throw "Bounded CR2 C ABI checks failed: $mode" }
}
& $cxx.Source /nologo /std:c++17 /EHsc /W4 /Iinclude tests/c/test_cr2_threads.cpp /Fobuild/test_cr2_threads.obj /Febuild/test_cr2_threads.exe build/lamaraw_util.obj build/lamaraw.lib
if ($LASTEXITCODE -ne 0) { throw "CR2 threaded C++ consumer link failed" }
& build/test_cr2_threads.exe build/cr2-equal.cr2 build/cr2-unequal.cr2
if ($LASTEXITCODE -ne 0) { throw "CR2 threaded consumer failed" }
& $cxx.Source /nologo /std:c++17 /EHsc /W4 /Iinclude tests/c/test_cr2_indexed.cpp /Fobuild/test_cr2_indexed.obj /Febuild/test_cr2_indexed.exe build/lamaraw.lib
if ($LASTEXITCODE -ne 0) { throw "CR2 indexed C++ consumer link failed" }
& build/test_cr2_indexed.exe
if ($LASTEXITCODE -ne 0) { throw "CR2 indexed C++ consumer failed" }
& $cxx.Source /nologo /std:c++17 /EHsc /W4 /Iinclude tests/c/test_cr2_reduced.cpp /Fobuild/test_cr2_reduced.obj /Febuild/test_cr2_reduced.exe build/lamaraw.lib
if ($LASTEXITCODE -ne 0) { throw "CR2 reduced C++ consumer link failed" }
& build/test_cr2_reduced.exe
if ($LASTEXITCODE -ne 0) { throw "CR2 reduced C++ consumer failed" }
& $cxx.Source /nologo /std:c++17 /EHsc /W4 /Iinclude tests/c/test_mixed_context_threads.cpp /Fobuild/test_mixed_context_threads.obj /Febuild/test_mixed_context_threads.exe build/lamaraw.lib
if ($LASTEXITCODE -ne 0) { throw "Mixed context C++ consumer link failed" }
& build/test_mixed_context_threads.exe
if ($LASTEXITCODE -ne 0) { throw "Mixed context C++ consumer failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_arw_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_arw_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Sony synthetic ABI consumer link failed" }
& build/test_arw_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Sony synthetic ABI consumer failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_raf_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_raf_synth.exe
if ($LASTEXITCODE -ne 0) { throw "RAF synthetic ABI consumer link failed" }
& build/test_raf_synth.exe
if ($LASTEXITCODE -ne 0) { throw "RAF synthetic ABI consumer failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra tests/c/test_raf_stripe_native.c src/decoder/native/raf_stripe.c -o build/test_raf_stripe_native.exe
if ($LASTEXITCODE -ne 0) { throw "RAF native stripe test link failed" }
& build/test_raf_stripe_native.exe
if ($LASTEXITCODE -ne 0) { throw "RAF native stripe test failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_nef_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_nef_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Nikon synthetic ABI consumer link failed" }
& build/test_nef_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Nikon synthetic ABI consumer failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_rw2_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_rw2_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic synthetic ABI consumer link failed" }
& build/test_rw2_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic synthetic ABI consumer failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra -DRW2_NATIVE_ONLY tests/c/test_rw2_synth.c src/decoder/native/rw2_delta.c -o build/test_rw2_native.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic native test link failed" }
& build/test_rw2_native.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic native test failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_rw2_extended.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_rw2_extended.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic V5-V7 synthetic ABI consumer link failed" }
& build/test_rw2_extended.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic V5-V7 synthetic ABI consumer failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra -DRW2_NATIVE_ONLY tests/c/test_rw2_extended.c src/decoder/native/rw2_extended.c -o build/test_rw2_extended_native.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic V5-V7 native test link failed" }
& build/test_rw2_extended_native.exe
if ($LASTEXITCODE -ne 0) { throw "Panasonic V5-V7 native test failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_orf_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_orf_synth.exe
if ($LASTEXITCODE -ne 0) { throw "ORF synthetic consumer link failed" }
& build/test_orf_synth.exe
if ($LASTEXITCODE -ne 0) { throw "ORF synthetic consumer failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra -DORF_NATIVE_ONLY tests/c/test_orf_synth.c src/decoder/native/orf_adaptive.c -o build/test_orf_native.exe
if ($LASTEXITCODE -ne 0) { throw "ORF native link failed" }
& build/test_orf_native.exe
if ($LASTEXITCODE -ne 0) { throw "ORF native tests failed" }

& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_pef_synth.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_pef_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Pentax synthetic ABI consumer link failed" }
& build/test_pef_synth.exe
if ($LASTEXITCODE -ne 0) { throw "Pentax synthetic ABI consumer failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra -DPEF_NATIVE_ONLY tests/c/test_pef_synth.c src/decoder/native/pef_huffman.c -o build/test_pef_native.exe
if ($LASTEXITCODE -ne 0) { throw "Pentax native test link failed" }
& build/test_pef_native.exe
if ($LASTEXITCODE -ne 0) { throw "Pentax native test failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra tests/c/test_lj92_rect_native.c src/decoder/native/lj92_rect.c -o build/test_lj92_rect_native.exe
if ($LASTEXITCODE -ne 0) { throw "LJ92 native rectangle test link failed" }
& build/test_lj92_rect_native.exe
if ($LASTEXITCODE -ne 0) { throw "LJ92 native rectangle test failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_cr3_tracks.c build/lamaraw.lib -o build/test_cr3_tracks.exe
if ($LASTEXITCODE -ne 0) { throw "CR3 indexed consumer link failed" }
& build/test_cr3_tracks.exe
if ($LASTEXITCODE -ne 0) { throw "CR3 indexed consumer failed" }
& $cc.Source -std=c11 -Wall -Wextra -I include tests/c/test_pro70.c build/lamaraw.lib -o build/test_pro70.exe
if ($LASTEXITCODE -ne 0) { throw "Pro70 packed C ABI test build failed" }
& build/test_pro70.exe
if ($LASTEXITCODE -ne 0) { throw "Pro70 packed C ABI test failed" }
# Canon EOS-1D/1Ds legacy TIFF RAW: full-size independent synthetic fixtures.
& $cc.Source -std=c11 -O2 -Wall -Wextra tests/c/gen_canon_tif.c -o build/gen_canon_tif.exe
if ($LASTEXITCODE -ne 0) { throw "Canon legacy TIFF generator failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra -I include tests/c/test_canon_tif.c build/lamaraw_util.obj build/lamaraw.lib -o build/test_canon_tif.exe
if ($LASTEXITCODE -ne 0) { throw "Canon legacy TIFF ABI consumer link failed" }
& build/gen_canon_tif.exe build/canon-1d-synth.tif 0 0
if ($LASTEXITCODE -ne 0) { throw "Canon EOS-1D synthetic TIFF generation failed" }
& build/test_canon_tif.exe build/canon-1d-synth.tif 2496 1662
if ($LASTEXITCODE -ne 0) { throw "Canon EOS-1D synthetic TIFF ABI failed" }
& build/gen_canon_tif.exe build/canon-1ds-synth.tif 1 1
if ($LASTEXITCODE -ne 0) { throw "Canon EOS-1Ds synthetic TIFF generation failed" }
& build/test_canon_tif.exe build/canon-1ds-synth.tif 4082 2718
if ($LASTEXITCODE -ne 0) { throw "Canon EOS-1Ds synthetic TIFF ABI failed" }
& $cc.Source -std=c11 -O2 -Wall -Wextra -I include tests/c/test_dng_float.c build/lamaraw.lib -o build/test_dng_float.exe
if ($LASTEXITCODE -ne 0) { throw "Native float DNG C consumer link failed" }
& build/test_dng_float.exe
if ($LASTEXITCODE -ne 0) { throw "Native float DNG C consumer failed" }
Write-Host "test_c.ps1: ok"
