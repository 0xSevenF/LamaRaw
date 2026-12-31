# SPDX-License-Identifier: LGPL-2.1-or-later
# Local edge-case suite for Windows. Does not use camera photos.
# usage: scripts/edge_tests.ps1 [fuzz-seconds]
param([int]$FuzzSeconds = 20)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
$env:LAMARAW_ROOT = $Root

$DevBin = Join-Path $Root "lamaraw-dev.exe"
& blood build lamaraw_dev.main --release -o (Join-Path $Root "lamaraw-dev")
if (-not (Test-Path $DevBin)) {
    $alt = Join-Path $Root "lamaraw-dev"
    if (Test-Path $alt) { $DevBin = $alt }
}

Write-Host "== generate edge cases =="
& $DevBin gen-edge --out tests/edge
if (Test-Path tools/dev/fmt_edge.blood) {
  & $DevBin gen-fmt-edge tiff --out tests/edge/tiff
}

Write-Host "== blood check =="
blood check

Write-Host "== blood test =="
$env:LAMARAW_EDGE = Join-Path $Root "tests/edge"
blood test --release --timeout 20

Write-Host "== build =="
blood build lamaraw_cli.main --release -o (Join-Path $Root "lamaraw-cli.exe")
blood build lamaraw_fuzz.main --release -o (Join-Path $Root "lamaraw-fuzz.exe")

Write-Host "== harness =="
& $DevBin edge-harness --cli (Join-Path $Root "lamaraw-cli.exe") --fuzz (Join-Path $Root "lamaraw-fuzz.exe") --dir tests/edge --timeout 1

Write-Host "== property =="
& $DevBin prop-decode --cli (Join-Path $Root "lamaraw-cli.exe") --count 12 --seed 1

Write-Host "== fuzz $FuzzSeconds s =="
& $DevBin edge-fuzz --bin (Join-Path $Root "lamaraw-fuzz.exe") --seconds $FuzzSeconds --timeout 1 --seed 1

Write-Host "edge_tests.ps1: ok"
