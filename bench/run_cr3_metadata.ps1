#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Verify file-native CR3 calibration plus byte/typed C ABI mosaic truth.
# Only SHA-pinned, consensus-backed physical samples are eligible.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$SamplesRoot,
    [Parameter(Mandatory=$true)][string]$Reference,
    [Parameter(Mandatory=$true)][string]$ColorConsumer,
    [Parameter(Mandatory=$true)][string]$CabiConsumer,
    [Parameter(Mandatory=$true)][string[]]$Sha256,
    [string]$Output='bench/results/cr3-metadata.csv'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $SamplesRoot).Path.TrimEnd([IO.Path]::DirectorySeparatorChar)
$ref=(Resolve-Path -LiteralPath $Reference).Path
$color=(Resolve-Path -LiteralPath $ColorConsumer).Path
$cabi=(Resolve-Path -LiteralPath $CabiConsumer).Path
$manifest=Import-Csv (Join-Path $PSScriptRoot '../corpus/manifest.tsv') -Delimiter ([char]9)
function Invoke-Checked([string]$Program,[string[]]$Arguments,[string]$Label){
    $psi=[Diagnostics.ProcessStartInfo]::new()
    $psi.FileName=$Program
    foreach($arg in $Arguments){$psi.ArgumentList.Add($arg)}
    $psi.UseShellExecute=$false
    $psi.CreateNoWindow=$true
    $psi.RedirectStandardOutput=$true
    $psi.RedirectStandardError=$true
    $p=[Diagnostics.Process]::new()
    $p.StartInfo=$psi
    try {
        [void]$p.Start()
        $out=$p.StandardOutput.ReadToEndAsync()
        $err=$p.StandardError.ReadToEndAsync()
        if(!$p.WaitForExit(120000)){
            $p.Kill()
            $p.WaitForExit()
            throw "$Label timed out"
        }
        $p.WaitForExit()
        if($p.ExitCode -ne 0){throw "$Label returned $($p.ExitCode)"}
        $out.Result -split '\r?\n' | Where-Object {$_}
    } finally {$p.Dispose()}
}
$seen=@{}
$all=foreach($sha in $Sha256){
    if($sha -cnotmatch '^[0-9a-f]{64}$' -or $seen.ContainsKey($sha)){throw 'Invalid or duplicate SHA'}
    $seen[$sha]=$true
    $matches=@($manifest|Where-Object {$_.sha256 -ceq $sha -and $_.make -ceq 'Canon' -and $_.format -ceq 'cr3' -and $_.license -ceq 'CC0 1.0'})
    if($matches.Count -ne 1){throw "No unique CC0 Canon CR3 sample: $sha"}
    $r=$matches[0]
    $success=@('libraw','rawmakase','rawspeed','rawler'|Where-Object {$r.($_+'_status') -eq 'ok'})
    if($r.hash_agreement -cne 'agree' -or $r.libraw_status -cne 'ok' -or $success.Count -lt 2){throw 'Reference consensus required'}
    foreach($kind in $success){if($r.($kind+'_hash') -cne $r.libraw_hash){throw 'Conflicting reference hash'}}
    $file=[IO.Path]::GetFullPath((Join-Path $root $r.path))
    if(!$file.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Unsafe path'}
    if((Get-Item -LiteralPath $file).Length -ne [long]$r.size_bytes -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ine $sha){throw 'Input bytes do not match manifest'}
    $out=Invoke-Checked $ref @($file) "Reference $sha"
    $v=$out|ConvertFrom-Csv -Delimiter ([char]9)
    if($v.version -notmatch '^0\.22\.3(?:-|$)' -or $v.width -ne $r.width -or $v.height -ne $r.height -or $v.cpp -ne '1' -or $v.fnv -cne $r.libraw_hash){throw 'Live LibRaw mosaic mismatch'}
    if($v.black -notmatch '^\d+(,\d+){3}$' -or $v.wb -notmatch '^\d+(,\d+){3}$' -or $v.white -notmatch '^[1-9]\d*$'){throw 'Invalid native calibration'}
    Invoke-Checked $color @($file,$v.black,$v.wb,$v.white) "Native C ABI color $sha" | Out-Host
    foreach($kind in @('byte','u16')){
        $out=Invoke-Checked $cabi @($kind,$file,$r.libraw_hash,'1') "C ABI $kind $sha"
        $c=$out|ConvertFrom-Csv -Delimiter ([char]9)
        if($c.mode -cne $kind -or $c.width -ne $r.width -or $c.height -ne $r.height -or $c.cpp -ne '1' -or $c.hash -cne $r.libraw_hash){throw 'ABI mosaic mismatch'}
    }
    [pscustomobject][ordered]@{model=$r.model;variant=$r.variant;sha256=$sha;version=$v.version;width=$v.width;height=$v.height;cpp=$v.cpp;fnv=$v.fnv;black_rggb=$v.black;wb_rggb=$v.wb;specular_white=$v.white;libraw='exact';byte='exact';u16='exact';metadata='partial'}
}
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}
$all|Export-Csv -Encoding utf8 $Output
$all|Format-Table -AutoSize
