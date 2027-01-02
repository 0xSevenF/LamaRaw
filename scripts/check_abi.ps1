# SPDX-License-Identifier: LGPL-2.1-or-later
# Check that a built LamaRaw library exports the stable lamaraw_* ABI.
# Windows: llvm-readobj (PE exports), then dumpbin. No Python.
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
    "lamaraw_file_as_shot_neutral_v1",
    "lamaraw_file_camera_wb_v1",
    "lamaraw_file_optical_black_v1",
    "lamaraw_measure_optical_black_v1",
    "lamaraw_file_make",
    "lamaraw_file_model",
    "lamaraw_decode",
    "lamaraw_decode_strided",
    "lamaraw_decode_u16_v1",
    "lamaraw_memory_info_v1",
    "lamaraw_decode_memory_u16_v1",
    "lamaraw_cr3_memory_image_info_v1",
    "lamaraw_decode_cr3_memory_image_u16_v1",
    "lamaraw_cr3_memory_frame_info_v1",
    "lamaraw_cr3_memory_frame_calibration_v1",
    "lamaraw_decode_cr3_memory_frame_u16_v1",
    "lamaraw_decode_headerless_u16_v1",
    "lamaraw_cr2_memory_image_info_v1",
    "lamaraw_decode_cr2_memory_image_u16_v1",
    "lamaraw_dng_float_info_v1",
    "lamaraw_decode_dng_float_bits_v1",
    "lamaraw_cr2_reduced_memory_info_v1",
    "lamaraw_decode_cr2_reduced_memory_u16_v1",
    "lamaraw_preview_count",
    "lamaraw_preview_info",
    "lamaraw_preview_extract"
)

function Get-ExportNames {
    # PE/COFF release DLLs can have no COFF symbol table while still exporting
    # their complete ABI. Read the PE export directory, not llvm-nm symbols.
    $llvm = Get-Command llvm-readobj.exe -CommandType Application -ErrorAction SilentlyContinue
    if ($llvm) {
        $output = & $llvm.Source --coff-exports $Lib
        if ($LASTEXITCODE -ne 0) { throw "llvm-readobj failed for $Lib" }
        foreach ($line in $output) {
            if ($line -cmatch '^\s*Name:\s+(\S+)\s*$') {
                $Matches[1]
            }
        }
        return
    }
    $dumpbin = Get-Command dumpbin.exe -CommandType Application -ErrorAction SilentlyContinue
    if ($dumpbin) {
        $output = & $dumpbin.Source /EXPORTS $Lib
        if ($LASTEXITCODE -ne 0) { throw "dumpbin failed for $Lib" }
        foreach ($line in $output) {
            if ($line -cmatch '^\s*\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(\S+)') {
                $Matches[1]
            }
        }
        return
    }
    throw "need llvm-readobj or dumpbin on PATH"
}

$exports = @(Get-ExportNames)
$missing = @($Required | Where-Object { $exports -cnotcontains $_ })
if ($missing.Count -gt 0) {
    throw ("missing ABI symbols: " + ($missing -join ", "))
}
Write-Host "ABI check ok: $($Required.Count) required symbols in $Lib"
