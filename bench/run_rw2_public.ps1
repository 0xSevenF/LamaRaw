#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Windows paired physical GX85 RW2 benchmark (disputed reference hashes), SHA-pinned CC0 fixture.
param(
    [Parameter(Mandatory=$true)][string]$Sample,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [Parameter(Mandatory=$true)][string]$Before,
    [Parameter(Mandatory=$true)][string]$LibRaw,
    [Parameter(Mandatory=$true)][string]$RawSpeed,
    [Parameter(Mandatory=$true)][string]$RawSpeedPreserveZero,
    [Parameter(Mandatory=$true)][string]$CamerasXml,
    [Parameter(Mandatory=$true)][string]$RawMakase,
    [Parameter(Mandatory=$true)][string]$Rawler,
    [ValidateRange(3,101)][int]$Pairs=5,
    [ValidateRange(3,101)][int]$Runs=7,
    [string]$Output='bench/results/rw2-gx85-benchmark.csv'
)
$ErrorActionPreference='Stop'
if($Pairs%2 -eq 0 -or $Runs%2 -eq 0){throw 'Pairs and Runs must be odd'}
$f=(Resolve-Path -LiteralPath $Sample).Path
$sha='b60c6cf96efba1b21ed21a5517ddbcab2364e7ae1c349b4873226c16050b3c30'
$hash='5997db9de817b63f';$w=4816;$h=3464
if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $sha -or (Get-Item -LiteralPath $f).Length -ne 19742720){throw 'input hash or size mismatch'}
$exe=(Resolve-Path -LiteralPath $Candidate).Path; $old=(Resolve-Path -LiteralPath $Before).Path
$lr=(Resolve-Path -LiteralPath $LibRaw).Path;$rs=(Resolve-Path -LiteralPath $RawSpeed).Path
$xml=(Resolve-Path -LiteralPath $CamerasXml).Path;$rz=(Resolve-Path -LiteralPath $RawSpeedPreserveZero).Path
$rm=(Resolve-Path -LiteralPath $RawMakase).Path;$rw=(Resolve-Path -LiteralPath $Rawler).Path
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}
Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class Rw2MemProof {
[StructLayout(LayoutKind.Sequential)]public struct PMC { public uint cb,PageFaultCount;public UIntPtr PeakWorkingSetSize,WorkingSetSize,QuotaPeakPagedPoolUsage,QuotaPagedPoolUsage,QuotaPeakNonPagedPoolUsage,QuotaNonPagedPoolUsage,PagefileUsage,PeakPagefileUsage,PrivateUsage; }
[DllImport("psapi.dll",SetLastError=true)]public static extern bool GetProcessMemoryInfo(IntPtr process,out PMC counters,uint size);}
'@
function Measure-One($program,$arglist,$kind,$pair){
    $psi=[Diagnostics.ProcessStartInfo]::new();$psi.FileName=$program
    foreach($arg in $arglist){$psi.ArgumentList.Add([string]$arg)}
    $psi.UseShellExecute=$false;$psi.CreateNoWindow=$true;$psi.RedirectStandardOutput=$true;$psi.RedirectStandardError=$true
    $p=[Diagnostics.Process]::new();$p.StartInfo=$psi;[void]$p.Start();$handle=$p.Handle
    $stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
    try{
        if(!$p.WaitForExit(120000)){$p.Kill();throw "benchmark timeout $kind"}
        $p.WaitForExit()
        $c=New-Object Rw2MemProof+PMC;$c.cb=[uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
        if(![Rw2MemProof]::GetProcessMemoryInfo($handle,[ref]$c,$c.cb)){throw 'peak counters failed'}
        $row=($stdout.Result -split '\r?\n'|Where-Object {$_})|ConvertFrom-Csv -Delimiter ([char]9)
        $ww=if($row.raw_width){$row.raw_width}else{$row.width}
        $hh=if($row.raw_height){$row.raw_height}else{$row.height}
        $expected=switch($kind){rawspeed{'bc243f56c19a46d2'};rawler{'1de9afcbda318594'};default{$hash}}
        if($p.ExitCode -ne 0 -or $row.status -ne 'ok' -or $row.raw_hash -ne $expected -or $ww -ne $w -or $hh -ne $h -or $row.raw_samples -ne ([long]$w*$h)){
            throw "truth mismatch $kind"
        }
        [pscustomobject]@{model='Panasonic DMC-GX85 V4 RW2';sha256=$sha;decoder=$kind;pair=$pair;hash=$row.raw_hash;agreed_with_lr_rm=($expected -eq $hash);ms=[double]$row.decode_ms_median;ws=[double]$c.PeakWorkingSetSize.ToUInt64()/1MB;private=[double]$c.PeakPagefileUsage.ToUInt64()/1MB}
    }finally{$p.Dispose()}
}
function Median($a){$s=@($a|Sort-Object);$s[[int][math]::Floor($s.Count/2)]}
$all=@();$names=@('before-vec','before-mapped','vec','mapped','libraw','rawspeed','rawspeed-preserve-zero','rawmakase','rawler')
for($i=0;$i -lt $Pairs;$i++){
    for($j=0;$j -lt $names.Count;$j++){
        $kind=$names[($i+$j)%$names.Count]
        $x=switch($kind){
            'before-vec'{Measure-One $old @('bench','--runs',$Runs,$f) $kind $i}
            'before-mapped'{Measure-One $old @('bench-mapped','--runs',$Runs,$f) $kind $i}
            vec{Measure-One $exe @('bench','--runs',$Runs,$f) $kind $i}
            mapped{Measure-One $exe @('bench-mapped','--runs',$Runs,$f) $kind $i}
            libraw{Measure-One $lr @('--runs',$Runs,$f) $kind $i}
            rawspeed{Measure-One $rs @('--cameras',$xml,'--runs',$Runs,$f) $kind $i}
            'rawspeed-preserve-zero'{Measure-One $rz @('--cameras',$xml,'--runs',$Runs,$f) $kind $i}
            rawmakase{Measure-One $rm @('--runs',$Runs,$f) $kind $i}
            rawler{Measure-One $rw @('--runs',$Runs,$f) $kind $i}
        }
        $all+=$x;Write-Output "$i $kind $($x.ms)"
    }
    $all|Export-Csv $Output
}
foreach($k in $names){
    $a=@($all|Where-Object decoder -eq $k)
    Write-Output ('{0}: {1:F2} ms, WS {2:F2}, private {3:F2}' -f $k,(Median $a.ms),(Median $a.ws),(Median $a.private))
}
foreach($k in @('vec','mapped')){
    foreach($ref in @("before-$k",'libraw','rawmakase','rawspeed-preserve-zero')){
        $ratios=for($i=0;$i -lt $Pairs;$i++){
            $a=$all|Where-Object {$_.pair -eq $i -and $_.decoder -eq $k}
            $b=$all|Where-Object {$_.pair -eq $i -and $_.decoder -eq $ref}
            $a.ms/$b.ms
        }
        Write-Output ('{0}/{1} median paired ratio {2:F4}' -f $k,$ref,(Median $ratios))
    }
}
# RawSpeed and rawler times are recorded with their distinct hashes only;
# do not report these timings as exact-output speed ratios.
