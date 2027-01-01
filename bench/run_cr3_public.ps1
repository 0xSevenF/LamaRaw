#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Repeat the SHA-pinned public CR3 benchmark and memory proof on Windows.
param(
    [Parameter(Mandatory=$true)][string]$SampleRoot,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [string]$LibRaw,
    [string]$RawMakase,
    [string]$Rawler,
    [string]$BeforeCandidate,
    [string[]]$Sha256=@(),
    [ValidateRange(3,101)][int]$Pairs=5,
    [string]$Output='bench/results/cr3-benchmark.csv'
)
$ErrorActionPreference='Stop'
if($Pairs%2 -eq 0){throw 'Pairs must be odd'}
$root=(Resolve-Path -LiteralPath $SampleRoot).Path
$exe=(Resolve-Path -LiteralPath $Candidate).Path
if($BeforeCandidate){
    if($LibRaw -or $RawMakase -or $Rawler){throw 'Use either a before/after pair or three reference tools'}
    $before=(Resolve-Path -LiteralPath $BeforeCandidate).Path
}else{
    if(!$LibRaw -or !$RawMakase -or !$Rawler){throw 'All three reference tools required'}
    $lr=(Resolve-Path -LiteralPath $LibRaw).Path
    $rm=(Resolve-Path -LiteralPath $RawMakase).Path
    $rw=(Resolve-Path -LiteralPath $Rawler).Path
}
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}
$cases=@(
 @{model='EOS RP CRAW';name='rp-craw.cr3';sha='bd3270610593d37ff8a399908bb9406a4e32f9151d55bf19ac1cf8f10d787b46';hash='f48df06ca1d67382';w=6384;h=4224},
 @{model='EOS R6 Mark II RAW';name='r6m2-raw.cr3';sha='1a93f96556aabbc4a7260750ab0a191ec7926bb978fe8428bf3465121da730d6';hash='025e97632ec1e75b';w=6188;h=4120}
)

