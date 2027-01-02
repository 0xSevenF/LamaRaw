#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Cross-compile LamaRaw CLI and C ABI libraries for every Blood 0.0.28
# target this host can emit. Missing SDKs are reported, not treated as
# success. Does not download camera samples.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

if ! command -v blood >/dev/null 2>&1; then
  echo "blood is not on PATH; install Blood 0.0.28 first" >&2
  exit 1
fi

OUT=${LAMARAW_OUT:-"$ROOT/out/targets"}
mkdir -p "$OUT"
LOG="$OUT/build-log.txt"
: > "$LOG"

try_build() {
  name=$1
  shift
  echo "== $name ==" | tee -a "$LOG"
  if "$@" >>"$LOG" 2>&1; then
    echo "BUILD_OK $name" | tee -a "$LOG"
    return 0
  fi
  echo "BUILD_BLOCKED $name" | tee -a "$LOG"
  return 0
}

# A generated public artifact is valid only after private declarations are removed.
build_and_filter() {
  header=$1; shift
  rm -f "$header"
  if "$@" && sh scripts/filter_generated_header.sh "$header"; then return 0; fi
  rm -f "$header"
  return 1
}

# Host / Linux glibc
try_build linux-x64-cli blood build lamaraw_cli.main --target linux-x64 --release --opt 3 -o "$OUT/lamaraw-linux-x64"
try_build linux-x64-cdylib blood build lamaraw-cabi --target linux-x64 --emit cdylib -o "$OUT/liblamaraw-linux-x64.so" --release --opt 3

try_build linux-arm64-cli blood build lamaraw_cli.main --target linux-arm64 --release --opt 3 -o "$OUT/lamaraw-linux-arm64"
try_build linux-arm64-cdylib blood build lamaraw-cabi --target linux-arm64 --emit cdylib -o "$OUT/liblamaraw-linux-arm64.so" --release --opt 3

# IR is host-free and records that Blood accepts the triple.
for t in \
  macos-arm64 \
  windows-x64 windows-arm64 \
  android-arm64 \
  wasm32-wasi wasm32-unknown-unknown \
  x86_64-unknown-linux-musl aarch64-unknown-linux-musl
do
  try_build "ir-$t" blood build lamaraw_cli.main --target "$t" --emit ir -o "$OUT/ir-$t"
done

try_build macos-arm64-cli blood build lamaraw_cli.main --target macos-arm64 --release --opt 3 -o "$OUT/lamaraw-macos-arm64"
try_build windows-x64-cli blood build lamaraw_cli.main --target windows-x64 --release --opt 3 -o "$OUT/lamaraw-windows-x64.exe"
try_build windows-arm64-cli blood build lamaraw_cli.main --target windows-arm64 --release --opt 3 -o "$OUT/lamaraw-windows-arm64.exe"
try_build android-arm64-cli blood build lamaraw_cli.main --target android-arm64 --release --opt 3 -o "$OUT/lamaraw-android-arm64"
mkdir -p "$OUT/android-arm64"
try_build android-arm64-cdylib build_and_filter "$OUT/android-arm64/lamaraw_gen.h" blood build lamaraw-cabi --target android-arm64 --emit cdylib --release --opt 3 --emit-header "$OUT/android-arm64/lamaraw_gen.h" -o "$OUT/android-arm64/liblamaraw.so"
try_build wasm-wasi-cdylib build_and_filter "$OUT/lamaraw-wasm.h" blood build lamaraw-cabi --target wasm32-wasi --emit cdylib --emit-header "$OUT/lamaraw-wasm.h" -o "$OUT/lamaraw-wasi.wasm" --release --opt 3

echo "wrote $LOG"
