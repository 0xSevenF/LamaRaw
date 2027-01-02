#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Cross-compile linux-arm64 LamaRaw and check bit-exact output under
# qemu-aarch64 user-mode. qemu timings are not hardware measurements.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

if ! command -v blood >/dev/null 2>&1; then
  echo "blood is not on PATH; install Blood 0.0.28 first" >&2
  exit 1
fi
if ! command -v qemu-aarch64 >/dev/null 2>&1 && ! command -v qemu-aarch64-static >/dev/null 2>&1; then
  echo "qemu-aarch64 is required" >&2
  exit 1
fi

QEMU=$(command -v qemu-aarch64 || command -v qemu-aarch64-static)
SYSROOT=${LAMARAW_AARCH64_SYSROOT:-/usr/aarch64-linux-gnu}
OUT=${LAMARAW_OUT:-"$ROOT/out/arm64-qemu"}
SYNTH="$ROOT/tests/synthetic/out"
mkdir -p "$OUT"

blood build lamaraw_dev.main --release -o "$ROOT/lamaraw-dev"
"$ROOT/lamaraw-dev" gen-synthetic --out "$SYNTH"

echo "== host x86-64 CLI =="
blood build lamaraw_cli.main --target linux-x64 --release --opt 3 -o "$OUT/lamaraw-x64"
echo "== linux-arm64 CLI =="
blood build lamaraw_cli.main --target linux-arm64 --release --opt 3 -o "$OUT/lamaraw-arm64"
echo "== linux-arm64 C ABI =="
blood build lamaraw-cabi --target linux-arm64 --emit cdylib --emit-header "$OUT/lamaraw.h" -o "$OUT/liblamaraw-arm64.so" --release --opt 3
sh scripts/filter_generated_header.sh "$OUT/lamaraw.h"

hash_file() {
  bin=$1
  dng=$2
  "$bin" bench --runs 1 "$dng" | awk -F '\t' 'NR==2 { print $14 }'
}

echo "== synthetic hashes: x86 vs qemu ARM64 vs forced scalar =="
fail=0
for dng in "$SYNTH"/uncomp16.dng "$SYNTH"/uncomp12.dng "$SYNTH"/lj92.dng "$SYNTH"/tiled16.dng; do
  hx=$(hash_file "$OUT/lamaraw-x64" "$dng")
  hs=$(LAMARAW_SIMD=scalar hash_file "$OUT/lamaraw-x64" "$dng")
  ha=$($QEMU -L "$SYSROOT" "$OUT/lamaraw-arm64" bench --runs 1 "$dng" | awk -F '\t' 'NR==2 { print $14 }')
  hsa=$(LAMARAW_SIMD=scalar $QEMU -L "$SYSROOT" "$OUT/lamaraw-arm64" bench --runs 1 "$dng" | awk -F '\t' 'NR==2 { print $14 }')
  echo "$(basename "$dng") x86=$hx scalar=$hs arm=$ha arm_scalar=$hsa"
  if [ "$hx" != "$hs" ] || [ "$hx" != "$ha" ] || [ "$hx" != "$hsa" ]; then
    echo "HASH_MISMATCH $dng" >&2
    fail=1
  fi
done

if command -v aarch64-linux-gnu-gcc >/dev/null 2>&1; then
  echo "== NEON vs scalar unpack =="
  cat > "$OUT/neon_selftest.c" << 'EOF'
#include "lr_intrin.h"
#include <stdio.h>
#include <stdlib.h>
static int check(uint32_t bps, int little, uint64_t n) {
    size_t src_n = (size_t)((n * bps + 7) / 8) + 8;
    uint8_t *src = calloc(src_n, 1);
    uint16_t *a = calloc(n, 2), *b = calloc(n, 2);
    for (size_t i = 0; i < src_n; i++) src[i] = (uint8_t)(i * 37u + 11u);
    lr_simd_force(1);
    lr_unpack_row(src, src_n, 0, a, n, 0, n, bps, little, NULL, 0);
    if (lr_simd_force(5) != 0) return 1;
    lr_unpack_row(src, src_n, 0, b, n, 0, n, bps, little, NULL, 0);
    int bad = 0;
    for (uint64_t i = 0; i < n; i++) if (a[i] != b[i]) bad++;
    free(src); free(a); free(b);
    return bad;
}
int main(void) {
    uint32_t bps[] = {8,10,12,14,16};
    uint64_t ns[] = {1,7,8,15,16,32,64};
    int fails = 0;
    for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) {
        fails += check(bps[i], 1, ns[j]) != 0;
        if (bps[i] == 16) fails += check(16, 0, ns[j]) != 0;
    }
    puts(fails ? "neon mismatch" : "neon==scalar");
    return fails ? 1 : 0;
}
EOF
  aarch64-linux-gnu-gcc -O3 -o "$OUT/neon_selftest" "$OUT/neon_selftest.c" \
    src/native/lr_intrin.c src/native/lr_simd_sse41.c src/native/lr_simd_avx2.c \
    src/native/lr_simd_avx512.c src/native/lr_simd_neon.c src/native/lr_simd_wasm.c \
    -I src/native
  $QEMU -L "$SYSROOT" "$OUT/neon_selftest"
fi

if [ "$fail" -ne 0 ]; then
  exit 1
fi
echo "test_arm64_qemu.sh: ok"
