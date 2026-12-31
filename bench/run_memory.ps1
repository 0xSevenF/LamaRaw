# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
#
# Peak memory of every decoder: one fresh process per tool per file, sequential, --runs 1.
# usage: powershell -File bench\run_memory.ps1 [-List file1.txt,file2.txt] [-Out bench\results\memory.tsv]
# Default: corpus\tiers\standard.txt -> bench\results\memory.tsv.
# MB = 1024 * 1024 bytes.
param(
    [string[]]$List = @(),
    [string]$Out = "",
    [int]$TimeoutSeconds = 300
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if ($List.Count -eq 0) { $List = @((Join-Path $root 'corpus\tiers\standard.txt')) }
if (-not $Out) { $Out = Join-Path $root 'bench\results\memory.tsv' }
if (-not [IO.Path]::IsPathRooted($Out)) { $Out = [IO.Path]::GetFullPath((Join-Path (Get-Location).ProviderPath $Out)) }
New-Item -ItemType Directory -Force (Split-Path $Out -Parent) | Out-Null

# .NET Process memory properties return zero after the process exits (Windows PowerShell 5.1).
# Query the retained process handle instead; the OS keeps the exact peak counters.
if (-not ('LamaRawMemory.Counters' -as [type])) {
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
namespace LamaRawMemory {
 public static class Counters {
  [StructLayout(LayoutKind.Sequential)]
  public struct PMC {
   public uint cb; public uint PageFaultCount;
   public UIntPtr PeakWorkingSetSize; public UIntPtr WorkingSetSize;
   public UIntPtr QuotaPeakPagedPoolUsage; public UIntPtr QuotaPagedPoolUsage;
   public UIntPtr QuotaPeakNonPagedPoolUsage; public UIntPtr QuotaNonPagedPoolUsage;
   public UIntPtr PagefileUsage; public UIntPtr PeakPagefileUsage;
   public UIntPtr PrivateUsage;
  }
  [DllImport("psapi.dll", SetLastError=true)]
  public static extern bool GetProcessMemoryInfo(IntPtr process, out PMC counters, uint size);
 }
}
"@
}

# Same executables and arguments as run_baselines.ps1.
$b = Join-Path $root 'bench\baselines'
$tools = @(
    @{ Name = 'lamaraw';   Exe = "$root\lamaraw.exe"; Args = @('bench') },
    @{ Name = 'libraw-st';  Exe = "$b\libraw\bin\libraw_st_baseline.exe";  Args = @() },
    @{ Name = 'libraw-omp'; Exe = "$b\libraw\bin\libraw_omp_baseline.exe"; Args = @() },
    @{ Name = 'rawspeed';   Exe = "$b\rawspeed\bin\rawspeed_baseline.exe"; Args = @('--cameras', "$b\rawspeed\bin\cameras.xml") },
    @{ Name = 'rawler';     Exe = "$b\rawler\target\release\rawler-baseline.exe"; Args = @() },
    @{ Name = 'rawmakase';  Exe = "$b\rawmakase\target\release\rawmakase-baseline.exe"; Args = @() }
)

$fileSet = New-Object System.Collections.Specialized.OrderedDictionary
foreach ($l in $List) {
    foreach ($line in (Get-Content -LiteralPath $l)) {
        $x = $line.Trim()
        if ($x -and -not $x.StartsWith('#') -and -not $fileSet.Contains($x)) { $fileSet.Add($x, $true) }
    }
}
$files = @($fileSet.Keys)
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

$inv = [Globalization.CultureInfo]::InvariantCulture
function MB($bytes) {
    if ($null -eq $bytes) { return '' }
    return ([double]$bytes / 1MB).ToString('0.00', $inv)
}
function Clean([string]$s) { if ($null -eq $s) { return '' }; return ($s -replace "[\r\n\t]+", ' ').Trim() }
function Quote([string]$s) {
    if ($s.Contains('"')) { throw "Unsupported quote in argument: $s" }
    if ($s -eq '' -or $s -match '\s') { return '"' + $s + '"' }
    return $s
}

$cols = @('file','format','decoder','result','status','exit_code','model','data','file_bytes','file_mb','raw_samples','raw_buffer_mb','reference_raw_buffer_mb','peak_working_set_mb','peak_private_mb','overhead_working_set_mb','overhead_private_mb','reference_overhead_working_set_mb','reference_overhead_private_mb','raw_hash')
$all = New-Object System.Collections.Generic.List[object]
function Save-Results {
    $lines = New-Object System.Collections.Generic.List[string]
    $lines.Add(($cols -join "`t"))
    foreach ($r in $all) { $lines.Add((@($cols | ForEach-Object { Clean ([string]$r[$_]) }) -join "`t")) }
    [IO.File]::WriteAllLines($Out, $lines, (New-Object Text.UTF8Encoding($false)))
}

function Measure-Tool($t, [string]$f) {
    $row = [ordered]@{}
    foreach ($c in $cols) { $row[$c] = '' }
    $row.file = $f
    $row.format = [IO.Path]::GetExtension($f).TrimStart('.').ToUpperInvariant()
    $row.decoder = $t.Name
    if (-not (Test-Path -LiteralPath $f -PathType Leaf)) { $row.result='missing'; $row.status='file missing'; return @{ Row=$row } }
    $size = (Get-Item -LiteralPath $f).Length
    $row.file_bytes = $size
    $row.file_mb = MB $size
    if (-not (Test-Path -LiteralPath $t.Exe)) { $row.result='not_built'; $row.status='decoder executable missing'; return @{ Row=$row } }

    $argv = @($t.Args) + @('--runs','1',$f)
    $psi = New-Object Diagnostics.ProcessStartInfo
    $psi.FileName = $t.Exe
    $psi.Arguments = (@($argv | ForEach-Object { Quote ([string]$_) }) -join ' ')
    $psi.WorkingDirectory = $root
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.StandardOutputEncoding = [Text.Encoding]::UTF8
    $psi.StandardErrorEncoding = [Text.Encoding]::UTF8

    $p = New-Object Diagnostics.Process
    $p.StartInfo = $psi
    try {
        [void]$p.Start()
        $handle = $p.Handle
        $stdout = $p.StandardOutput.ReadToEndAsync()
        $stderr = $p.StandardError.ReadToEndAsync()
        $timedOut = -not $p.WaitForExit($TimeoutSeconds * 1000)
        if ($timedOut) { try { $p.Kill() } catch {} }
        $p.WaitForExit()
        $c = New-Object LamaRawMemory.Counters+PMC
        $c.cb = [uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
        if (-not [LamaRawMemory.Counters]::GetProcessMemoryInfo($handle, [ref]$c, $c.cb)) {
            throw "GetProcessMemoryInfo failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
        }
        $ws = [double]$c.PeakWorkingSetSize.ToUInt64()
        $priv = [double]$c.PeakPagefileUsage.ToUInt64()
        if ($ws -le 0) { throw "No peak working set returned for $($t.Name)" }
        $row.peak_working_set_mb = MB $ws
        $row.peak_private_mb = MB $priv
        $row.exit_code = $p.ExitCode

        $lines = @($stdout.Result -split "\r?\n" | Where-Object { $_ -ne '' })
        $map = @{}
        if ($lines.Count -ge 2) {
            $heads = $lines[0] -split "`t"
            $vals = $lines[1] -split "`t"
            for ($i=0; $i -lt $heads.Count -and $i -lt $vals.Count; $i++) { $map[$heads[$i]] = $vals[$i] }
        }
        $status = [string]$map['status']
        if (-not $status) { $status = Clean $stderr.Result; if (-not $status) { $status = "exit $($p.ExitCode)" } }
        $row.status = Clean $status
        $samples = [double]0
        if ($timedOut) { $row.result = 'timeout' }
        elseif ($status -eq 'ok' -and $p.ExitCode -eq 0 -and [double]::TryParse([string]$map['raw_samples'], [Globalization.NumberStyles]::Integer, $inv, [ref]$samples) -and $samples -gt 0) {
            $row.result = 'ok'
        }
        elseif ($status -eq 'ok' -and $p.ExitCode -eq 0) {
            # Some tools omit sample counts for float output; the decode itself succeeded.
            $row.result = 'ok'
        }
        elseif ($status -match 'unsupported|not yet implemented|not supported|not implemented') { $row.result = 'unsupported' }
        else { $row.result = 'error' }

        $row.model = Clean ([string]$map['model'])
        $row.data = Clean ([string]$map['data'])
        $buffer = $null
        if ($row.result -eq 'ok') {
            $row.raw_hash = Clean ([string]$map['raw_hash'])
            if ($samples -gt 0) {
                $row.raw_samples = [string]$map['raw_samples']
                $buffer = $samples * 2
                $row.raw_buffer_mb = MB $buffer
                $row.overhead_working_set_mb = MB ($ws - $buffer)
                $row.overhead_private_mb = MB ($priv - $buffer)
            }
        }
        $dim = [double]0
        $w = if ($map.ContainsKey('raw_width')) { $map['raw_width'] } else { $map['width'] }
        $h = if ($map.ContainsKey('raw_height')) { $map['raw_height'] } else { $map['height'] }
        $cpp = if ($map['cpp'] -match '^[1-9][0-9]*$') { [double]$map['cpp'] } else { 1 }
        if ($row.result -eq 'ok' -and $w -match '^[1-9][0-9]*$' -and $h -match '^[1-9][0-9]*$') { $dim = [double]$w * [double]$h * $cpp }
        return @{ Row=$row; WS=$ws; Private=$priv; Samples=$samples; Dim=$dim }
    } finally { $p.Dispose() }
}

Write-Host ("memory benchmark: " + $files.Count + " files x " + $tools.Count + " tools")
foreach ($f in $files) {
    $group = @()
    foreach ($t in $tools) {
        $m = Measure-Tool $t $f
        $group += ,$m
        Write-Host ("{0}  {1}  {2}  ws={3} MB  private={4} MB" -f (Split-Path $f -Leaf), $t.Name, $m.Row.result, $m.Row.peak_working_set_mb, $m.Row.peak_private_mb)
        if ($m.Row.result -eq 'missing') { break }
    }
    # Common reference for a file: first successful decoder in tool order (LamaRaw, LibRaw ST,
    # LibRaw OMP, RawSpeed, rawler, RAWmakase). Own-output overhead is recorded separately.
    $ref = $null
    foreach ($m in $group) {
        if ($m.Row.result -eq 'ok') {
            if ($m.Samples -gt 0) { $ref = $m.Samples * 2; break }
            if ($null -eq $ref -and $m.Dim -gt 0) { $ref = $m.Dim * 2 }
        }
    }
    foreach ($m in $group) {
        if ($null -ne $ref) {
            $m.Row.reference_raw_buffer_mb = MB $ref
            if ($m.Row.result -eq 'ok') {
                $m.Row.reference_overhead_working_set_mb = MB ($m.WS - $ref)
                $m.Row.reference_overhead_private_mb = MB ($m.Private - $ref)
            }
        }
        $all.Add($m.Row)
    }
    Save-Results
}
Save-Results
Write-Host "wrote $Out"
