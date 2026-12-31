#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Profile-guided build for the portable LamaRaw CLI.
#
#   scripts/build_pgo.sh synth
#       Profile on the local synthetic DNGs under $LAMARAW_SYNTH_LARGE
#       (default /tmp/synth-large) and $LAMARAW_SYNTH (default /tmp/synth).
#   scripts/build_pgo.sh photos FILE [FILE...]
#       Profile on public corpus files from $LAMARAW_SAMPLES, referenced in place.
#       Never downloads samples.
#
# Requires: blood 0.0.28, clang/lld, a host llvm-profdata whose version matches
# the LLVM that produced the .profraw files, and libclang_rt.profile for
# --pgo generate. Default BLOOD_CPU=generic (portable). Set BLOOD_CPU=native
# only for a machine-local build.
#
# Output: $PGO_OUT (default ./lamaraw-cli-pgo) and $PGO_DIR/merged.profdata.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
MODE=${1:-synth}
shift || true
CPU=${BLOOD_CPU:-generic}
export BLOOD_CPU="$CPU"
PGO_DIR=${PGO_DIR:-"$ROOT/build/pgo"}
PGO_OUT=${PGO_OUT:-"$ROOT/lamaraw-cli-pgo"}
PROFDATA=${LLVM_PROFDATA:-llvm-profdata}

if ! command -v "$PROFDATA" >/dev/null 2>&1; then
  echo "llvm-profdata not found; install a matching LLVM and set LLVM_PROFDATA" >&2
  exit 1
fi

mkdir -p "$PGO_DIR/prof"
rm -f "$PGO_DIR/prof"/*.profraw "$PGO_DIR/merged.profdata"

cd "$ROOT"
echo "PGO generate (BLOOD_CPU=$CPU)"
blood build lamaraw_cli.main -o "$PGO_DIR/gen" --release --opt 3 --lto thin --pgo generate="$PGO_DIR/prof"

export LLVM_PROFILE_FILE="$PGO_DIR/prof/lamaraw-%p.profraw"

run_one() {
  f=$1
  if [ ! -f "$f" ]; then
    echo "skip missing $f" >&2
    return 0
  fi
  "$PGO_DIR/gen" bench --runs 1 "$f" >/dev/null
}

if [ "$MODE" = "synth" ]; then
  LARGE=${LAMARAW_SYNTH_LARGE:-/tmp/synth-large}
  SMALL=${LAMARAW_SYNTH:-/tmp/synth}
  for f in \
    "$LARGE/large_uncomp16.dng" \
    "$LARGE/large_uncomp12.dng" \
    "$LARGE/large_uncomp14.dng" \
    "$LARGE/large_tiled16.dng" \
    "$LARGE/large_lj92.dng" \
    "$SMALL/uncomp16.dng" \
    "$SMALL/uncomp12.dng" \
    "$SMALL/lj92.dng" \
    "$SMALL/tiled16.dng"
  do
    run_one "$f"
  done
elif [ "$MODE" = "photos" ]; then
  if [ "$#" -lt 1 ]; then
    echo "usage: scripts/build_pgo.sh photos FILE [FILE...]" >&2
    exit 1
  fi
  for f in "$@"; do
    run_one "$f"
  done
else
  echo "usage: scripts/build_pgo.sh synth|photos [FILE...]" >&2
  exit 1
fi

"$PROFDATA" merge -output="$PGO_DIR/merged.profdata" "$PGO_DIR/prof"/*.profraw
echo "PGO use $PGO_DIR/merged.profdata"
blood build lamaraw_cli.main -o "$PGO_OUT" --release --opt 3 --lto thin --pgo use="$PGO_DIR/merged.profdata"
echo "built $PGO_OUT"
