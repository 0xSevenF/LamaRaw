# SPDX-License-Identifier: LGPL-2.1-or-later
# Validate the supplemental evidence ledger without changing consensus coverage.
[CmdletBinding()]
param([switch]$SelfTest)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$tab = [char]9
$ledger = Join-Path $root 'cameras/coverage/canon_native_stage_evidence.tsv'
$columns = 'sha256','model','native_stage','width','height','coded_bits','serialized_representation','native_fnv','native_sha256','stage_status','reference_basis','test_commit','evidence'
if ((Get-Content -LiteralPath $ledger -TotalCount 1 -Encoding UTF8) -cne ($columns -join $tab)) {
    throw 'Unexpected native-stage evidence schema'
}
$physical = @{}
foreach ($r in Import-Csv (Join-Path $root 'corpus/manifest.tsv') -Delimiter $tab) {
    $supplement = $r.fetch_kind -ceq 'direct' -and $r.format -ceq 'cr3' -and $r.source_url -cmatch '^https://raw\.githubusercontent\.com/WeTransfer/format_parser/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3/Canon%20EOS%20R(10|5|7)%20%28(CRAW|RAW)%29\.CR3$'
    if ($r.make -ne 'Canon' -or $r.license -ne 'CC0 1.0' -or ($r.source_url -notlike 'https://rawdb.dnglab.org/*' -and -not $supplement)) { continue }
    if ($r.sha256 -cnotmatch '^[0-9a-f]{64}$' -or $physical.ContainsKey($r.sha256)) { throw 'Invalid or duplicate Canon corpus SHA-256' }
    $physical[$r.sha256] = $r
}
function Test-NativeStages([object[]]$rows) {
    if ($rows.Count -eq 0) { throw 'Native-stage evidence is empty' }
    $keys = @{}
    $commits = @{}
    $evidenceCache = @{}
    foreach ($r in $rows) {
        if ($r.sha256 -cnotmatch '^[0-9a-f]{64}$' -or !$physical.ContainsKey($r.sha256)) { throw 'Native-stage sample must be a SHA-pinned Canon corpus member' }
        if ($r.model -ne $physical[$r.sha256].model) { throw 'Native-stage model differs from corpus identity' }
        if ($r.native_stage -cnotmatch '^[a-z0-9]+(-[a-z0-9]+)+$') { throw 'Invalid native-stage identifier' }
        $key = $r.sha256 + ':' + $r.native_stage
        if ($keys.ContainsKey($key)) { throw 'Duplicate native-stage proof' }
        $keys[$key] = $true
        $width = [uint32]0; $height = [uint32]0; $bits = [uint32]0
        if (![uint32]::TryParse($r.width,[ref]$width) -or $width -eq 0 -or
            ![uint32]::TryParse($r.height,[ref]$height) -or $height -eq 0 -or
            ![uint32]::TryParse($r.coded_bits,[ref]$bits) -or $bits -lt 1 -or $bits -gt 32) { throw 'Invalid native-stage geometry or coded bits' }
        if ($r.native_fnv -cnotmatch '^[0-9a-f]{16}$' -or $r.native_sha256 -cnotmatch '^[0-9a-f]{64}$') { throw 'Native-stage proof requires complete FNV and SHA-256 digests' }
        if ($r.stage_status -cnotin @('native_exact','provisional','disputed_explained') -or
            [string]::IsNullOrWhiteSpace($r.serialized_representation) -or $r.serialized_representation -eq '-' -or
            [string]::IsNullOrWhiteSpace($r.reference_basis) -or $r.reference_basis -eq '-') { throw 'Incomplete native-stage contract' }
        if ($r.stage_status -ceq 'disputed_explained' -and $physical[$r.sha256].hash_agreement -notlike 'disagree:*') { throw 'An explained dispute requires an actual manifest disagreement' }
        if ($r.test_commit -cnotmatch '^[0-9a-f]{40}$') { throw 'Native-stage proof requires exact tested commit' }
        if (!$commits.ContainsKey($r.test_commit)) {
            # Quiet verification avoids native stderr exceptions in Windows PowerShell
            # when the evidence names a nonexistent object (a negative test case).
            $null = & git -C $root rev-parse --verify --quiet ($r.test_commit + '^{commit}')
            if ($LASTEXITCODE -ne 0) { throw 'Native-stage proof commit is not in current history' }
            & git -C $root merge-base --is-ancestor $r.test_commit HEAD 2>$null
            if ($LASTEXITCODE -ne 0) { throw 'Native-stage proof commit is not in current history' }
            $commits[$r.test_commit] = $true
        }
        # Require a linked, auditable measurement record containing input and
        # both output digests together, not just a plausible-looking digest.
        if ($r.evidence -cnotmatch '^bench/evidence/[a-zA-Z0-9._/-]+\.tsv$' -or $r.evidence -match '(^|/)\.\.(/|$)') { throw 'Invalid native-stage evidence path' }
        if (!$evidenceCache.ContainsKey($r.evidence)) {
            $path = Join-Path $root $r.evidence
            if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw 'Native-stage evidence document is missing' }
            $evidenceCache[$r.evidence] = @(Get-Content -LiteralPath $path -Encoding UTF8)
        }
        $match = $false
        foreach ($line in $evidenceCache[$r.evidence]) {
            $cells = $line -split $tab
            if ($cells -ccontains $r.sha256 -and $cells -ccontains $r.native_fnv -and $cells -ccontains $r.native_sha256) { $match = $true; break }
        }
        if (!$match) { throw 'Native-stage input and output digests do not share a linked evidence row' }
    }
}
$rows = @(Import-Csv $ledger -Delimiter $tab)
Test-NativeStages $rows
$exact = @($rows | Where-Object stage_status -CEQ 'native_exact').Count
$provisional = @($rows | Where-Object stage_status -CEQ 'provisional').Count
$disputed = @($rows | Where-Object stage_status -CEQ 'disputed_explained').Count
Write-Host "Canon native-stage supplement: $($rows.Count) validated evidence records ($exact native_exact, $provisional provisional, $disputed disputed_explained); not added to consensus totals."
if ($SelfTest) {
    function Expect-Rejection([object[]]$testRows,[string]$expected) {
        $thrown = $false
        try { Test-NativeStages $testRows } catch {
            if ($_.Exception.Message -notlike "*$expected*") { throw }
            $thrown = $true
        }
        if (!$thrown) { throw "Native-stage checker accepted invalid input: $expected" }
    }
    $original = $rows[0]
    Expect-Rejection @($original,$original) 'Duplicate native-stage proof'
    $negative = [ordered]@{
        sha256 = @(('0' * 64),'SHA-pinned Canon corpus member')
        model = @('Wrong camera','differs from corpus identity')
        native_stage = @('bad stage','Invalid native-stage identifier')
        width = @('0','Invalid native-stage geometry')
        coded_bits = @('33','Invalid native-stage geometry')
        native_fnv = @('123','complete FNV and SHA-256 digests')
        native_sha256 = @(('0' * 64),'do not share a linked evidence row')
        stage_status = @('exact','Incomplete native-stage contract')
        test_commit = @(('0' * 40),'not in current history')
        evidence = @('bench/evidence/../irrelevant.tsv','Invalid native-stage evidence path')
    }
    foreach ($name in $negative.Keys) {
        $bad = $original | Select-Object -Property *
        $bad.$name = $negative[$name][0]
        Expect-Rejection @($bad) $negative[$name][1]
    }
    Write-Host "Canon native-stage checker: $($negative.Count + 1) negative controls rejected."
}
