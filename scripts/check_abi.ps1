# SPDX-License-Identifier: LGPL-2.1-or-later
# Check that a built LamaRaw library exports the stable lamaraw_* ABI.
# Windows: llvm-nm, then dumpbin. No Python.
param(
    [string]$Lib = "build\lamaraw.dll"
)

$ErrorActionPreference = "Stop"
if (-not (Test-Path $Lib)) {
    throw "missing library: $Lib"
}

$Required = @(
    "lamaraw_abi_version",
    "lamaraw_version_packed",
    "lamaraw_context_create",
    "lamaraw_context_destroy",
    "lamaraw_context_load_baked",
    "lamaraw_context_load_overlay",
    "lamaraw_camera_count",
    "lamaraw_camera_db_build",
    "lamaraw_camera_format_version",
    "lamaraw_last_error_code",
    "lamaraw_probe_memory",
    "lamaraw_open_memory",
    "lamaraw_open_path",
    "lamaraw_file_destroy",
    "lamaraw_file_width",
    "lamaraw_file_height",
    "lamaraw_file_cpp",
    "lamaraw_file_bits",
    "lamaraw_file_white",
    "lamaraw_file_orientation",
    "lamaraw_file_black",
    "lamaraw_file_crop",
    "lamaraw_file_cfa",
    "lamaraw_file_matrix",
    "lamaraw_file_make",
    "lamaraw_file_model",
    "lamaraw_decode",
    "lamaraw_decode_strided",
    "lamaraw_preview_count",
    "lamaraw_preview_info",
    "lamaraw_preview_extract"
)

function Get-ExportText {
    $llvm = Get-Command llvm-nm -ErrorAction SilentlyContinue
    if ($llvm) {
        return & llvm-nm --defined-only $Lib
    }
    $dumpbin = Get-Command dumpbin -ErrorAction SilentlyContinue
    if ($dumpbin) {
        return & dumpbin /EXPORTS $Lib
    }
    throw "need llvm-nm or dumpbin on PATH"
}

$text = Get-ExportText | Out-String
$missing = @()
foreach ($name in $Required) {
    if ($text -notmatch [regex]::Escape($name)) {
        $missing += $name
    }
}
if ($missing.Count -gt 0) {
    $missing | ForEach-Object { Write-Error "missing ABI symbol: $_" }
    exit 1
}
Write-Host "ABI check ok: $($Required.Count) required symbols in $Lib"
