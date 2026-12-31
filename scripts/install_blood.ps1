# SPDX-License-Identifier: LGPL-2.1-or-later
# Install Blood 0.0.28 with the official Windows installer. Used by local setup.
$ErrorActionPreference = "Stop"
$ver = if ($env:BLOOD_VERSION) { $env:BLOOD_VERSION } else { "0.0.28" }
$installer = Join-Path $env:TEMP "blood-install.ps1"
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/anomalyco/blood/v$ver/tools/install/install.ps1" -OutFile $installer
& $installer -Version $ver
$bin = Join-Path $env:LOCALAPPDATA "Programs\Blood\bin"
$env:PATH = "$bin;$env:PATH"
& (Join-Path $bin "blood.exe") --version
