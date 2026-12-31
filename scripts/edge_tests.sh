#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Local edge-case suite. Does not use camera photos.
#
# usage: scripts/edge_tests.sh [fuzz-seconds]
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
export LAMARAW_ROOT="$ROOT"
FUZZ_SECONDS=${1:-20}
export PATH="${HOME}/.blood/bin:${PATH}"

if ! command -v blood >/dev/null 2>&1; then
  echo "blood is not on PATH" >&2
  exit 1
fi

DEV_BIN="$ROOT/lamaraw-dev"
blood build lamaraw_dev.main --release -o "$DEV_BIN"

echo "== generate edge cases =="
"$DEV_BIN" gen-edge --out tests/edge
if [ -f tools/dev/fmt_edge.blood ]; then
  "$DEV_BIN" gen-fmt-edge tiff --out tests/edge/tiff
fi

echo "== blood check =="
blood check

echo "== blood test =="
LAMARAW_EDGE="$ROOT/tests/edge" blood test --release --timeout 20

echo "== build =="
blood build lamaraw_cli.main --release -o "$ROOT/lamaraw-cli"
blood build lamaraw_fuzz.main --release -o "$ROOT/lamaraw-fuzz"

echo "== harness =="
"$DEV_BIN" edge-harness --cli "$ROOT/lamaraw-cli" --fuzz "$ROOT/lamaraw-fuzz" --dir tests/edge --timeout 1

echo "== property =="
"$DEV_BIN" prop-decode --cli "$ROOT/lamaraw-cli" --count 12 --seed 1

echo "== fuzz ${FUZZ_SECONDS}s =="
"$DEV_BIN" edge-fuzz --bin "$ROOT/lamaraw-fuzz" --seconds "$FUZZ_SECONDS" --timeout 1 --seed 1

echo "edge_tests.sh: ok"