if($Sha256.Count -gt 0){
 $manifest=Import-Csv (Join-Path $PSScriptRoot '../corpus/manifest.tsv') -Delimiter ([char]9)
 $used=@{}
 $cases=foreach($sha in $Sha256){
   if($sha -cnotmatch '^[0-9a-f]{64}$' -or $used.ContainsKey($sha)){throw 'Invalid or duplicate SHA'}
   $used[$sha]=$true
   $rows=@($manifest|Where-Object {$_.sha256 -ceq $sha -and $_.make -ceq 'Canon' -and $_.format -ceq 'cr3' -and $_.license -ceq 'CC0 1.0'})
   if($rows.Count -ne 1){throw 'Expected one CC0 Canon CR3 sample'}
   $r=$rows[0]
   if($r.hash_agreement -cne 'agree' -or $r.variant -notmatch 'cpp=1/raw_image$'){throw 'Only agreed single-plane mosaics may be benchmarked'}
   foreach($decoder in @('libraw','rawmakase','rawler')){
     if($r.($decoder+'_status') -ne 'ok' -or $r.($decoder+'_hash') -cne $r.libraw_hash){throw 'Three successful agreeing references required'}
   }
   if($r.variant -notmatch '^comp=(RAW|CRAW) '){throw 'Unknown CR3 compression'}
   @{model=($r.model+' '+$Matches[1]);name=$r.path;sha=$r.sha256;hash=$r.libraw_hash;w=[int]$r.width;h=[int]$r.height;size=[long]$r.size_bytes}
 }
}
Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class Cr3MemProof {
[StructLayout(LayoutKind.Sequential)]public struct PMC { public uint cb,PageFaultCount;public UIntPtr PeakWorkingSetSize,WorkingSetSize,QuotaPeakPagedPoolUsage,QuotaPagedPoolUsage,QuotaPeakNonPagedPoolUsage,QuotaNonPagedPoolUsage,PagefileUsage,PeakPagefileUsage,PrivateUsage; }
[DllImport("psapi.dll",SetLastError=true)]public static extern bool GetProcessMemoryInfo(IntPtr process,out PMC counters,uint size);}
'@
function Measure-One($program,$arglist,$r,$kind,$pair){
 $psi=[Diagnostics.ProcessStartInfo]::new();$psi.FileName=$program;foreach($arg in $arglist){$psi.ArgumentList.Add([string]$arg)};$psi.UseShellExecute=$false;$psi.CreateNoWindow=$true;$psi.RedirectStandardOutput=$true;$psi.RedirectStandardError=$true
 $p=[Diagnostics.Process]::new();$p.StartInfo=$psi;[void]$p.Start();$h=$p.Handle;$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 try {
 if(!$p.WaitForExit(120000)){$p.Kill();throw "benchmark timeout $kind"};$p.WaitForExit()
 $c=New-Object Cr3MemProof+PMC;$c.cb=[uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
 if(![Cr3MemProof]::GetProcessMemoryInfo($h,[ref]$c,$c.cb)){throw 'peak counters failed'}
 $row=($stdout.Result -split '\r?\n'|Where-Object {$_})|ConvertFrom-Csv -Delimiter ([char]9)
 $w=if($row.raw_width){$row.raw_width}else{$row.width};$hh=if($row.raw_height){$row.raw_height}else{$row.height}
 if($p.ExitCode -ne 0 -or $row.status -ne 'ok' -or $row.raw_hash -ne $r.hash -or $w -ne $r.w -or $hh -ne $r.h -or $row.raw_samples -ne ([long]$r.w*$r.h)){throw "truth mismatch $kind $($r.model)"}
 [pscustomobject]@{model=$r.model;sha256=$r.sha;decoder=$kind;pair=$pair;hash=$row.raw_hash;ms=[double]$row.decode_ms_median;ws=[double]$c.PeakWorkingSetSize.ToUInt64()/1MB;private=[double]$c.PeakPagefileUsage.ToUInt64()/1MB}
 }finally{$p.Dispose()}
}
function Median($a){$s=@($a|Sort-Object);$s[[int][math]::Floor($s.Count/2)]}
$all=@();$names=if($BeforeCandidate){@('before-vec','vec','before-mapped','mapped')}else{@('vec','mapped','libraw','rawmakase','rawler')}
foreach($r in $cases){$f=[IO.Path]::GetFullPath((Join-Path $root $r.name));if(!$f.StartsWith($root.TrimEnd([IO.Path]::DirectorySeparatorChar)+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'unsafe path'};if(($r.size -and (Get-Item -LiteralPath $f).Length -ne $r.size) -or (Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $r.sha){throw 'input hash or size'};for($i=0;$i -lt $Pairs;$i++){for($j=0;$j -lt $names.Count;$j++){$kind=$names[($i+$j)%$names.Count];$x=switch($kind){before-vec{Measure-One $before @('bench','--runs','7',$f) $r $kind $i};before-mapped{Measure-One $before @('bench-mapped','--runs','7',$f) $r $kind $i};vec{Measure-One $exe @('bench','--runs','7',$f) $r $kind $i};mapped{Measure-One $exe @('bench-mapped','--runs','7',$f) $r $kind $i};libraw{Measure-One $lr @('--runs','7',$f) $r $kind $i};rawmakase{Measure-One $rm @('--runs','7',$f) $r $kind $i};rawler{Measure-One $rw @('--runs','7',$f) $r $kind $i}};$all+=$x;Write-Output "$($r.model) $i $kind $($x.ms)"}
$all|Export-Csv $Output}
foreach($k in $names){$a=@($all|Where-Object {$_.sha256 -eq $r.sha -and $_.decoder -eq $k});Write-Output ('{0} {1}: {2:F2} ms, WS {3:F2}, private {4:F2}' -f $r.model,$k,(Median $a.ms),(Median $a.ws),(Median $a.private))}
}
