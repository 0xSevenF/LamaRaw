#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Paired bounded LJ92 before/after Vec and typed ABI, exact SHA and pixels.
# Process peak memory and timing only; compare within each output path.
param(
    [Parameter(Mandatory=$true)][string]$SampleRoot,
    [Parameter(Mandatory=$true)][string]$Prior,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [Parameter(Mandatory=$true)][string]$PriorCabi,
    [Parameter(Mandatory=$true)][string]$CandidateCabi,
    [string]$Output='bench/results/bounded-ljpeg.csv',
    [ValidateRange(3,101)][int]$Pairs=7,
    [ValidateRange(1,21)][int]$Runs=7,
    [string]$RawSpeed,[string]$CamerasXml,[string]$LibRaw,
    [switch]$VecOnly,
    [ValidateSet("CR2","DenseDNG")][string]$Corpus="CR2",
    [switch]$BorrowedInput
)
$ErrorActionPreference='Stop'
if($Pairs%2 -eq 0){throw 'Pairs must be odd'}
if($BorrowedInput -and ($VecOnly -or $RawSpeed -or $LibRaw)){throw 'Borrowed-input timing compares only current ABI u16 and borrowed modes'}
$root=(Resolve-Path -LiteralPath $SampleRoot).Path
$prior=(Resolve-Path -LiteralPath $Prior).Path
$candidate=(Resolve-Path -LiteralPath $Candidate).Path
$priorCabi=(Resolve-Path -LiteralPath $PriorCabi).Path
$candidateCabi=(Resolve-Path -LiteralPath $CandidateCabi).Path
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}
$cases=if($Corpus -eq "CR2"){@(
 @{model='EOS 5DS';name='cr2/Canon/EOS 5DS/Canon EOS 5DS_ISO_1000_RAW.CR2';sha='3fdb8b7ada3b4a69ed5756fa814bee9bd51c1c22b40e70252a46890e2855df07';hash='3e2e5ff44f538920';w=8896;h=5920},
 @{model='EOS-1D X Mark II';name='cr2/Canon/EOS-1D X Mark II/Canon EOS-1D X Mark II_ISO_500_RAW.CR2';sha='2e372710d546c9b8903a343696af4e7fd245794571f64258ab607a89dfa6aa97';hash='f3cb78658c90f41f';w=5568;h=3708}
)}else{@(
 @{model='Leica M10-R';name='m10-r.dng';sha='ba35d25d521c7ddbc4feca69c8cdbe071ac65dcd6cf2c93374391bf6f3662b8d';hash='573a9fc49aa2284c';w=7872;h=5208},
 @{model='Pentax 645Z';name='645z.dng';sha='a8203686c61962af591b374331b6eb9dace4f2b29fce9f166303fc66fd210bb0';hash='252954b5a64e1536';w=8384;h=6208},
 @{model='Pentax K-5 II s';name='k-5-ii-s.dng';sha='e7c150aa0cbb621f5c81805fa685ca034fb10ed6e2c350aa46973b42ce130ae5';hash='fe91762bd245bd8b';w=4992;h=3284},
 @{model='Apple iPhone 6s Plus';name='iphone-6s-plus.dng';sha='845fee4f09c832af3728778737f5ae9b99124debb821b6e2066b94aed1daa91c';hash='17e4d3c620d593c9';w=4032;h=3024},
 @{model='DJI FC6310';name='fc6310.dng';sha='6d10b59405200c84d0a7f1e317bfc2ef5a592f042ba3072b7208dc10da611bda';hash='6ebc2a580c7c2603';w=5472;h=3648}
)}
Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class BoundedLjpegMemProof {
[StructLayout(LayoutKind.Sequential)]public struct PMC { public uint cb,PageFaultCount;public UIntPtr PeakWorkingSetSize,WorkingSetSize,QuotaPeakPagedPoolUsage,QuotaPagedPoolUsage,QuotaPeakNonPagedPoolUsage,QuotaNonPagedPoolUsage,PagefileUsage,PeakPagefileUsage,PrivateUsage; }
[DllImport("psapi.dll",SetLastError=true)]public static extern bool GetProcessMemoryInfo(IntPtr process,out PMC counters,uint size);}
'@
function Measure-One($exe,$arglist,$r,$kind,$pair){
 $psi=[Diagnostics.ProcessStartInfo]::new();$psi.FileName=$exe;foreach($arg in $arglist){$psi.ArgumentList.Add([string]$arg)};$psi.UseShellExecute=$false;$psi.CreateNoWindow=$true;$psi.RedirectStandardOutput=$true;$psi.RedirectStandardError=$true
 $p=[Diagnostics.Process]::new();$p.StartInfo=$psi;[void]$p.Start();$h=$p.Handle;$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 if(!$p.WaitForExit(120000)){$p.Kill();$p.WaitForExit();throw "benchmark timeout $kind"};$p.WaitForExit()
 $c=New-Object BoundedLjpegMemProof+PMC;$c.cb=[uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
 if(![BoundedLjpegMemProof]::GetProcessMemoryInfo($h,[ref]$c,$c.cb)){throw 'peak counters failed'}
 $row=($stdout.Result -split '\r?\n'|Where-Object {$_})|ConvertFrom-Csv -Delimiter ([char]9)
 $typed=$kind -like '*-typed'
 $hash=if($typed){$row.hash}else{$row.raw_hash}
 $width=if($typed){$row.width}else{$row.raw_width}
 $height=if($typed){$row.height}else{$row.raw_height}
 $ms=if($typed){$row.median_ms}else{$row.decode_ms_median}
 $cpp=if($row.cpp){$row.cpp}elseif($row.raw_samples -and [long]$row.raw_samples -eq [long]$r.w*$r.h){1}else{0}
 $good=($p.ExitCode -eq 0 -and ($typed -or $row.status -eq 'ok') -and $hash -eq $r.hash -and $width -eq $r.w -and $height -eq $r.h -and $cpp -eq 1)
 $result=[pscustomobject]@{model=$r.model;sha256=$r.sha;decoder=$kind;pair=$pair;exact=$good;hash=$hash;ms=if($good){[double]$ms}else{0};ws=[double]$c.PeakWorkingSetSize.ToUInt64()/1MB;private=[double]$c.PeakPagefileUsage.ToUInt64()/1MB}
 $p.Dispose();return $result
}
function Median($a){$s=@($a|Sort-Object);return $s[[int][math]::Floor($s.Count/2)]}

$all=@()
foreach($r in $cases){
 $f=Join-Path $root $r.name
 if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $r.sha){throw 'bad pinned public SHA'}
 $names=@('old-vec','new-vec')
 if(!$VecOnly){$names+=@('old-typed','new-typed')}
 if($RawSpeed){$names+='rawspeed'}
 if($LibRaw){$names+='libraw'}
 if($BorrowedInput){$names=@('old-typed','new-typed')}
 for($i=0;$i -lt $Pairs;$i++){
  for($j=0;$j -lt $names.Count;$j++){
    $kind=$names[($i+$j)%$names.Count]
    $x=switch($kind){
      'old-vec'{Measure-One $prior @('bench','--runs',$Runs,$f) $r $kind $i}
      'new-vec'{Measure-One $candidate @('bench','--runs',$Runs,$f) $r $kind $i}
      'old-typed'{Measure-One $priorCabi @('u16',$f,$r.hash,$Runs) $r $kind $i}
      'new-typed'{$mode=if($BorrowedInput){'borrowed'}else{'u16'};Measure-One $candidateCabi @($mode,$f,$r.hash,$Runs) $r $kind $i}
      'rawspeed'{Measure-One $RawSpeed @('--cameras',$CamerasXml,'--runs',$Runs,$f) $r $kind $i}
      'libraw'{Measure-One $LibRaw @('--runs',$Runs,$f) $r $kind $i}
    }
    if(!$x.exact){throw "timed hash changed $kind $($r.model)"}
    $all+=$x
  }
 }
 $all|Export-Csv $Output
 $paths=@('vec');if(!$VecOnly){$paths+=@('typed')};if($BorrowedInput){$paths=@('typed')}
 foreach($path in $paths){
  $m=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq "new-$path"}|Sort-Object pair)
  $o=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq "old-$path"}|Sort-Object pair)
  $ratio=for($i=0;$i -lt $Pairs;$i++){$m[$i].ms/$o[$i].ms}
  Write-Output ('{0} {1}: old {2:F2}, new {3:F2} ms, paired {4:F4}, WS {5:F2}/{6:F2}, private {7:F2}/{8:F2}' -f $r.model,$path,(Median $o.ms),(Median $m.ms),(Median $ratio),(Median $o.ws),(Median $m.ws),(Median $o.private),(Median $m.private))
 }
 foreach($ref in @('rawspeed','libraw')){
  $v=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq $ref}|Sort-Object pair)
  if($v.Count){
   $m=@($all|Where-Object {$_.model -eq $r.model -and $_.decoder -eq 'new-vec'}|Sort-Object pair)
   $ratio=for($i=0;$i -lt $Pairs;$i++){$v[$i].ms/$m[$i].ms}
   Write-Output ('{0} {1}: {2:F2} ms, new-Vec speedup {3:F3}x, WS {4:F2}, private {5:F2}' -f $r.model,$ref,(Median $v.ms),(Median $ratio),(Median $v.ws),(Median $v.private))
  }
 }
}
