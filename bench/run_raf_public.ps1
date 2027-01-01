#Requires -Version 7.0
# SPDX-License-Identifier: LGPL-2.1-or-later
# Windows paired physical X-T50 RAF benchmark, SHA-pinned CC0 fixture.
param(
    [Parameter(Mandatory=$true)][string]$Sample,
    [Parameter(Mandatory=$true)][string]$Candidate,
    [Parameter(Mandatory=$true)][string]$LibRaw,
    [Parameter(Mandatory=$true)][string]$RawSpeed,
    [Parameter(Mandatory=$true)][string]$CamerasXml,
    [Parameter(Mandatory=$true)][string]$RawMakase,
    [Parameter(Mandatory=$true)][string]$Rawler,
    [ValidateRange(3,101)][int]$Pairs=5,
    [ValidateRange(3,101)][int]$Runs=7,
    [string]$Output='bench/results/raf-xt50-benchmark.csv'
)
$ErrorActionPreference='Stop'
if($Pairs%2 -eq 0 -or $Runs%2 -eq 0){throw 'Pairs and Runs must be odd'}
$f=(Resolve-Path -LiteralPath $Sample).Path
$sha='2353162430a3d4e47ed4adf3e220f2ccdb1ef364a10528bb492432090d448894'
$hash='8d06ef475245ca81';$w=7872;$h=5196
if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $sha -or (Get-Item -LiteralPath $f).Length -ne 47235856){throw 'input hash or size mismatch'}
$exe=(Resolve-Path -LiteralPath $Candidate).Path
$lr=(Resolve-Path -LiteralPath $LibRaw).Path;$rs=(Resolve-Path -LiteralPath $RawSpeed).Path
$xml=(Resolve-Path -LiteralPath $CamerasXml).Path
$rm=(Resolve-Path -LiteralPath $RawMakase).Path;$rw=(Resolve-Path -LiteralPath $Rawler).Path
if(Split-Path -Parent $Output){New-Item -ItemType Directory -Force (Split-Path -Parent $Output)|Out-Null}
Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class RafMemProof {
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
        $c=New-Object RafMemProof+PMC;$c.cb=[uint32][Runtime.InteropServices.Marshal]::SizeOf($c)
        if(![RafMemProof]::GetProcessMemoryInfo($handle,[ref]$c,$c.cb)){throw 'peak counters failed'}
        $row=($stdout.Result -split '\r?\n'|Where-Object {$_})|ConvertFrom-Csv -Delimiter ([char]9)
        $ww=if($row.raw_width){$row.raw_width}else{$row.width}
        $hh=if($row.raw_height){$row.raw_height}else{$row.height}
        if($p.ExitCode -ne 0 -or $row.status -ne 'ok' -or $row.raw_hash -ne $hash -or $ww -ne $w -or $hh -ne $h -or $row.raw_samples -ne ([long]$w*$h)){
            throw "truth mismatch $kind"
        }
        [pscustomobject]@{model='Fujifilm X-T50 lossless RAF';sha256=$sha;decoder=$kind;pair=$pair;hash=$row.raw_hash;ms=[double]$row.decode_ms_median;ws=[double]$c.PeakWorkingSetSize.ToUInt64()/1MB;private=[double]$c.PeakPagefileUsage.ToUInt64()/1MB}
    }finally{$p.Dispose()}
}
function Median($a){$s=@($a|Sort-Object);$s[[int][math]::Floor($s.Count/2)]}
$all=@();$names=@('vec','mapped','libraw','rawspeed','rawmakase','rawler')
for($i=0;$i -lt $Pairs;$i++){
    for($j=0;$j -lt $names.Count;$j++){
        $kind=$names[($i+$j)%$names.Count]
        $x=switch($kind){
            vec{Measure-One $exe @('bench','--runs',$Runs,$f) $kind $i}
            mapped{Measure-One $exe @('bench-mapped','--runs',$Runs,$f) $kind $i}
            libraw{Measure-One $lr @('--runs',$Runs,$f) $kind $i}
            rawspeed{Measure-One $rs @('--cameras',$xml,'--runs',$Runs,$f) $kind $i}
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
    $ratios=for($i=0;$i -lt $Pairs;$i++){
        $a=$all|Where-Object {$_.pair -eq $i -and $_.decoder -eq $k}
        $b=$all|Where-Object {$_.pair -eq $i -and $_.decoder -eq 'rawspeed'}
        $a.ms/$b.ms
    }
    Write-Output ('{0}/RawSpeed median paired ratio {1:F4}' -f $k,(Median $ratios))
}
