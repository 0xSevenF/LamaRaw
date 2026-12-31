# SPDX-License-Identifier: LGPL-2.1-or-later
# Build and run the Blood developer tools. 
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
$env:LAMARAW_ROOT = $Root
$Bin = Join-Path $Root "lamaraw-dev.exe"
if (-not (Test-Path $Bin)) {
    $alt = Join-Path $Root "lamaraw-dev"
    if (Test-Path $alt) { $Bin = $alt }
    else {
        & blood build lamaraw_dev.main --release -o (Join-Path $Root "lamaraw-dev")
        if ($LASTEXITCODE -ne 0) { throw "blood build lamaraw_dev.main failed" }
        if (Test-Path $Bin) { } elseif (Test-Path $alt) { $Bin = $alt }
    }
}
& $Bin @args
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
