# SPDX-License-Identifier: LGPL-2.1-or-later
# Backward-compatible standalone Canon validator.
[CmdletBinding()]
param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'check_native_stage.ps1') -Make Canon -SelfTest:$SelfTest
