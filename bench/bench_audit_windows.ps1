# SPDX-License-Identifier: LGPL-2.1-or-later
# Confirm the perf/audit gains on Windows.
# Builds a portable generic binary, times each local file, and prints the
# memory-bandwidth floor (output bytes / 40 GB/s) next to the measured median.
#
# usage:
#   powershell -File bench\bench_audit_windows.ps1
#   powershell -File bench\bench_audit_windows.ps1 -Files C:\photos\a.dng,C:\photos\b.nef
#   powershell -File bench\bench_audit_windows.ps1 -List corpus\tiers\standard.txt
#
# Never downloads samples. Missing files are skipped.
param(
    [string[]]$Files = @(),
    [string]$List = '',
    [int]$Runs = 7,
    [string]$Exe = ''
)
$ErrorActionPreference = 'Stop'

# Relative list entries are public corpus paths under $env:LAMARAW_SAMPLES.
function Resolve-LamarawSample([string]$p) {
    if ([System.IO.Path]::IsPathRooted($p)) { return $p }
    if ($env:LAMARAW_SAMPLES) { return (Join-Path $env:LAMARAW_SAMPLES ($p -replace '/', [System.IO.Path]::DirectorySeparatorChar)) }
    Write-Warning "LAMARAW_SAMPLES is not set; fetch the public corpus with: corpus/fetch.sh --tier full <dir>"
    return ''
}
$root = Split-Path $PSScriptRoot -Parent
if (-not $env:BLOOD_CPU) { $env:BLOOD_CPU = 'generic' }
if (-not $Exe) { $Exe = Join-Path $root 'lamaraw-audit.exe' }

Set-Location $root
Write-Host "building portable CLI (BLOOD_CPU=$($env:BLOOD_CPU))"
& blood build lamaraw_cli.main -o $Exe --release --opt 3 --lto thin
if ($LASTEXITCODE -ne 0) { throw 'build failed' }

$paths = New-Object System.Collections.Generic.List[string]
foreach ($f in $Files) { if ($f) { $paths.Add($f) } }
if ($List) {
    Get-Content -LiteralPath $List | ForEach-Object {
        $t = $_.Trim()
        if ($t -and -not $t.StartsWith('#')) { $r = Resolve-LamarawSample $t; if ($r) { $paths.Add($r) } }
    }
}
if ($paths.Count -eq 0) {
    $defaultList = Join-Path $root 'corpus\tiers\standard.txt'
    if (Test-Path $defaultList) {
        Get-Content -LiteralPath $defaultList | ForEach-Object {
            $t = $_.Trim()
            if ($t -and -not $t.StartsWith('#')) { $r = Resolve-LamarawSample $t; if ($r) { $paths.Add($r) } }
        }
    }
}

Write-Host ("decoder`tfile`tstatus`traw_width`traw_height`traw_samples`traw_hash`tdecode_ms_median`tfloor_ms`tgap")
foreach ($path in $paths) {
    if (-not (Test-Path -LiteralPath $path)) {
        Write-Warning "skip missing $path"
        continue
    }
    $out = & $Exe bench --runs $Runs $path
    $line = ($out | Select-Object -Last 1)
    $cols = $line -split "`t"
    # CLI columns: decoder version file status make model raw_width raw_height ... raw_hash raw_samples ... decode_ms_median
    if ($cols.Count -lt 16 -or $cols[3] -ne 'ok') {
        Write-Host ("lamaraw`t$path`tfail")
        continue
    }
    $w = [int64]$cols[6]
    $h = [int64]$cols[7]
    $samples = [int64]$cols[14]
    $hash = $cols[13]
    $ms = [double]$cols[16]
    $bytes = $samples * 2
    $floor = ($bytes / 40e9) * 1000.0
    $gap = if ($floor -gt 0) { $ms / $floor } else { 0 }
    Write-Host ("lamaraw`t$path`tok`t$w`t$h`t$samples`t$hash`t{0:N2}`t{1:N3}`t{2:N1}x" -f $ms, $floor, $gap)
}
