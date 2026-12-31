# SPDX-License-Identifier: LGPL-2.1-or-later
# Build a tested support report; no sample download or publication.
[CmdletBinding()]
param(
    [string]$SamplesRoot = '',
    [ValidateSet('ci','standard','full')][string]$Tier = 'ci',
    [string[]]$Formats = @('dng')
)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $Root
try {
    if (-not (Get-Command blood -ErrorAction SilentlyContinue)) { throw 'Blood is not on PATH' }
    $out = Join-Path $Root 'build/support-matrix'
    New-Item -ItemType Directory -Force $out | Out-Null
    $report = Join-Path $out 'support.md'
    if (Test-Path -LiteralPath $report) { Remove-Item -LiteralPath $report }
    $devStem = Join-Path $out 'lamaraw-dev'
    $cliStem = Join-Path $out 'lamaraw'
    function Resolve-Binary([string]$stem) {
        if (Test-Path -LiteralPath ($stem + '.exe')) { return ($stem + '.exe') }
        if (Test-Path -LiteralPath $stem) { return $stem }
        throw 'Expected executable not built'
    }
    $synth = Join-Path $out 'synthetic'
    $tiff = Join-Path $out 'tiff'
    & blood build lamaraw_dev.main --release -o $devStem
    if ($LASTEXITCODE -ne 0) { throw 'Developer tool build failed' }
    $dev = Resolve-Binary $devStem
    & $dev gen-synthetic --out $synth
    if ($LASTEXITCODE -ne 0) { throw 'Synthetic DNG generation failed' }
    & $dev gen-tiff-corpus --out $tiff
    if ($LASTEXITCODE -ne 0) { throw 'Synthetic TIFF reference generation failed' }
    $oldRoot = $env:LAMARAW_ROOT; $oldSynth = $env:LAMARAW_SYNTH
    $oldTiff = $env:LAMARAW_TIFF_CORPUS; $oldCache = $env:BLOOD_NO_VERDICT_CACHE
    try {
        $env:LAMARAW_ROOT = $Root
        $env:LAMARAW_SYNTH = $synth
        $env:LAMARAW_TIFF_CORPUS = $tiff
        $env:BLOOD_NO_VERDICT_CACHE = '1'
        & blood test --release --timeout 20
        if ($LASTEXITCODE -ne 0) { throw 'Release tests failed: no passing matrix generated' }
    } finally {
        $env:LAMARAW_ROOT = $oldRoot; $env:LAMARAW_SYNTH = $oldSynth
        $env:LAMARAW_TIFF_CORPUS = $oldTiff; $env:BLOOD_NO_VERDICT_CACHE = $oldCache
    }
    $lines = New-Object 'System.Collections.Generic.List[string]'
    function Add-Line([string]$line = '') { $lines.Add($line) }
    function Cell([object]$value) {
        return ([string]$value).Replace('|','\|').Replace([char]13,' ').Replace([char]10,' ')
    }
    $manifest = @(Import-Csv (Join-Path $Root 'corpus/manifest.tsv') -Delimiter ([char]9))
    $metaCount = 0
    # Count fields on the default camera record only, not nested mode rows.
    # This is an inventory of imported defaults, not upstream completeness.
    $fields = @('supported','black','white','cfa','crop','matrix')
    $presence = @{}
    $origins = @{}
    foreach ($field in $fields) {
        $presence[$field] = 0
        $origins[$field] = @{ libraw = 0; rawmakase = 0; measured = 0 }
    }
    foreach ($file in Get-ChildItem -LiteralPath (Join-Path $Root 'cameras/src') -Filter '*.toml' -File) {
        $defaultRecord = $false
        foreach ($line in Get-Content -LiteralPath $file.FullName) {
            if ($line -match '^\s*\[\[camera\]\]\s*$') {
                $metaCount++
                $defaultRecord = $true
            } elseif ($line -match '^\s*\[\[') {
                $defaultRecord = $false
            } elseif ($defaultRecord -and $line -match '^\s*(supported|black|white|cfa|crop|matrix)\s*=') {
                $presence[$Matches[1]]++
            } elseif ($defaultRecord -and $line -match '^\s*(supported|black|white|cfa|crop|matrix)_origin\s*=\s*"(libraw|rawmakase|measured)"') {
                $origins[$Matches[1]][$Matches[2]]++
            }
        }
    }
    Add-Line '# LamaRaw tested support matrix'
    Add-Line
    Add-Line 'Generated from a successful release test run. This is a coverage report, not a claim that every camera or combination of modes works.'
    Add-Line
    Add-Line '## Synthetic decoder coverage'
    Add-Line
    Add-Line '| Entry point | Mode | Evidence |'
    Add-Line '| --- | --- | --- |'
    $dngModes = [ordered]@{
        uncomp16 = 'Uncompressed 16-bit, strips'
        uncomp12 = 'Uncompressed packed 12-bit, strips'
        lj92 = 'Lossless JPEG (LJ92)'
        tiled16 = 'Uncompressed 16-bit, tiles'
    }
    foreach ($case in $dngModes.Keys) {
        if (-not (Test-Path -LiteralPath (Join-Path $synth ($case + '.u16le')) -PathType Leaf)) {
            throw 'A required synthetic truth sidecar is missing'
        }
        Add-Line "| RAW decode_bytes | $($dngModes[$case]) | Exact pixel test passed ($case) |"
    }
    $tiffCases = @(Import-Csv (Join-Path $tiff 'manifest.tsv') -Delimiter ([char]9))
    if ($tiffCases.Count -lt 20) { throw 'TIFF test corpus too small' }
    foreach ($case in $tiffCases) {
        Add-Line "| Separate TIFF decoder | $(Cell $case.name) | Exact libtiff bytes passed |"
    }
    Add-Line
    Add-Line "TIFF: $($tiffCases.Count) generated cases. Only cases actually generated and exercised are listed; tool availability can change this set."
    Add-Line
    Add-Line '## Database vs public corpus'
    Add-Line
    Add-Line "$metaCount camera records in the TOML database. These are metadata-only entries, not a camera decoder compatibility count."
    Add-Line
    Add-Line '| Default field | Records with field | LibRaw origin | RAWmakase origin | Measured origin |'
    Add-Line '| --- | ---: | ---: | ---: | ---: |'
    foreach ($field in $fields) {
        Add-Line "| $field | $($presence[$field]) | $($origins[$field].libraw) | $($origins[$field].rawmakase) | $($origins[$field].measured) |"
    }
    Add-Line
    Add-Line 'Counts record actual default-field presence and tagged origins, excluding aliases, mode overrides and embedded file metadata. The supported field is an upstream support flag (not LamaRaw decoder support).'
    Add-Line
    Add-Line '| Format | Public reference files (not LamaRaw passes) |'
    Add-Line '| --- | ---: |'
    foreach ($group in $manifest | Group-Object format | Sort-Object Name) {
        Add-Line "| $(Cell $group.Name) | $($group.Count) |"
    }
    Add-Line
    Add-Line 'Neither a camera record nor another library agreeing on a hash proves that LamaRaw decodes that camera.'
    Add-Line
    Add-Line '## Camera and mode verification'
    Add-Line
    $results = New-Object 'System.Collections.Generic.List[object]'
    $allowed = @{}
    foreach ($path in Get-Content -LiteralPath (Join-Path $Root "corpus/tiers/$Tier.txt")) {
        if ($path -and -not $path.StartsWith('#')) { $allowed[$path] = $true }
    }
    $verify = @($manifest | Where-Object { $allowed.ContainsKey($_.path) -and $Formats -contains $_.format })
    if ($verify.Count -eq 0) { throw 'No manifest rows match the selected tier and formats' }
    if ([string]::IsNullOrWhiteSpace($SamplesRoot)) {
        Add-Line 'No public inputs requested. Pass -SamplesRoot to verify locally downloaded public corpus files. The selected camera modes below are candidates, not verified passes.'
        Add-Line
        foreach ($row in $verify) {
            $results.Add([pscustomobject]@{ Make=$row.make; Model=$row.model; Format=$row.format; Mode=$row.variant; Status='not run: no public corpus selected' })
        }
    } else {
        $sampleDir = (Resolve-Path -LiteralPath $SamplesRoot).ProviderPath
        $repoPrefix = [IO.Path]::GetFullPath($Root).TrimEnd('\','/') + [IO.Path]::DirectorySeparatorChar
        $samplePrefix = [IO.Path]::GetFullPath($sampleDir).TrimEnd('\','/') + [IO.Path]::DirectorySeparatorChar
        if ($samplePrefix.StartsWith($repoPrefix, [StringComparison]::OrdinalIgnoreCase)) {
            throw 'Public sample files must live outside the repository'
        }
        if (([IO.File]::GetAttributes($sampleDir) -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
            throw 'Symbolic links in the sample directory are not permitted'
        }
        & blood build lamaraw_cli.main --release -o $cliStem
        if ($LASTEXITCODE -ne 0) { throw 'CLI build failed' }
        $cli = Resolve-Binary $cliStem

        foreach ($row in $verify) {
            $status = 'not run: missing public file'
            if ($row.path.StartsWith('/') -or $row.path.Contains('\') -or $row.path.Contains(':')) { throw 'Unsafe manifest path' }
            $path = $sampleDir
            foreach ($part in $row.path.Split('/')) {
                if ($part -eq '.' -or $part -eq '..' -or $part -eq '') { throw 'Unsafe manifest path' }
                $path = Join-Path $path $part
                if ((Test-Path -LiteralPath $path) -and (([IO.File]::GetAttributes($path) -band [IO.FileAttributes]::ReparsePoint) -ne 0)) {
                    throw 'Symbolic link in public sample path'
                }
            }
            if (Test-Path -LiteralPath $path -PathType Leaf) {
                if ($row.sha256 -notmatch '^[0-9a-fA-F]{64}$' -or $row.size_bytes -notmatch '^\d+$') {
                    $status = 'not run: manifest identity unavailable'
                } elseif ((Get-Item -LiteralPath $path).Length -ne [long]$row.size_bytes -or
                    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $row.sha256) {
                    $status = 'not run: file identity mismatch'
                } else {
                    # Decode only after SHA-256 matches. Capture and withhold native paths.
                    $rawOutput = @(& $cli bench --runs 1 $path 2>&1)
                    if ($LASTEXITCODE -ne 0) {
                        $status = 'execution error'
                    } else {
                        $table = @($rawOutput | Where-Object { $_ -is [string] } | ConvertFrom-Csv -Delimiter ([char]9))
                        if ($table.Count -ne 1) {
                            $status = 'execution error: unexpected output'
                        } elseif ($table[0].status -match '^error\(unsupported:') {
                            $status = 'unsupported'
                        } elseif ($table[0].status -ne 'ok') {
                            $status = 'decode error'
                        } elseif ($row.hash_agreement -ne 'agree' -or
                            $row.libraw_status -ne 'ok' -or $row.rawmakase_status -ne 'ok' -or
                            $row.libraw_hash -notmatch '^[0-9a-fA-F]{16}$' -or
                            $row.libraw_hash -ne $row.rawmakase_hash) {
                            $status = 'decoded: reference not agreed'
                        } elseif ($table[0].raw_hash -eq $row.libraw_hash -and
                            $table[0].raw_width -eq $row.width -and $table[0].raw_height -eq $row.height) {
                            $status = 'verified: agreed pixel hash and dimensions'
                        } else {
                            $status = 'reference mismatch'
                        }
                    }
                }
            }
            $results.Add([pscustomobject]@{ Make=$row.make; Model=$row.model; Format=$row.format; Mode=$row.variant; Status=$status })
        }
    }
    Add-Line '| Make | Camera | Format | Mode (public manifest) | Result |'
    Add-Line '| --- | --- | --- | --- | --- |'
    foreach ($r in $results) {
        Add-Line "| $(Cell $r.Make) | $(Cell $r.Model) | $(Cell $r.Format) | $(Cell $r.Mode) | $(Cell $r.Status) |"
    }
    Add-Line
    foreach ($group in $results | Group-Object Status | Sort-Object Name) {
        Add-Line "- $($group.Name): $($group.Count)"
    }
    Add-Line
    Add-Line 'A verified result covers only that exact manifest input and its agreed reference pixel hash and dimensions. The RAW CLI does not exercise the separate regular TIFF decoder.'
    [IO.File]::WriteAllText($report, (($lines -join [char]10) + [char]10), (New-Object Text.UTF8Encoding($false)))
    Write-Host 'Support matrix written to build/support-matrix/support.md'
    if (@($results | Where-Object { $_.Status -in @('reference mismatch','execution error','execution error: unexpected output','decode error') }).Count -gt 0) {
        throw 'Public camera checks encountered errors; inspect the generated matrix'
    }
} finally {
    Pop-Location
}
