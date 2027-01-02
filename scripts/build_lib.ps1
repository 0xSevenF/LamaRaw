# SPDX-License-Identifier: LGPL-2.1-or-later
# Build the LamaRaw C ABI shared library (DLL) on Windows. LamaRaw ships shared libraries only.
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
New-Item -ItemType Directory -Force -Path (Join-Path $Root "build") | Out-Null
& blood build lamaraw-cabi --emit cdylib --release -o (Join-Path $Root "build\lamaraw.dll") --emit-header (Join-Path $Root "build\lamaraw_gen.h")
if ($LASTEXITCODE -ne 0) { throw "cdylib build failed" }
& (Join-Path $PSScriptRoot "filter_generated_header.ps1") -Header (Join-Path $Root "build\lamaraw_gen.h")
Write-Host "built build\lamaraw.dll"
