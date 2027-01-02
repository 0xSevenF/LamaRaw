# SPDX-License-Identifier: LGPL-2.1-or-later
# Deterministic inventory from checked-in camera records, corpus and proof ledger.
# No downloads, decoder runs, or inferred compatibility.
[CmdletBinding()]
param([switch]$Check)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$tab = [string][char]9
$lf = [string][char]10
$utf8 = New-Object Text.UTF8Encoding($false)
$models = @{}
$proof = @{}
$seen = @{}
$priority = @{ Canon = 1; Nikon = 2; Sony = 3; Fujifilm = 4; Leica = 5 }
function Model-Key([string]$make, [string]$model) {
    return $make.Trim().ToUpperInvariant() + $tab + $model.Trim().ToUpperInvariant()
}
function Rank([string]$make) {
    if ($priority.ContainsKey($make)) { return ('{0:D2}' -f $priority[$make]) }
    return '06'
}
function Get-Model([string]$make, [string]$model) {
    if (!$make.Trim() -or !$model.Trim()) { throw 'Empty camera identity' }
    $key = Model-Key $make $model
    if (!$models.ContainsKey($key)) {
        $models[$key] = [ordered]@{
            make = $make; model = $model; db_records = 0
            hints = New-Object 'System.Collections.Generic.List[string]'
            samples = 0; exact = 0; metadata_partial = 0; metadata_verified = 0
            benchmarked = 0; formats = @{}
        }
    }
    return $models[$key]
}
function Tsv([object[]]$cells) {
    $out = foreach ($cell in $cells) {
        $v = [string]$cell
        if ($v -eq '') { $v = '-' }
        if ($v -match '[\t\r\n]') { throw 'Invalid TSV cell' }
        $v
    }
    return ($out -join $tab)
}
function Save-Report([string]$relative, [string[]]$lines) {
    $p = Join-Path $root $relative
    $s = ($lines -join $lf) + $lf
    if ($Check) {
        if (!(Test-Path -LiteralPath $p) -or [IO.File]::ReadAllText($p).Replace([string][char]13,'') -cne $s) {
            throw "$relative is stale; run scripts/camera_backlog.ps1 and commit the regenerated reports"
        }
    } else {
        [IO.File]::WriteAllText($p, $s, $utf8)
    }
}
# The repository uses quoted TOML basic strings for make/model/mode names.
# Parse those fields only; fail closed if a record lacks an identity or name.
$dbCount = 0; $hintCount = 0
foreach ($file in Get-ChildItem (Join-Path $root 'cameras/src') -Filter '*.toml' -File | Sort-Object Name) {
    $make = ''; $camera = $null; $section = ''; $pending = $false
    foreach ($line in Get-Content -LiteralPath $file.FullName -Encoding UTF8) {
        if ($line -match '^\s*make\s*=\s*(".*")\s*$') {
            $make = ConvertFrom-Json $Matches[1]
        } elseif ($line -match '^\s*\[\[camera\]\]\s*$') {
            if ($pending) { throw 'Incomplete camera or mode record' }
            $section = 'camera'; $camera = $null; $pending = $true
        } elseif ($line -match '^\s*\[\[camera\.mode\]\]\s*$') {
            if ($pending -or $null -eq $camera) { throw 'Mode before complete camera record' }
            $section = 'mode'; $pending = $true
        } elseif ($section -eq 'camera' -and $pending -and $line -match '^\s*model\s*=\s*(".*")\s*$') {
            $camera = Get-Model $make (ConvertFrom-Json $Matches[1])
            $camera.db_records++; $dbCount++; $pending = $false
        } elseif ($section -eq 'mode' -and $pending -and $line -match '^\s*name\s*=\s*(".*")\s*$') {
            $camera.hints.Add([string](ConvertFrom-Json $Matches[1])); $hintCount++; $pending = $false
        }
    }
    if ($pending) { throw 'Incomplete final camera or mode record' }
}
foreach ($e in Import-Csv (Join-Path $root 'cameras/coverage/camera_evidence.tsv') -Delimiter ([char]9)) {
    if ($e.sha256 -cnotmatch '^[0-9a-f]{64}$' -or $proof.ContainsKey($e.sha256)) { throw 'Invalid or duplicate evidence SHA-256' }
    if ($e.test_commit -cnotmatch '^[0-9a-f]{40}$') { throw 'Evidence must identify the tested commit' }
    if ($e.pixel_status -notin @('exact','mismatch','unsupported','error','not_run') -or
        $e.metadata_status -notin @('not_run','partial','verified','mismatch') -or
        $e.performance_status -notin @('not_run','measured') -or
        !$e.evidence -or !$e.platform) { throw 'Incomplete evidence ledger row' }
    & git -C $root merge-base --is-ancestor $e.test_commit HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Evidence commit must be in the current Git history' }
    foreach ($path in ($e.evidence -split '; ')) {
        if ($path -notmatch '^(docs|bench)/[a-zA-Z0-9._/-]+$' -or
            $path -match '(^|/)\.\.(/|$)' -or !(Test-Path -LiteralPath (Join-Path $root $path) -PathType Leaf)) {
            throw "Evidence document is missing or invalid: $path"
        }
    }
    if ($e.pixel_status -eq 'exact' -and $e.actual_fnv -cnotmatch '^[0-9a-f]{16}$') { throw 'Exact evidence requires an actual hash' }
    if ($e.pixel_status -ne 'exact' -and ($e.metadata_status -eq 'verified' -or $e.performance_status -eq 'measured')) {
        throw 'Verification and benchmarks require exact pixel evidence for this sample'
    }
    $proof[$e.sha256] = $e
}
$modeMap = @{}
foreach ($r in Import-Csv (Join-Path $root 'corpus/manifest.tsv') -Delimiter ([char]9)) {
    # CC0 physical camera files only, including the six pinned CR3 fixtures.
    # Exclude generated/generic JPEG/TIFF test assets.
    $canonSupplement = $r.fetch_kind -ceq 'direct' -and $r.format -ceq 'cr3' -and $r.make -ceq 'Canon' -and $r.source_url -cmatch '^https://raw\.githubusercontent\.com/WeTransfer/format_parser/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3/Canon%20EOS%20R(10|5|7)%20%28(CRAW|RAW)%29\.CR3$'
    if ($r.license -ne 'CC0 1.0' -or ($r.source_url -notlike 'https://rawdb.dnglab.org/*' -and -not $canonSupplement)) { continue }
    if ($r.sha256 -cnotmatch '^[0-9a-f]{64}$' -or $seen.ContainsKey($r.sha256)) { throw 'Invalid or duplicate physical sample SHA-256' }
    $seen[$r.sha256] = $true
    $m = Get-Model $r.make $r.model
    $m.samples++; $m.formats[$r.format] = $true
    $ref = $r.hash_agreement
    $pixel = 'not_run'; $metadata = 'not_run'; $perf = 'not_run'; $commit = ''; $actual = ''; $platform = ''; $evidence = ''
    if ($proof.ContainsKey($r.sha256)) {
        $e = $proof[$r.sha256]
        $pixel = $e.pixel_status; $metadata = $e.metadata_status; $perf = $e.performance_status
        $commit = $e.test_commit; $actual = $e.actual_fnv; $platform = $e.platform; $evidence = $e.evidence
        if ($pixel -eq 'exact') {
            # A decoder that cannot decode the format has no vote. Require
            # live-LibRaw-backed consensus from at least two recorded
            # successful independent reference decoders; every recorded
            # success must match, and a disputed manifest can never pass.
            $successful = 0
            foreach ($baseline in @('libraw','rawmakase','rawspeed','rawler')) {
                if ($r.($baseline + '_status') -ne 'ok') { continue }
                $hash = $r.($baseline + '_hash')
                if ($hash -cnotmatch '^[0-9a-f]{16}$' -or $hash -cne $actual) {
                    throw "Exact evidence conflicts with reference manifest: $($r.sha256)"
                }
                $successful++
            }
            if ($r.hash_agreement -ne 'agree' -or $r.libraw_status -ne 'ok' -or $successful -lt 2) {
                throw "Exact evidence lacks independent reference consensus: $($r.sha256)"
            }
            $m.exact++
        }
        if ($metadata -eq 'partial') { $m.metadata_partial++ }
        if ($metadata -eq 'verified') { $m.metadata_verified++ }
        if ($perf -eq 'measured') { $m.benchmarked++ }
    }
    $key = (Rank $r.make) + $tab + (Model-Key $r.make $r.model) + $tab + $r.format + $tab + $r.sha256
    $modeMap[$key] = Tsv @((Rank $r.make),$r.make,$r.model,$r.format,$r.variant,$r.sha256,$ref,$r.libraw_hash,$pixel,$metadata,$perf,$actual,$commit,$platform,$evidence)
}
foreach ($sha in $proof.Keys) {
    if (!$seen.ContainsKey($sha)) { throw "Evidence sample no longer appears in the physical corpus: $sha" }
}
$modeLines = New-Object 'System.Collections.Generic.List[string]'
$modeLines.Add((Tsv @('priority','make','model','format','variant','sha256','reference_agreement','reference_fnv','pixel_status','metadata_status','performance_status','actual_fnv','test_commit','platform','evidence')))
[string[]]$keys = @($modeMap.Keys)
[Array]::Sort($keys,[StringComparer]::Ordinal)
foreach ($key in $keys) { $modeLines.Add($modeMap[$key]) }
$modelMap = @{}
foreach ($m in $models.Values) {
    [string[]]$formats = @($m.formats.Keys); [Array]::Sort($formats,[StringComparer]::Ordinal)
    [string[]]$hints = @($m.hints.ToArray()); [Array]::Sort($hints,[StringComparer]::Ordinal)
    $state = if ($m.samples -eq 0) { 'sample_needed' } elseif ($m.exact -eq 0) { 'unverified' } elseif ($m.exact -lt $m.samples) { 'some_samples_exact' } else { 'all_listed_samples_exact' }
    $key = (Rank $m.make) + $tab + (Model-Key $m.make $m.model)
    $modelMap[$key] = Tsv @((Rank $m.make),$m.make,$m.model,$m.db_records,$hints.Count,($hints -join '; '),($formats -join ', '),$m.samples,$m.exact,$m.metadata_partial,$m.metadata_verified,$m.benchmarked,$state)
}
$modelLines = New-Object 'System.Collections.Generic.List[string]'
$modelLines.Add((Tsv @('priority','make','model','database_records','database_mode_hints','database_mode_hint_names','sample_formats','public_samples','exact_samples','partial_metadata_samples','verified_metadata_samples','benchmarked_samples','backlog_state')))
[string[]]$keys = @($modelMap.Keys)
[Array]::Sort($keys,[StringComparer]::Ordinal)
foreach ($key in $keys) { $modelLines.Add($modelMap[$key]) }
Save-Report 'cameras/coverage/camera_backlog.tsv' $modelLines.ToArray()
Save-Report 'cameras/coverage/camera_mode_backlog.tsv' $modeLines.ToArray()
Write-Host "Camera backlog: $($dbCount) database records, $hintCount database-mode hints, $($models.Count) distinct make/model labels, $($seen.Count) physical samples, $($proof.Count) evidence rows."
