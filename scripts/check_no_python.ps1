# SPDX-License-Identifier: LGPL-2.1-or-later
# Enforce the repository's no-Python source/artifact rule on the Git index.
[CmdletBinding()]
param([switch]$SelfTest)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
function Test-PythonPath([string]$Path) {
    return $Path -match '(?i)(\.(py|pyw|pyi|pyc|pyo|ipynb)|(^|/)__pycache__(/.*)?)$'
}
if ($SelfTest) {
    foreach ($path in @('bench/x.py','x.PY','tests/x.pyc','a/b/__pycache__/x','x.ipynb')) {
        if (!(Test-PythonPath $path)) { throw "No-Python checker failed negative control" }
    }
    foreach ($path in @('README.md','bench/x.cpp','tools/dev/main.blood','scripts/test.sh','scripts/test.ps1')) {
        if (Test-PythonPath $path) { throw "No-Python checker failed positive control" }
    }
}
$root = Split-Path -Parent $PSScriptRoot
$tracked = & git -C $root -c core.quotepath=false ls-files
if ($LASTEXITCODE -ne 0) { throw 'Unable to list tracked repository files' }
$bad = @($tracked | Where-Object { Test-PythonPath $_ })
if ($bad.Count -ne 0) {
    throw "No-Python engineering gate: $($bad.Count) tracked Python source/artifact path(s)"
}
Write-Host 'No-Python engineering gate: OK'
