#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Verify physical public camera samples without fetching, writing photos, or
# changing the evidence ledger. Missing/disputed inputs are never successes.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$SamplesRoot,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [Parameter(Mandatory=$true)][string]$LibRaw,
    [Parameter(Mandatory=$true)][string]$RawMakase,
    [string]$RawSpeed,
    [string]$CamerasXml,
    [string]$Rawler,
    [string]$Cabi,
    [Parameter(Mandatory=$true)][string]$Make,
    [Parameter(Mandatory=$true)][string]$Format,
    [string]$Output = 'bench/results/camera-truth.csv'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $SamplesRoot).Path
$project=Split-Path $PSScriptRoot -Parent
$manifest=Import-Csv (Join-Path $project 'corpus/manifest.tsv') -Delimiter ([char]9)
$exe=(Resolve-Path -LiteralPath $Candidate).Path
$refs=@{ libraw=(Resolve-Path -LiteralPath $LibRaw).Path; rawmakase=(Resolve-Path -LiteralPath $RawMakase).Path }
if($RawSpeed){
    $refs.rawspeed=(Resolve-Path -LiteralPath $RawSpeed).Path
    $xml=(Resolve-Path -LiteralPath $CamerasXml).Path
}
if($Rawler){$refs.rawler=(Resolve-Path -LiteralPath $Rawler).Path}
if($Cabi){$abi=(Resolve-Path -LiteralPath $Cabi).Path}
$rows=@($manifest|Where-Object {$_.make -eq $Make -and $_.format -eq $Format -and $_.license -eq 'CC0 1.0' -and ($_.source_url -like 'https://rawdb.dnglab.org/*' -or $_.source_url -cmatch '^https://raw\.githubusercontent\.com/WeTransfer/format_parser/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3/Canon%20EOS%20R(10|5|7)%20%28(CRAW|RAW)%29\.CR3$')})
if(!$rows.Count){throw 'No physical corpus samples selected'}
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}

function Invoke-Bounded([string]$Program,[string[]]$Arguments){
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
            return @{code=-1;table=$null;reason='timeout'}
        }
        $p.WaitForExit()
        $lines=@($out.Result -split '\r?\n' | Where-Object {$_})
        $table=$null
        if($lines.Count -ge 2){
            try{$table=($lines|ConvertFrom-Csv -Delimiter ([char]9)|Select-Object -Last 1)}catch{}
        }
        return @{code=$p.ExitCode;table=$table;reason=if($p.ExitCode){'exit error'}else{'complete'}}
    } finally{$p.Dispose()}
}
function Match-Truth($result,$r,[string]$hash,[switch]$IsAbi){
    if($result.code -ne 0 -or !$result.table){return $false}
    $t=$result.table
    if(!$IsAbi -and $t.status -ne 'ok'){return $false}
    $w=if($t.raw_width){$t.raw_width}else{$t.width}
    $h=if($t.raw_height){$t.raw_height}else{$t.height}
    $fnv=if($IsAbi){$t.hash}else{$t.raw_hash}
    $cpp=if($r.variant -match 'cpp=(\d+)'){$Matches[1]}else{'1'}
    # LibRaw's baseline exposes the actual raw buffer and sample count, not a
    # cpp column. Derive it only when the geometry and count divide exactly.
    $reportedCpp=$t.cpp
    if(!$reportedCpp -and $w -and $h -and $t.raw_samples){
        $pixels=[long]$w*[long]$h
        if($pixels -gt 0 -and ([long]$t.raw_samples % $pixels) -eq 0){$reportedCpp=[long]$t.raw_samples/$pixels}
    }
    return ($fnv -eq $hash -and $w -eq $r.width -and $h -eq $r.height -and $reportedCpp -eq $cpp)
}
function Run-Reference($r,[string]$kind,[string]$file){
    if(!$refs.ContainsKey($kind)){return 'not_requested'}
    if($r.($kind+'_status') -ne 'ok'){return 'not_expected'}
    $args2=if($kind -eq 'rawspeed'){@('--runs','1','--cameras',$xml,$file)}else{@('--runs','1',$file)}
    $v=Invoke-Bounded $refs[$kind] $args2
    if(Match-Truth $v $r $r.($kind+'_hash')){return 'exact'}
    return 'reference_changed_or_error'
}
$all=@()
foreach($r in $rows){
    $file=[IO.Path]::GetFullPath((Join-Path $root $r.path))
    if(!$file.StartsWith($root.TrimEnd([IO.Path]::DirectorySeparatorChar)+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'unsafe manifest path'}
    $o=[ordered]@{make=$r.make;model=$r.model;format=$r.format;variant=$r.variant;sha256=$r.sha256;reference=$r.hash_agreement;expected=$r.libraw_hash;actual='-';w='-';h='-';cpp='-';status='missing';libraw='not_run';rawmakase='not_run';rawspeed='not_run';rawler='not_run';byte='not_run';u16='not_run';ms='-';cfa='-';black='-';white='-'}
    if(Test-Path -LiteralPath $file -PathType Leaf){
        if((Get-Item -LiteralPath $file).Length -ne [long]$r.size_bytes -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $r.sha256){$o.status='input_mismatch'}
        else{
            $actual=Invoke-Bounded $exe @('bench','--runs','1',$file)
            if($actual.table){
                $t=$actual.table
                $o.actual=$t.raw_hash
                $o.w=$t.raw_width
                $o.h=$t.raw_height
                $o.cpp=$t.cpp
                $o.ms=$t.decode_ms_median
                $o.cfa=$t.cfa
                $o.black=$t.black
                $o.white=$t.white
                $o.status=if($t.status -eq 'ok'){
                    if($r.hash_agreement -ne 'agree'){'disputed'}
                    elseif(Match-Truth $actual $r $r.libraw_hash){'candidate_exact'}else{'mismatch'}
                }elseif($t.status -match 'unsupported'){'unsupported'}else{'error'}
            }else{$o.status=if($actual.reason -eq 'timeout'){'timeout'}else{'error'}}
            # Always run every available live reference on verified bytes, even
            # where the current implementation is unsupported or mismatches.
            foreach($k in @('libraw','rawmakase','rawspeed','rawler')){$o[$k]=Run-Reference $r $k $file}
            if($o.status -eq 'candidate_exact'){
                if($Cabi){
                    foreach($k in @('byte','u16')){
                        $v=Invoke-Bounded $abi @($k,$file,$r.libraw_hash,'1')
                        $o[$k]=if(Match-Truth $v $r $r.libraw_hash -IsAbi){'exact'}else{'error'}
                    }
                }
                $refs_ok=($o.libraw -eq 'exact' -and $o.rawmakase -eq 'exact' -and $o.rawspeed -ne 'reference_changed_or_error' -and $o.rawler -ne 'reference_changed_or_error')
                $abi_ok=(!$Cabi -or ($o.byte -eq 'exact' -and $o.u16 -eq 'exact'))
                if($refs_ok -and $abi_ok){$o.status='exact'}else{$o.status='verification_gap'}
            }
        }
    }
    $all += [pscustomobject]$o
    $all|Export-Csv -LiteralPath $Output
    Write-Output ('{0}: {1}; {2}; {3}' -f $r.model,$r.variant,$o.status,$o.actual)
}
$all|Group-Object status|Select-Object Name,Count|Format-Table -AutoSize
