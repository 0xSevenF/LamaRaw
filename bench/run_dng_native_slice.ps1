#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Paired prior/new caller-owned typed ABI and ordinary Vec output on the
# same four SHA-pinned CC0 derived DNGs. Compare within an output path.
param(
    [Parameter(Mandatory=$true)][string]$SampleRoot,
    [Parameter(Mandatory=$true)][string]$Prior,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [Parameter(Mandatory=$true)][string]$PriorCabi,
    [Parameter(Mandatory=$true)][string]$CandidateCabi,
    [string]$Output='bench/results/dng-native-slice.csv',
    [ValidateRange(3,101)][int]$Pairs=7
)
$ErrorActionPreference='Stop'
if($Pairs%2 -eq 0){throw 'Pairs must be odd'}
$root=(Resolve-Path -LiteralPath $SampleRoot).Path
$prior=(Resolve-Path -LiteralPath $Prior).Path
$candidate=(Resolve-Path -LiteralPath $Candidate).Path
$priorCabi=(Resolve-Path -LiteralPath $PriorCabi).Path
$candidateCabi=(Resolve-Path -LiteralPath $CandidateCabi).Path
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}
$cases=@(
 @{model='EOS-1D X Mark II';name='1dx2-raw.dng';sha='143930e404fc0ab40941ed36d1c953b584d2f95b2265cf6aba1fe354f67fc2f8';hash='f3cb78658c90f41f';w=5568;h=3708},
 @{model='EOS 5DS';name='5ds-raw.dng';sha='9a53cfd50735865fbf1bdbb0e123baddd17bda526059395791b782661c84df8d';hash='3e2e5ff44f538920';w=8896;h=5920},
 @{model='DMC-GX85';name='dmc-gx85.dng';sha='b9ddf5496e3cda48faa36a97ed062ea294a32ff7589509be3d0709259ca8ed8d';hash='8e21b8bf0c460925';w=4620;h=3464},
 @{model='X-T50';name='x-t50.dng';sha='ee3016df19f526cc68c6b62ac669753073ef15df144e14170026f5a1fc0bccd7';hash='611f345e42d6c9e0';w=7728;h=5152}
)
Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class DngSliceMemProof {
[StructLayout(LayoutKind.Sequential)]public struct PMC { public uint cb,PageFaultCount;public UIntPtr PeakWorkingSetSize,WorkingSetSize,QuotaPeakPagedPoolUsage,QuotaPagedPoolUsage,QuotaPeakNonPagedPoolUsage,QuotaNonPagedPoolUsage,PagefileUsage,PeakPagefileUsage,PrivateUsage; }
[DllImport("psapi.dll",SetLastError=true)]public static extern bool GetProcessMemoryInfo(IntPtr process,out PMC counters,uint size);}
'@
function Measure-One($exe,$arglist,$r,$kind,$pair){
 $psi=[Diagnostics.ProcessStartInfo]::new();$psi.FileName=$exe;foreach($arg in $arglist){$psi.ArgumentList.Add([string]$arg)};$psi.UseShellExecute=$false;$psi.CreateNoWindow=$true;$psi.RedirectStandardOutput=$true;$psi.RedirectStandardError=$true
 $p=[Diagnostics.Process]::new();$p.StartInfo=$psi;[void]$p.Start();$h=$p.Handle;$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 if(!$p.WaitForExit(120000)){throw "benchmark timeout $kind"};$p.WaitForExit()
 $c=New-Object DngSliceMemProof+PMC;$c.cb=[uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
 if(![DngSliceMemProof]::GetProcessMemoryInfo($h,[ref]$c,$c.cb)){throw 'peak counters failed'}
 $row=($stdout.Result -split '\r?\n'|Where-Object {$_})|ConvertFrom-Csv -Delimiter ([char]9)
 $typed=$kind -like '*-typed'
 $hash=if($typed){$row.hash}else{$row.raw_hash}
 $width=if($typed){$row.width}else{$row.raw_width}
 $height=if($typed){$row.height}else{$row.raw_height}
 $ms=if($typed){$row.median_ms}else{$row.decode_ms_median}
 $good=($p.ExitCode -eq 0 -and ($typed -or $row.status -eq 'ok') -and $hash -eq $r.hash -and $width -eq $r.w -and $height -eq $r.h -and $row.cpp -eq 1)
 $result=[pscustomobject]@{model=$r.model;sha256=$r.sha;decoder=$kind;pair=$pair;exact=$good;hash=$hash;ms=if($good){[double]$ms}else{0};ws=[double]$c.PeakWorkingSetSize.ToUInt64()/1MB;private=[double]$c.PeakPagefileUsage.ToUInt64()/1MB}
 $p.Dispose();return $result
}
function Median($a){$s=@($a|Sort-Object);return $s[[int][math]::Floor($s.Count/2)]}

$all=@()
foreach($r in $cases){
 $f=Join-Path $root $r.name
 if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $r.sha){throw 'bad derived SHA'}
 $names=@('old-vec','new-vec','old-typed','new-typed')
 for($i=0;$i -lt $Pairs;$i++){
  for($j=0;$j -lt $names.Count;$j++){
    $kind=$names[($i+$j)%$names.Count]
    $x=switch($kind){
      'old-vec'{Measure-One $prior @('bench','--runs','7',$f) $r $kind $i}
      'new-vec'{Measure-One $candidate @('bench','--runs','7',$f) $r $kind $i}
      'old-typed'{Measure-One $priorCabi @('u16',$f,$r.hash,'7') $r $kind $i}
      'new-typed'{Measure-One $candidateCabi @('u16',$f,$r.hash,'7') $r $kind $i}
    }
    if(!$x.exact){throw "timed hash changed $kind $($r.model)"}
    $all+=$x
  }
 }
 $all|Export-Csv $Output
 foreach($path in @('vec','typed')){
  $m=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq "new-$path"}|Sort-Object pair)
  $o=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq "old-$path"}|Sort-Object pair)
  $ratio=for($i=0;$i -lt $Pairs;$i++){$m[$i].ms/$o[$i].ms}
  Write-Output ('{0} {1}: old {2:F2}, new {3:F2} ms, paired {4:F4}, WS {5:F2}/{6:F2}, private {7:F2}/{8:F2}' -f $r.model,$path,(Median $o.ms),(Median $m.ms),(Median $ratio),(Median $o.ws),(Median $m.ws),(Median $o.private),(Median $m.private))
 }
}
