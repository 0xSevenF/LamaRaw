#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Race detectors for the threadcheck binary. Local only.
#
# TSan is the pass/fail gate. Valgrind helgrind/DRD do not model Blood 0.0.28
# pool happens-before, so they report worker stores vs the post-join reader
# and std.rt pool internals. Those logs are kept for inspection.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
export PATH="${HOME}/.blood/bin:${PATH}"

echo "=== ThreadSanitizer (blood test --tsan) ==="
blood test --tsan --release
blood build lamaraw_threadcheck.main -o /tmp/lamaraw-threadcheck-tsan --release --tsan
BLOOD_THREADS=4 /tmp/lamaraw-threadcheck-tsan

blood build lamaraw_threadcheck.main -o /tmp/lamaraw-threadcheck --release --symbols

echo "=== Valgrind helgrind (log only) ==="
BLOOD_THREADS=4 valgrind --tool=helgrind --fair-sched=yes /tmp/lamaraw-threadcheck \
  > /tmp/lamaraw-helgrind.log 2>&1 || true
tail -3 /tmp/lamaraw-helgrind.log

echo "=== Valgrind DRD (log only) ==="
BLOOD_THREADS=4 valgrind --tool=drd /tmp/lamaraw-threadcheck \
  > /tmp/lamaraw-drd.log 2>&1 || true
tail -3 /tmp/lamaraw-drd.log

echo "TSan passed; helgrind/DRD logs in /tmp/lamaraw-helgrind.log and /tmp/lamaraw-drd.log"
