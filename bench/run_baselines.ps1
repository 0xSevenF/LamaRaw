# Runs the baseline decoders over the files listed in corpus\tiers\standard.txt
# (one absolute path per line, '#' comments allowed; a representative subset of the public corpus).
#
# Baselines: libraw-st (LibRaw without OpenMP), libraw-omp (LibRaw with OpenMP), rawler,
# rawspeed (RawSpeed with OpenMP) and rawmakase (RAWmakase rawmakase-raw).
# Every tool reads the whole file into memory first (read_ms) and then times container
# parsing + metadata + decompression into the raw sensor buffer (decode_ms), no demosaic.
#
# usage: powershell -File bench\run_baselines.ps1 [-Runs 7] [-List corpus\tiers\standard.txt] [-Out bench\results\baselines.tsv]
# additional set: powershell -File bench\run_baselines.ps1 -Runs 7 -List corpus\tiers\standard.txt -Out bench\results\baselines-extra.tsv
param(
    [int]$Runs = 7,
    [string]$List = "",
    [string]$Out = ""
)
$ErrorActionPreference = 'Continue'
$root = Split-Path $PSScriptRoot -Parent
if (-not $List) { $List = Join-Path $root 'corpus\tiers\standard.txt' }
if (-not $Out) { $Out = Join-Path $root 'bench\results\baselines.tsv' }
New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null

$files = Get-Content -LiteralPath $List | ForEach-Object { $_.Trim() } | Where-Object { $_ -and -not $_.StartsWith('#') }
# Relative entries are public corpus paths under $env:LAMARAW_SAMPLES
$samples = $env:LAMARAW_SAMPLES
if (-not $samples) { $samples = $env:LAMARAW_SAMPLES }
$files = @($files | ForEach-Object {
    $p = $_
    if (-not [System.IO.Path]::IsPathRooted($p)) {
        if ($samples) { $p = Join-Path $samples ($p -replace '/', [System.IO.Path]::DirectorySeparatorChar) }
        else { Write-Warning "LAMARAW_SAMPLES is not set; fetch the public corpus with: corpus/fetch.sh --tier full <dir>"; $p = '' }
    }
    $p
} | Where-Object { $_ })
Write-Host ("benchmark files: " + $files.Count)

$b = Join-Path $root 'bench\baselines'
$tools = @(
    @{ Name = 'libraw-st';  Exe = "$b\libraw\bin\libraw_st_baseline.exe";  Args = @() },
    @{ Name = 'libraw-omp'; Exe = "$b\libraw\bin\libraw_omp_baseline.exe"; Args = @() },
    @{ Name = 'rawler';     Exe = "$b\rawler\target\release\rawler-baseline.exe"; Args = @() },
    @{ Name = 'rawspeed';   Exe = "$b\rawspeed\bin\rawspeed_baseline.exe"; Args = @('--cameras', "$b\rawspeed\bin\cameras.xml") },
    @{ Name = 'rawmakase';  Exe = "$b\rawmakase\target\release\rawmakase-baseline.exe"; Args = @() },
    @{ Name = 'lamaraw';   Exe = "$root\lamaraw.exe"; Args = @('bench') }
)
foreach ($t in $tools) { if (-not (Test-Path $t.Exe)) { Write-Warning ("not built: " + $t.Name + " (" + $t.Exe + ")") } }
$tools = @($tools | Where-Object { Test-Path $_.Exe })

# Common columns, looked up by header name because each tool prints its own columns.
$cols = 'decoder','version','file','status','make','model','raw_width','raw_height','cpp','black','white','cfa','raw_hash','raw_samples','read_ms_median','decode_ms_median','decode_ms_min','cpu_ms_median','threads','runs'
$alias = @{ raw_width = @('raw_width','width'); raw_height = @('raw_height','height'); white = @('white','maximum'); read_ms_median = @('read_ms_median','read_ms'); decode_ms_median = @('decode_ms_median','decode_ms') }
$rows = @($cols -join "`t")

function Convert-Row([string[]]$lines) {
    $h = $lines[0] -split "`t"
    $out = @()
    foreach ($line in ($lines | Select-Object -Skip 1)) {
        if (-not $line) { continue }
        $v = $line -split "`t"
        $map = @{}
        for ($i = 0; $i -lt $h.Count; $i++) { $map[$h[$i]] = if ($i -lt $v.Count) { $v[$i] } else { '' } }
        $r = foreach ($c in $cols) {
            $names = if ($alias.ContainsKey($c)) { $alias[$c] } else { @($c) }
            $val = ''
            foreach ($n in $names) { if ($map.ContainsKey($n)) { $val = $map[$n]; break } }
            ($val -replace "[`r`n]", '/')
        }
        $out += ($r -join "`t")
    }
    return $out
}

foreach ($f in $files) {
    if (-not (Test-Path -LiteralPath $f)) { Write-Warning "missing $f"; continue }
    # Warm the file cache once with each tool before timing.
    foreach ($t in $tools) { & $t.Exe @($t.Args) --runs 1 $f 2>$null | Out-Null }
    foreach ($t in $tools) {
        $o = @(& $t.Exe @($t.Args) --runs $Runs $f 2>$null | ForEach-Object { "$_" })
        if ($o.Count -ge 2) {
            $rows += Convert-Row $o
        } else {
            # A decoder that crashed leaves no row; record the exit code instead of dropping the result.
            $fail = foreach ($c in $cols) {
                switch ($c) {
                    'decoder' { $t.Name }
                    'file' { $f }
                    'status' { "error(process exited with code $LASTEXITCODE and no output)" }
                    default { '' }
                }
            }
            $rows += ($fail -join "`t")
        }
        $rows | Set-Content -Encoding utf8 $Out
        Write-Host ($t.Name + "  " + (Split-Path $f -Leaf))
    }
}
$rows | Set-Content -Encoding utf8 $Out
Write-Host "wrote $Out"
