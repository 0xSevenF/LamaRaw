#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Portable release build. Default CPU is generic so the binary runs on
# x86-64-v2/v3 and ARM64. Runtime ISA dispatch for SIMD kernels belongs in
# src/native (port/arm64); this script does not bake in AVX2 or NEON.
#
# usage: scripts/build_portable.sh [output]
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
OUT=${1:-"$ROOT/lamaraw-cli"}
CPU=${BLOOD_CPU:-generic}
export BLOOD_CPU="$CPU"
cd "$ROOT"
blood build lamaraw_cli.main -o "$OUT" --release --opt 3 --lto thin
echo "built $OUT (BLOOD_CPU=$CPU, --release --opt 3 --lto thin)"
