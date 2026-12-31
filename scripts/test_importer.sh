#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Check lamaraw-dev import-cameras against the committed golden fixture.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
export LAMARAW_ROOT="$ROOT"

DEV_BIN="$ROOT/lamaraw-dev"
if [ ! -x "$DEV_BIN" ]; then
  blood build lamaraw_dev.main --release -o "$DEV_BIN"
fi

WORK=${LAMARAW_WORK:-${TMPDIR:-${TEMP:-${TMP:-/tmp}}}}
OUT="$WORK/lamaraw-importer-golden"
rm -rf "$OUT"
mkdir -p "$OUT"

"$DEV_BIN" import-cameras \
  --libraw "$ROOT/tests/importer/libraw" \
  --rawmakase "$ROOT/tests/importer/rawmakase" \
  --out "$OUT"

if ! diff -ru "$ROOT/tests/importer/golden" "$OUT"; then
  echo "importer golden fixture mismatch" >&2
  exit 1
fi
echo "importer golden fixture: ok"
