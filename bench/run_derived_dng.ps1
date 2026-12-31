#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Reproduce the public derived-DNG comparison. Keep all sample files outside
# the repository; see BASELINE.md for provenance and converter options.
param(
    [Parameter(Mandatory=$true)][string]$SampleRoot,
    [Parameter(Mandatory=$true)][string]$Prior,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [Parameter(Mandatory=$true)][string]$LibRaw,
    [Parameter(Mandatory=$true)][string]$RawSpeed,
    [Parameter(Mandatory=$true)][string]$CamerasXml,
    [string]$Output = 'bench/results/derived-dng.csv',
    [ValidateRange(3,101)][int]$Pairs = 11
)
$ErrorActionPreference='Stop'
if ($Pairs % 2 -eq 0) { throw 'Pairs must be odd for the median' }
$root=(Resolve-Path -LiteralPath $SampleRoot).Path
$prior=(Resolve-Path -LiteralPath $Prior).Path
$candidate=(Resolve-Path -LiteralPath $Candidate).Path
$lr=(Resolve-Path -LiteralPath $LibRaw).Path
$rs=(Resolve-Path -LiteralPath $RawSpeed).Path
$xml=(Resolve-Path -LiteralPath $CamerasXml).Path
if (Split-Path -Parent $Output) { New-Item -ItemType Directory -Force (Split-Path -Parent $Output) | Out-Null }

$cases=@(
 @{model='EOS-1D X Mark II';name='1dx2-raw.dng';sha='143930e404fc0ab40941ed36d1c953b584d2f95b2265cf6aba1fe354f67fc2f8';hash='f3cb78658c90f41f';w=5568;h=3708},
 @{model='EOS 5DS';name='5ds-raw.dng';sha='9a53cfd50735865fbf1bdbb0e123baddd17bda526059395791b782661c84df8d';hash='3e2e5ff44f538920';w=8896;h=5920},
 @{model='DMC-GX85';name='dmc-gx85.dng';sha='b9ddf5496e3cda48faa36a97ed062ea294a32ff7589509be3d0709259ca8ed8d';hash='8e21b8bf0c460925';w=4620;h=3464},
 @{model='X-T50';name='x-t50.dng';sha='ee3016df19f526cc68c6b62ac669753073ef15df144e14170026f5a1fc0bccd7';hash='611f345e42d6c9e0';w=7728;h=5152}
)
Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class DngMemProof {
[StructLayout(LayoutKind.Sequential)]public struct PMC { public uint cb,PageFaultCount;public UIntPtr PeakWorkingSetSize,WorkingSetSize,QuotaPeakPagedPoolUsage,QuotaPagedPoolUsage,QuotaPeakNonPagedPoolUsage,QuotaNonPagedPoolUsage,PagefileUsage,PeakPagefileUsage,PrivateUsage; }
[DllImport("psapi.dll",SetLastError=true)]public static extern bool GetProcessMemoryInfo(IntPtr process,out PMC counters,uint size);}
'@
function Measure-One($exe,$arglist,$r,$kind,$pair){
 $psi=[Diagnostics.ProcessStartInfo]::new();$psi.FileName=$exe;foreach($arg in $arglist){$psi.ArgumentList.Add([string]$arg)};$psi.UseShellExecute=$false;$psi.CreateNoWindow=$true;$psi.RedirectStandardOutput=$true;$psi.RedirectStandardError=$true
 $p=[Diagnostics.Process]::new();$p.StartInfo=$psi;[void]$p.Start();$h=$p.Handle;$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 if(!$p.WaitForExit(120000)){throw "benchmark timeout $kind"};$p.WaitForExit()
 $c=New-Object DngMemProof+PMC;$c.cb=[uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
 if(![DngMemProof]::GetProcessMemoryInfo($h,[ref]$c,$c.cb)){throw 'peak counters failed'}
 $row=($stdout.Result -split '\r?\n'|Where-Object {$_})|ConvertFrom-Csv -Delimiter ([char]9)
 $good=($p.ExitCode -eq 0 -and $row.status -eq 'ok' -and $row.raw_hash -eq $r.hash -and $row.raw_width -eq $r.w -and $row.raw_height -eq $r.h)
 $result=[pscustomobject]@{model=$r.model;sha256=$r.sha;decoder=$kind;pair=$pair;status=$row.status;exact=$good;hash=$row.raw_hash;ms=if($good){[double]$row.decode_ms_median}else{0};ws=[double]$c.PeakWorkingSetSize.ToUInt64()/1MB;private=[double]$c.PeakPagefileUsage.ToUInt64()/1MB}
 $p.Dispose();return $result
}
function Median($a){$s=@($a|Sort-Object);return $s[[int][math]::Floor($s.Count/2)]}

$all=@()
foreach($r in $cases){
 $f=Join-Path $root $r.name
 if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $r.sha){throw 'bad derived SHA'}
 foreach($kind in @('libraw','rawspeed','old','new','vec')){
  $x=switch($kind){libraw{Measure-One $lr @('--runs','1',$f) $r $kind -1};rawspeed{Measure-One $rs @('--runs','1','--cameras',$xml,$f) $r $kind -1};old{Measure-One $prior @('bench-mapped','--runs','1',$f) $r $kind -1};new{Measure-One $candidate @('bench-mapped','--runs','1',$f) $r $kind -1};vec{Measure-One $candidate @('bench','--runs','1',$f) $r $kind -1}}
  if(!$x.exact){throw "reference disagreement $($r.model) $kind"};$all+=$x
 }
 for($i=0;$i -lt $Pairs;$i++){
  $order=switch($i%3){0{@('old','new','rawspeed')};1{@('rawspeed','old','new')};2{@('new','rawspeed','old')}}
  foreach($kind in $order){$x=switch($kind){old{Measure-One $prior @('bench-mapped','--runs','7',$f) $r $kind $i};new{Measure-One $candidate @('bench-mapped','--runs','7',$f) $r $kind $i};rawspeed{Measure-One $rs @('--runs','7','--cameras',$xml,$f) $r $kind $i}};if(!$x.exact){throw "timed hash changed $kind $($r.model)"};$all+=$x}
 }
 $all|Export-Csv $Output -NoTypeInformation
 $m=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq 'new' -and $_.pair -ge 0}|Sort-Object pair);$o=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq 'old' -and $_.pair -ge 0}|Sort-Object pair);$rsr=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq 'rawspeed' -and $_.pair -ge 0}|Sort-Object pair)
 $ratio=for($i=0;$i -lt $Pairs;$i++){$m[$i].ms/$rsr[$i].ms}
 $before=for($i=0;$i -lt $Pairs;$i++){$m[$i].ms/$o[$i].ms}
 Write-Output ('{0}: old {1:F2}, new {2:F2}, RawSpeed {3:F2} ms, ratio new/old {4:F4} new/RS {5:F4}, WS old/new/RS {6:F2}/{7:F2}/{8:F2}, private {9:F2}/{10:F2}/{11:F2}' -f $r.model,(Median $o.ms),(Median $m.ms),(Median $rsr.ms),(Median $before),(Median $ratio),(Median $o.ws),(Median $m.ws),(Median $rsr.ws),(Median $o.private),(Median $m.private),(Median $rsr.private))
}
