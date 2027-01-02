# SPDX-License-Identifier: LGPL-2.1-or-later
# Local LamaRaw test runner for Windows. Does not use private sample photos.
#
# usage: powershell -File scripts/test_all.ps1 [-FuzzSeconds 30]
param(
    [int]$FuzzSeconds = 30
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
$env:LAMARAW_ROOT = $Root

$SynthDir = Join-Path $Root "tests\synthetic\out"
$TiffDir = Join-Path $Root "lamaraw-tiff-corpus"
$FuzzBin = Join-Path $Root "lamaraw-fuzz.exe"
$DevBin = Join-Path $Root "lamaraw-dev.exe"

if (-not (Get-Command blood -ErrorAction SilentlyContinue)) {
    throw "blood is not on PATH; install Blood 0.0.28 first"
}

Write-Host "== camera backlog freshness =="
& powershell -NoProfile -File (Join-Path $Root "scripts\camera_backlog.ps1") -Check
if ($LASTEXITCODE -ne 0) { throw "camera backlog check failed" }

Write-Host "== Canon native-stage evidence integrity =="
& powershell -NoProfile -File (Join-Path $Root "scripts\check_canon_native_stage.ps1") -SelfTest
if ($LASTEXITCODE -ne 0) { throw "Canon native-stage evidence check failed" }

Write-Host "== Nikon native-stage evidence integrity =="
& powershell -NoProfile -File (Join-Path $Root "scripts\check_native_stage.ps1") -Make Nikon -SelfTest
if ($LASTEXITCODE -ne 0) { throw "Nikon native-stage evidence check failed" }

Write-Host "== blood check =="
& blood check
if ($LASTEXITCODE -ne 0) { throw "blood check failed ($LASTEXITCODE)" }

Write-Host "== build developer tools =="
& blood build lamaraw_dev.main --release -o (Join-Path $Root "lamaraw-dev")
if ($LASTEXITCODE -ne 0) { throw "developer tools build failed ($LASTEXITCODE)" }
if (-not (Test-Path $DevBin)) {
    $alt = Join-Path $Root "lamaraw-dev"
    if (Test-Path $alt) { $DevBin = $alt }
}

Write-Host "== importer golden fixture =="
& powershell -File (Join-Path $Root "scripts\test_importer.ps1")
if ($LASTEXITCODE -ne 0) { throw "importer golden fixture failed ($LASTEXITCODE)" }

Write-Host "== generate synthetic DNGs =="
& $DevBin gen-synthetic --out $SynthDir
if ($LASTEXITCODE -ne 0) { throw "synthetic DNG generation failed ($LASTEXITCODE)" }

Write-Host "== generate TIFF reference corpus =="
& $DevBin gen-tiff-corpus --out $TiffDir
if ($LASTEXITCODE -ne 0) { throw "TIFF corpus generation failed ($LASTEXITCODE)" }

Write-Host "== blood test --release =="
$env:LAMARAW_TIFF_CORPUS = $TiffDir
$env:LAMARAW_SYNTH = $SynthDir
& blood test --release --timeout 20
if ($LASTEXITCODE -ne 0) { throw "blood test failed ($LASTEXITCODE)" }

Write-Host "== build fuzzer =="
& blood build lamaraw_fuzz.main --release -o (Join-Path $Root "lamaraw-fuzz")
if ($LASTEXITCODE -ne 0) { throw "fuzzer build failed ($LASTEXITCODE)" }
if (-not (Test-Path $FuzzBin)) {
    $alt = Join-Path $Root "lamaraw-fuzz"
    if (Test-Path $alt) { $FuzzBin = $alt }
}

Write-Host "== fuzz ${FuzzSeconds}s =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 1
if ($LASTEXITCODE -ne 0) { throw "fuzz failed ($LASTEXITCODE)" }

Write-Host "== C ABI library =="
& powershell -File (Join-Path $Root "scripts\build_lib.ps1")
if ($LASTEXITCODE -ne 0) { throw "C ABI build failed ($LASTEXITCODE)" }
& powershell -File (Join-Path $Root "scripts\check_abi.ps1")
if ($LASTEXITCODE -ne 0) { throw "ABI check failed ($LASTEXITCODE)" }

& powershell -NoProfile -File (Join-Path $Root "scripts\test_c.ps1") -SkipBuild
if ($LASTEXITCODE -ne 0) { throw "C ABI consumer tests failed ($LASTEXITCODE)" }

Write-Host "== synthetic CR2 fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 2 --synthetic-cr2
if ($LASTEXITCODE -ne 0) { throw "CR2 fuzz failed" }
Write-Host "== synthetic CR3 fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 3 --synthetic-cr3
if ($LASTEXITCODE -ne 0) { throw "CR3 fuzz failed" }
Write-Host "== synthetic CRW fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 4 --synthetic-crw
if ($LASTEXITCODE -ne 0) { throw "CRW fuzz failed" }
Write-Host "== synthetic Sony ARW fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 5 --synthetic-arw
if ($LASTEXITCODE -ne 0) { throw "Sony ARW fuzz failed" }
Write-Host "== synthetic Fujifilm RAF fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 6 --synthetic-raf
if ($LASTEXITCODE -ne 0) { throw "Fujifilm RAF fuzz failed" }
Write-Host "== synthetic Nikon NEF fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 7 --synthetic-nef
if ($LASTEXITCODE -ne 0) { throw "Nikon NEF fuzz failed" }
Write-Host "== synthetic Panasonic RW2 fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 8 --synthetic-rw2
if ($LASTEXITCODE -ne 0) { throw "Panasonic RW2 fuzz failed" }
Write-Host "== synthetic Pentax PEF fuzz =="
& $DevBin run-fuzz --bin $FuzzBin --seconds $FuzzSeconds --timeout 5 --seed 9 --synthetic-pef
if ($LASTEXITCODE -ne 0) { throw "Pentax PEF fuzz failed" }
Write-Host "test_all.ps1: ok"
