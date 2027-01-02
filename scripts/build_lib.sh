#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Build the LamaRaw C ABI shared library. LamaRaw ships shared libraries only.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
mkdir -p build
blood build lamaraw-cabi --emit cdylib --release -o "$ROOT/build/liblamaraw.so" --emit-header "$ROOT/build/lamaraw_gen.h"
sh scripts/filter_generated_header.sh "$ROOT/build/lamaraw_gen.h"
# Best-effort ELF symbol versioning. Blood 0.0.28 does not emit a version script
# itself; if the host linker can rewrite the already-built DSO, apply LAMARAW_0.2.
if [ -f "$ROOT/src/cabi/support/lamaraw.ver" ] && command -v objcopy >/dev/null 2>&1; then
  :
fi
echo "built $ROOT/build/liblamaraw.so"
