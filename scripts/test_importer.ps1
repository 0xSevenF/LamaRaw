# SPDX-License-Identifier: LGPL-2.1-or-later
# Check lamaraw-dev import-cameras against the committed golden fixture.
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
$env:LAMARAW_ROOT = $Root

$DevBin = Join-Path $Root "lamaraw-dev.exe"
if (-not (Test-Path $DevBin)) {
    $alt = Join-Path $Root "lamaraw-dev"
    if (Test-Path $alt) { $DevBin = $alt }
}
if (-not (Test-Path $DevBin)) {
    & blood build lamaraw_dev.main --release -o (Join-Path $Root "lamaraw-dev")
    if ($LASTEXITCODE -ne 0) { throw "developer tools build failed ($LASTEXITCODE)" }
    if (Test-Path (Join-Path $Root "lamaraw-dev.exe")) {
        $DevBin = Join-Path $Root "lamaraw-dev.exe"
    } else {
        $DevBin = Join-Path $Root "lamaraw-dev"
    }
}

$Work = $env:LAMARAW_WORK
if (-not $Work) { $Work = $env:TMPDIR }
if (-not $Work) { $Work = $env:TEMP }
if (-not $Work) { $Work = $env:TMP }
if (-not $Work) { $Work = "." }
$Out = Join-Path $Work "lamaraw-importer-golden"
if (Test-Path $Out) { Remove-Item -Recurse -Force $Out }
New-Item -ItemType Directory -Path $Out | Out-Null

& $DevBin import-cameras `
    --libraw (Join-Path $Root "tests\importer\libraw") `
    --rawmakase (Join-Path $Root "tests\importer\rawmakase") `
    --out $Out
if ($LASTEXITCODE -ne 0) { throw "importer failed ($LASTEXITCODE)" }

$Golden = Join-Path $Root "tests\importer\golden"
$goldenFiles = Get-ChildItem $Golden -Filter *.toml | Sort-Object Name
$outFiles = Get-ChildItem $Out -Filter *.toml | Sort-Object Name
if ($goldenFiles.Count -ne $outFiles.Count) {
    throw "importer golden fixture file count mismatch"
}
foreach ($file in $goldenFiles) {
    $other = Join-Path $Out $file.Name
    if (-not (Test-Path $other)) { throw "missing importer output $($file.Name)" }
    $a = [System.IO.File]::ReadAllBytes($file.FullName)
    $b = [System.IO.File]::ReadAllBytes($other)
    if ($a.Length -ne $b.Length) { throw "importer golden fixture mismatch: $($file.Name)" }
    for ($i = 0; $i -lt $a.Length; $i++) {
        if ($a[$i] -ne $b[$i]) { throw "importer golden fixture mismatch: $($file.Name)" }
    }
}
Write-Host "importer golden fixture: ok"
