#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Linux counterpart used to verify the Windows workaround path:
# emit IR, build with symbols, llvm-objdump the hot function.
set -eu
ENTRY="${1:-lamaraw_cli.main}"
FN="${2:-decode_pred1_c1_direct}"
OUT="${3:-/tmp/lamaraw-profile}"
mkdir -p "$OUT"
blood build "$ENTRY" --release --emit ir -o "$OUT/ir"
blood build "$ENTRY" -o "$OUT/lamaraw" --release --opt 3 --lto thin --symbols
llvm-objdump -d "$OUT/lamaraw" > "$OUT/objdump.txt"
llvm-nm "$OUT/lamaraw" | grep "$FN" > "$OUT/symbols.txt" || true
echo "wrote $OUT"
