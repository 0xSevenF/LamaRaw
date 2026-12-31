# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
#
# Blood 0.0.28 `blood profile --asm` rejects x86_64-pc-windows-msvc.
# This script collects the same information another way:
#   1. blood build --emit ir
#   2. blood build --release --symbols
#   3. llvm-objdump -d on the .exe
#   4. optional AMD uProf / Windows Performance Recorder command lines
#
# Usage:
#   powershell -File scripts\profile_windows.ps1 -Fn decode_pred1_c1_direct
#   powershell -File scripts\profile_windows.ps1 -Sample bench\file.dng

param(
    [string]$Entry = "lamaraw_cli.main",
    [string]$Fn = "decode_pred1_c1_direct",
    [string]$OutDir = "out\profile-windows",
    [string]$Sample = "",
    [switch]$PrintEtw
)

$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

Write-Host "emit LLVM IR"
blood build $Entry --release --emit ir -o (Join-Path $OutDir "ir")

$exe = Join-Path $OutDir "lamaraw.exe"
Write-Host "build $exe with symbols"
blood build $Entry -o $exe --release --opt 3 --lto thin --symbols

$dump = Join-Path $OutDir "objdump.txt"
$objdump = Get-Command llvm-objdump.exe -ErrorAction SilentlyContinue
if (-not $objdump) { $objdump = Get-Command llvm-objdump -ErrorAction SilentlyContinue }
if (-not $objdump) { throw "llvm-objdump not found; install LLVM and put it on PATH" }

Write-Host "disassemble $exe"
& $objdump.Source -d $exe | Out-File -Encoding utf8 $dump

$fnDump = Join-Path $OutDir ("fn-" + $Fn + ".txt")
Select-String -Path $dump -Pattern $Fn -Context 0, 80 | Out-File -Encoding utf8 $fnDump
Write-Host "wrote $dump and $fnDump"

Write-Host ""
Write-Host "blood profile --static still works on Windows:"
Write-Host "  blood profile $Entry --release --static --fn $Fn"

if ($Sample -ne "") {
    Write-Host ""
    Write-Host "AMD uProf (CLI) sampling example:"
    Write-Host "  AMDuProfCLI collect --config tbp -o $OutDir\uprof $exe bench --runs 3 $Sample"
    Write-Host "  AMDuProfCLI report -i $OutDir\uprof"
    Write-Host ""
    Write-Host "Windows Performance Recorder:"
    Write-Host "  wpr -start CPU -filemode"
    Write-Host "  $exe bench --runs 3 $Sample"
    Write-Host "  wpr -stop $OutDir\lamaraw.etl"
    Write-Host "  wpa $OutDir\lamaraw.etl"
}

if ($PrintEtw) {
    Write-Host "xperf / WPA can open the ETL written by wpr."
}
