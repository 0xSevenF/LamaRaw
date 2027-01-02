#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Check that a built LamaRaw library exports the stable lamaraw_* ABI.
# Linux: nm or objdump. macOS: nm. No Python.
set -eu

LIB=${1:-build/liblamaraw.so}
if [ ! -f "$LIB" ]; then
  echo "missing library: $LIB" >&2
  exit 1
fi

REQUIRED="
lamaraw_abi_version
lamaraw_version_packed
lamaraw_context_create
lamaraw_context_destroy
lamaraw_context_load_baked
lamaraw_context_load_overlay
lamaraw_camera_count
lamaraw_camera_db_build
lamaraw_camera_format_version
lamaraw_last_error_code
lamaraw_probe_memory
lamaraw_open_memory
lamaraw_open_path
lamaraw_file_destroy
lamaraw_file_width
lamaraw_file_height
lamaraw_file_cpp
lamaraw_file_bits
lamaraw_file_white
lamaraw_file_orientation
lamaraw_file_black
lamaraw_file_crop
lamaraw_file_cfa
lamaraw_file_matrix
lamaraw_file_as_shot_neutral_v1
lamaraw_file_camera_wb_v1
lamaraw_file_optical_black_v1
lamaraw_measure_optical_black_v1
lamaraw_file_make
lamaraw_file_model
lamaraw_decode
lamaraw_decode_strided
lamaraw_decode_u16_v1
lamaraw_memory_info_v1
lamaraw_decode_memory_u16_v1
lamaraw_cr3_memory_image_info_v1
lamaraw_decode_cr3_memory_image_u16_v1
lamaraw_cr3_memory_frame_info_v1
lamaraw_cr3_memory_frame_calibration_v1
lamaraw_decode_cr3_memory_frame_u16_v1
lamaraw_decode_headerless_u16_v1
lamaraw_cr2_memory_image_info_v1
lamaraw_decode_cr2_memory_image_u16_v1
lamaraw_dng_float_info_v1
lamaraw_decode_dng_float_bits_v1
lamaraw_cr2_reduced_memory_info_v1
lamaraw_decode_cr2_reduced_memory_u16_v1
lamaraw_preview_count
lamaraw_preview_info
lamaraw_preview_extract
"

list_symbols() {
  if [ "$(uname -s)" = "Darwin" ]; then
    # Mach-O symbols have a leading underscore; LLVM nm may support -D on
    # macOS without listing any symbols from a .dylib.
    nm -gU "$LIB" | awk '{ sub(/^_/, "", $NF); print $NF }'
  elif command -v nm >/dev/null 2>&1; then
    nm -D --defined-only "$LIB" 2>/dev/null || nm -gU "$LIB"
  elif command -v objdump >/dev/null 2>&1; then
    objdump -T "$LIB"
  elif command -v llvm-nm >/dev/null 2>&1; then
    llvm-nm -D --defined-only "$LIB"
  else
    echo "need nm, objdump, or llvm-nm" >&2
    exit 1
  fi
}

SYMS=$(list_symbols | awk '{print $NF}' | sed 's/@.*//')
missing=0
count=0
for name in $REQUIRED; do
  count=$((count + 1))
  if ! printf '%s\n' "$SYMS" | grep -qx "$name"; then
    echo "missing ABI symbol: $name" >&2
    missing=1
  fi
done

if [ "$missing" -ne 0 ]; then
  exit 1
fi
echo "ABI check ok: $count required symbols in $LIB"
