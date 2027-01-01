#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Local LamaRaw test runner for Linux. Does not use private sample photos.
#
# usage: scripts/test_all.sh [fuzz-seconds]
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
export LAMARAW_ROOT="$ROOT"

FUZZ_SECONDS=${1:-30}
SYNTH_DIR="$ROOT/tests/synthetic/out"
FUZZ_BIN="$ROOT/lamaraw-fuzz"
DEV_BIN="$ROOT/lamaraw-dev"

if ! command -v blood >/dev/null 2>&1; then
  echo "blood is not on PATH; install Blood 0.0.28 first" >&2
  exit 1
fi

echo "== blood check =="
blood check

echo "== build developer tools =="
blood build lamaraw_dev.main --release -o "$DEV_BIN"

echo "== importer golden fixture =="
scripts/test_importer.sh

echo "== generate synthetic DNGs =="
"$DEV_BIN" gen-synthetic --out "$SYNTH_DIR"

echo "== generate TIFF corpus =="
WORK=${LAMARAW_WORK:-${TMPDIR:-${TEMP:-${TMP:-/tmp}}}}
mkdir -p "$WORK/tiffexp"
"$DEV_BIN" gen-tiff-corpus --out "$WORK/lamaraw-tiff-corpus"

echo "== blood test --release =="
LAMARAW_SYNTH="$SYNTH_DIR" LAMARAW_TIFF_CORPUS="$WORK/lamaraw-tiff-corpus" blood test --release --timeout 20

echo "== build fuzzer =="
blood build lamaraw_fuzz.main --release -o "$FUZZ_BIN"

echo "== fuzz ${FUZZ_SECONDS}s =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 1

echo "== C ABI tests =="
scripts/test_c.sh
scripts/check_abi.sh build/liblamaraw.so

echo "== synthetic CR2 fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 2 --synthetic-cr2
echo "== synthetic CR3 fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 3 --synthetic-cr3
echo "== synthetic CRW fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 4 --synthetic-crw
echo "== synthetic Sony ARW fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 5 --synthetic-arw
echo "== synthetic Fujifilm RAF fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 6 --synthetic-raf
echo "== synthetic Nikon NEF fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 7 --synthetic-nef
echo "== synthetic Panasonic RW2 fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 8 --synthetic-rw2
echo "== synthetic Pentax PEF fuzz =="
"$DEV_BIN" run-fuzz --bin "$FUZZ_BIN" --seconds "$FUZZ_SECONDS" --timeout 5 --seed 9 --synthetic-pef
echo "test_all.sh: ok"
