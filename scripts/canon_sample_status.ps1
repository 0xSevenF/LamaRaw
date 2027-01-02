# SPDX-License-Identifier: LGPL-2.1-or-later
# A distinct-input view of the Canon standard and supplemental evidence ledgers.
# No inference of support, decoder runs or changes to the strict consensus gate.
[CmdletBinding()]
param([switch]$Check)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$tab = [char]9
$modePath = Join-Path $root 'cameras/coverage/camera_mode_backlog.tsv'
$stagePath = Join-Path $root 'cameras/coverage/canon_native_stage_evidence.tsv'
$report = Join-Path $root 'cameras/coverage/canon_sample_status.tsv'
$inputs = @{}
$stages = @{}
function Tsv([object[]]$cells) {
    ($cells | ForEach-Object {
        $v = [string]$_
        if ($v -match '[\t\r\n]') { throw 'Invalid TSV cell' }
        if ($v -eq '') { '-' } else { $v }
    }) -join $tab
}
$rows = @(Import-Csv -LiteralPath $modePath -Delimiter $tab | Where-Object make -CEQ 'Canon')
foreach ($r in $rows) {
    if ($r.sha256 -cnotmatch '^[0-9a-f]{64}$' -or $inputs.ContainsKey($r.sha256)) { throw 'Invalid or duplicate Canon input' }
    $inputs[$r.sha256] = $r
}
foreach ($r in Import-Csv -LiteralPath $stagePath -Delimiter $tab) {
    if (!$inputs.ContainsKey($r.sha256) -or $r.model -cne $inputs[$r.sha256].model) { throw 'Unknown Canon stage input or model' }
    if ($r.stage_status -cnotin @('native_exact','disputed_explained','provisional')) { throw 'Unknown Canon stage status' }
    if (!$stages.ContainsKey($r.sha256)) { $stages[$r.sha256] = @() }
    if (@($stages[$r.sha256] | Where-Object native_stage -CEQ $r.native_stage).Count) { throw 'Duplicate Canon input/stage' }
    $stages[$r.sha256] += $r
}
$counts = [ordered]@{ consensus_exact = 0; native_exact_stage = 0; dispute_explained = 0; provisional_stage = 0; needs_pixel_proof = 0 }
$lines = New-Object 'System.Collections.Generic.List[string]'
$lines.Add((Tsv @('sha256','model','format','variant','standard_pixel_status','reference_agreement','distinct_input_category','native_exact_stage_count','explained_stage_count','provisional_stage_count','metadata_status','performance_status','next_pixel_gate','standard_evidence','supplemental_evidence')))
foreach ($r in $rows) {
    $s = if ($stages.ContainsKey($r.sha256)) { @($stages[$r.sha256]) } else { @() }
    $exact = @($s | Where-Object stage_status -CEQ 'native_exact').Count
    $explained = @($s | Where-Object stage_status -CEQ 'disputed_explained').Count
    $provisional = @($s | Where-Object stage_status -CEQ 'provisional').Count
    $cat = 'needs_pixel_proof'; $next = 'run or resolve standard reference comparison'
    if ($r.pixel_status -ceq 'exact') {
        $cat = 'consensus_exact'; $next = 'standard pixel gate passed for this input'
    } elseif ($exact -gt 0) {
        $cat = 'native_exact_stage'; $next = 'retain distinct native stage; unlike references are not standard consensus'
    } elseif ($explained -gt 0) {
        $cat = 'dispute_explained'; $next = 'retain explained reference semantics; do not force consensus'
    } elseif ($provisional -gt 0) {
        $cat = 'provisional_stage'; $next = 'seek further same-stage reference evidence; standard gate not met'
    }
    $counts[$cat]++
    [string[]]$links = @($s | ForEach-Object { $_.evidence } | Sort-Object -Unique)
    $lines.Add((Tsv @($r.sha256,$r.model,$r.format,$r.variant,$r.pixel_status,$r.reference_agreement,$cat,$exact,$explained,$provisional,$r.metadata_status,$r.performance_status,$next,$r.evidence,($links -join '; '))))
}
$body = ($lines.ToArray() -join "`n") + "`n"
if ($Check) {
    if (!(Test-Path -LiteralPath $report) -or [IO.File]::ReadAllText($report).Replace("`r",'') -cne $body) { throw 'Canon sample status is stale; regenerate with scripts/camera_backlog.ps1' }
} else { [IO.File]::WriteAllText($report,$body,(New-Object Text.UTF8Encoding($false))) }
$parts = $counts.GetEnumerator() | ForEach-Object { "$($_.Key)=$($_.Value)" }
Write-Host "Canon distinct inputs: $($rows.Count); $($parts -join ', ')"
