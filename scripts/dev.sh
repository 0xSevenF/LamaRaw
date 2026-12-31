#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Build and run the Blood developer tools. 
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
export LAMARAW_ROOT="$ROOT"
BIN="$ROOT/lamaraw-dev"
if [ ! -x "$BIN" ]; then
  blood build lamaraw_dev.main --release -o "$BIN"
fi
exec "$BIN" "$@"
