# SPDX-License-Identifier: LGPL-2.1-or-later
# Check content-identical transport aliases without weakening existing proof ancestry gates.
[CmdletBinding()]
param([switch]$SelfTest)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$ledger = Join-Path $root 'cameras/coverage/imported_test_commit_provenance.tsv'
$columns = 'original_commit','transported_commit','tree_sha','original_commit_base64'
$tab = [char]9
if (!(Test-Path -LiteralPath $ledger -PathType Leaf)) { throw 'Transport provenance map is missing' }
if ((Get-Content -LiteralPath $ledger -TotalCount 1 -Encoding UTF8) -cne ($columns -join $tab)) {
    throw 'Unexpected transport provenance schema'
}
function Test-TransportedProvenance([object[]]$rows) {
    if ($rows.Count -eq 0) { throw 'Transport provenance map is empty' }
    $originals = @{}; $aliases = @{}
    foreach ($r in $rows) {
        foreach ($field in @('original_commit','transported_commit','tree_sha')) {
            if ($r.$field -cnotmatch '^[0-9a-f]{40}$') { throw 'Transport provenance requires canonical lowercase SHA-1' }
        }
        if ($r.original_commit -ceq $r.transported_commit) { throw 'Transported alias must have a distinct identity' }
        if ($originals.ContainsKey($r.original_commit)) { throw 'Duplicate original transport identity' }
        if ($aliases.ContainsKey($r.transported_commit)) { throw 'Duplicate transported alias identity' }
        $originals[$r.original_commit] = $true
        $aliases[$r.transported_commit] = $true
    }
    foreach ($r in $rows) {
        if ($aliases.ContainsKey($r.original_commit)) { throw 'Original identity cannot also be a transported alias' }
        try { $bytes = [Convert]::FromBase64String($r.original_commit_base64) } catch { throw 'Invalid original commit base64' }
        if ($bytes.Length -lt 46 -or [Convert]::ToBase64String($bytes) -cne $r.original_commit_base64) {
            throw 'Invalid original commit base64'
        }
        # The Git commit object's first raw header is an ASCII tree line. Do not
        # decode/re-encode the remaining metadata (including Unicode or signatures).
        $header = [Text.Encoding]::ASCII.GetString($bytes,0,46)
        if ($header -cne ('tree ' + $r.tree_sha + "`n")) { throw 'Original commit tree differs from recorded tree' }
        $nonce = Join-Path ([IO.Path]::GetTempPath()) ('lamaraw-provenance-' + [Guid]::NewGuid().ToString('N'))
        try {
            [IO.File]::WriteAllBytes($nonce,$bytes)
            # No -w: hash the exact original metadata without installing a Git object.
            $originalHash = & git -C $root hash-object -t commit --no-filters -- $nonce 2>$null
            if ($LASTEXITCODE -ne 0 -or $originalHash -cne $r.original_commit) {
                throw 'Original commit object hash differs from recorded original'
            }
        } finally {
            if (Test-Path -LiteralPath $nonce) { Remove-Item -LiteralPath $nonce -Force }
        }
        $alias = & git -C $root rev-parse --verify --quiet ($r.transported_commit + '^{commit}')
        if ($LASTEXITCODE -ne 0 -or $alias -cne $r.transported_commit) { throw 'Transported alias is not a commit' }
        & git -C $root merge-base --is-ancestor $r.transported_commit HEAD 2>$null
        if ($LASTEXITCODE -ne 0) { throw 'Transported alias is not an ancestor of HEAD' }
        $tree = & git -C $root show -s --format=%T $r.transported_commit
        if ($LASTEXITCODE -ne 0 -or $tree -cne $r.tree_sha) { throw 'Transported commit tree differs from recorded tree' }
        # Imported messages contain two full, canonical metadata lines preceding
        # their explanatory paragraph. Reject duplicates and substring matches.
        $messageLines = @(& git -C $root show -s --format=%B $r.transported_commit)
        if ($LASTEXITCODE -ne 0) { throw 'Transported alias message is unavailable' }
        $originalLines = @($messageLines | Where-Object { $_ -clike 'Original-Local-Commit:*' })
        if ($originalLines.Count -ne 1 -or $originalLines[0] -cne ('Original-Local-Commit: ' + $r.original_commit)) {
            throw 'Transported alias original-commit metadata differs'
        }
        $treeLines = @($messageLines | Where-Object { $_ -clike 'Original-Tree:*' })
        if ($treeLines.Count -ne 1 -or $treeLines[0] -cne ('Original-Tree: ' + $r.tree_sha)) {
            throw 'Transported alias original-tree metadata differs'
        }
    }
}
$rows = @(Import-Csv -LiteralPath $ledger -Delimiter $tab)
Test-TransportedProvenance $rows
Write-Host "Transport provenance: $($rows.Count) original Git metadata objects and identical transported ancestor trees validated."
if ($SelfTest) {
    function Expect-Rejection([object[]]$testRows,[string]$expected) {
        $thrown = $false
        try { Test-TransportedProvenance $testRows } catch {
            if ($_.Exception.Message -notlike "*$expected*") { throw }
            $thrown = $true
        }
        if (!$thrown) { throw "Transport provenance checker accepted invalid input: $expected" }
    }
    $original = $rows[0]
    $bad = $original | Select-Object -Property *
    $bad.original_commit = 'G' * 40
    Expect-Rejection @($bad) 'canonical lowercase SHA-1'
    $bad = $original | Select-Object -Property *
    $bad.original_commit_base64 = '!'
    Expect-Rejection @($bad) 'Invalid original commit base64'
    $bad = $original | Select-Object -Property *
    $bad.tree_sha = '0' * 40
    Expect-Rejection @($bad) 'Original commit tree differs'
    $bad = $original | Select-Object -Property *
    $altered = [Convert]::FromBase64String($original.original_commit_base64) + [byte]10
    $bad.original_commit_base64 = [Convert]::ToBase64String($altered)
    Expect-Rejection @($bad) 'Original commit object hash differs'
    $bad = $original | Select-Object -Property *
    $bad.transported_commit = '0' * 40
    Expect-Rejection @($bad) 'Transported alias is not a commit'
    Expect-Rejection @($original,$original) 'Duplicate original transport identity'
    $bad = $original | Select-Object -Property *
    $bad.original_commit = '0' * 40
    Expect-Rejection @($original,$bad) 'Duplicate transported alias identity'
    $bad = $original | Select-Object -Property *
    $bad.transported_commit = $original.original_commit
    Expect-Rejection @($bad) 'distinct identity'
    Expect-Rejection @() 'map is empty'
    Write-Host 'Transport provenance checker: nine negative controls rejected.'
}

# Git can intentionally return nonzero during a rejected negative control.
# A successful top-level script must not leak that stale LASTEXITCODE into
# the GitHub Actions PowerShell step wrapper.
exit 0
