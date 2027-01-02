# SPDX-License-Identifier: LGPL-2.1-or-later
# Only remove the three private burst-frame roots from Blood-generated headers.
[CmdletBinding()]
param([string]$Header, [switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$Encoding = [System.Text.Encoding]::GetEncoding(28591) # reversible byte-to-char mapping
function Filter-Header([string]$Path) {
    $Full = (Resolve-Path -LiteralPath $Path).Path
    $Text = $Encoding.GetString([IO.File]::ReadAllBytes($Full))
    foreach ($Name in @('lamaraw_cr3_frame_shape_borrow_internal','lamaraw_cr3_frame_decode_borrow_internal','lamaraw_cr3_frame_calibration_borrow_internal')) {
        $Pattern = '(?m)^extern int32_t ' + [regex]::Escape($Name) + '\([^\r\n]*\);(?:\r\n|\n|\z)'
        $Matches = [regex]::Matches($Text,$Pattern)
        if ($Matches.Count -ne 1) { throw 'Unexpected internal CR3 frame declarations in generated header' }
        $Text = [regex]::Replace($Text,$Pattern,'')
        if ([regex]::IsMatch($Text,'(?<![A-Za-z0-9_])' + [regex]::Escape($Name) + '(?![A-Za-z0-9_])')) { throw 'Unexpected internal CR3 frame declaration' }
    }
    $Temp = "$Full.filter.$([guid]::NewGuid().ToString('N'))"
    try {
        [IO.File]::WriteAllBytes($Temp,$Encoding.GetBytes($Text))
        Move-Item -LiteralPath $Temp -Destination $Full -Force
    } finally { if (Test-Path -LiteralPath $Temp) { Remove-Item -LiteralPath $Temp -Force } }
}
function Assert-Bytes([string]$Path,[string]$Expected) {
    if ([BitConverter]::ToString([IO.File]::ReadAllBytes($Path)) -cne [BitConverter]::ToString($Encoding.GetBytes($Expected))) { throw 'Header filter changed other bytes' }
}
function Test-Rejection([string]$Path,[string]$Text) {
    [IO.File]::WriteAllBytes($Path,$Encoding.GetBytes($Text)); $Rejected = $false
    try { Filter-Header $Path } catch { $Rejected = $true }
    if (!$Rejected) { throw 'Invalid generated header accepted' }
    Assert-Bytes $Path $Text
}
if ($SelfTest) {
    if ($Header) { throw 'Specify Header or SelfTest, not both' }
    $Dir = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $Dir | Out-Null
    try {
        $Path = Join-Path $Dir 'header.h'
        $Shape = 'extern int32_t lamaraw_cr3_frame_shape_borrow_internal(const uint8_t *p);'
        $Decode = 'extern int32_t lamaraw_cr3_frame_decode_borrow_internal(const uint8_t *p);'
        $Calibration = 'extern int32_t lamaraw_cr3_frame_calibration_borrow_internal(const uint8_t *p);'
        $Stable = 'extern int32_t lamaraw_cr3_memory_frame_info_v1(const uint8_t *p);'
        $Similar = 'extern int32_t lamaraw_cr3_frame_shape_borrow_internal_extra(void);'
        $Text = "/* header */`r`n$Shape`r`n$Stable`r`n  `r`n$Decode`r`n$Calibration`r`n$Similar"
        [IO.File]::WriteAllBytes($Path,$Encoding.GetBytes($Text)); Filter-Header $Path
        Assert-Bytes $Path "/* header */`r`n$Stable`r`n  `r`n$Similar"
        Test-Rejection $Path "$Text`r`n$Shape`r`n"
        Test-Rejection $Path "$Stable`n"
        Write-Host 'Generated-header filter self-test OK'
    } finally { Remove-Item -LiteralPath $Dir -Recurse -Force }
} elseif ($Header) { Filter-Header $Header } else { throw 'Specify Header or SelfTest' }
