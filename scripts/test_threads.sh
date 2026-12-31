#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Local thread-count sweep. No network, no camera samples.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
export PATH="${HOME}/.blood/bin:${PATH}"

blood test
blood build lamaraw_threadcheck.main -o /tmp/lamaraw-threadcheck --release

t=1
while [ "$t" -le 32 ]; do
  echo "=== BLOOD_THREADS=$t ==="
  BLOOD_THREADS=$t /tmp/lamaraw-threadcheck
  t=$((t + 1))
done
echo "thread sweep 1..32 passed"
