# SPDX-License-Identifier: LGPL-2.1-or-later
# Profile-guided build for the portable LamaRaw CLI on Windows.
#
#   powershell -File scripts\build_pgo.ps1 -Mode synth
#   powershell -File scripts\build_pgo.ps1 -Mode photos -Files C:\path\a.dng,C:\path\b.nef
#
# Photos are read in place. This script never downloads samples.
# Default BLOOD_CPU is generic (portable). Set BLOOD_CPU=native for a
# machine-local build. Needs llvm-profdata matching the LLVM that wrote the
# .profraw files, plus the compiler-rt profile runtime for --pgo generate.
param(
    [ValidateSet('synth', 'photos')]
    [string]$Mode = 'synth',
    [string[]]$Files = @(),
    [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (-not $env:BLOOD_CPU) { $env:BLOOD_CPU = 'generic' }
if (-not $Out) { $Out = Join-Path $root 'lamaraw-cli-pgo.exe' }
$pgoDir = if ($env:PGO_DIR) { $env:PGO_DIR } else { Join-Path $root 'build\pgo' }
$profDir = Join-Path $pgoDir 'prof'
$profdata = if ($env:LLVM_PROFDATA) { $env:LLVM_PROFDATA } else { 'llvm-profdata' }
if (-not (Get-Command $profdata -ErrorAction SilentlyContinue)) {
    throw "llvm-profdata not found; install a matching LLVM and set LLVM_PROFDATA"
}

New-Item -ItemType Directory -Force $profDir | Out-Null
Get-ChildItem -LiteralPath $profDir -Filter '*.profraw' -ErrorAction SilentlyContinue | Remove-Item -Force
$merged = Join-Path $pgoDir 'merged.profdata'
if (Test-Path $merged) { Remove-Item -Force $merged }

Set-Location $root
Write-Host "PGO generate (BLOOD_CPU=$($env:BLOOD_CPU))"
& blood build lamaraw_cli.main -o (Join-Path $pgoDir 'gen.exe') --release --opt 3 --lto thin --pgo "generate=$profDir"
if ($LASTEXITCODE -ne 0) { throw "PGO generate build failed" }

$env:LLVM_PROFILE_FILE = Join-Path $profDir 'lamaraw-%p.profraw'
$gen = Join-Path $pgoDir 'gen.exe'

function Invoke-Profile([string]$path) {
    if (-not (Test-Path -LiteralPath $path)) {
        Write-Warning "skip missing $path"
        return
    }
    & $gen bench --runs 1 $path | Out-Null
}

if ($Mode -eq 'synth') {
    $large = if ($env:LAMARAW_SYNTH_LARGE) { $env:LAMARAW_SYNTH_LARGE } else { 'C:\tmp\synth-large' }
    $small = if ($env:LAMARAW_SYNTH) { $env:LAMARAW_SYNTH } else { 'C:\tmp\synth' }
    @(
        "$large\large_uncomp16.dng",
        "$large\large_uncomp12.dng",
        "$large\large_uncomp14.dng",
        "$large\large_tiled16.dng",
        "$large\large_lj92.dng",
        "$small\uncomp16.dng",
        "$small\uncomp12.dng",
        "$small\lj92.dng",
        "$small\tiled16.dng"
    ) | ForEach-Object { Invoke-Profile $_ }
} else {
    if ($Files.Count -lt 1) { throw 'photos mode needs -Files with local paths' }
    $Files | ForEach-Object { Invoke-Profile $_ }
}

$raws = @(Get-ChildItem -LiteralPath $profDir -Filter '*.profraw' | ForEach-Object { $_.FullName })
if ($raws.Count -lt 1) { throw 'no .profraw files were written' }
& $profdata merge -output=$merged @raws
if ($LASTEXITCODE -ne 0) { throw 'llvm-profdata merge failed' }

Write-Host "PGO use $merged"
& blood build lamaraw_cli.main -o $Out --release --opt 3 --lto thin --pgo "use=$merged"
if ($LASTEXITCODE -ne 0) { throw 'PGO use build failed' }
Write-Host "built $Out"
