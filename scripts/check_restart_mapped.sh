#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Check the mapped CLI against independent restart-fixture hashes. Resolve the
# named TSV columns so adding/reordering benchmark fields cannot break the gate.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
cli=${1:-./lamaraw}
for pair in equal:b313d6e92793f67d unequal:23ed9142af60ec6c unsliced:efaf5347aa4f8633; do
    mode=${pair%%:*}; want=${pair#*:}
    if ! row=$("$cli" bench-mapped --runs 1 "build/cr2-rst-$mode.cr2.dng"); then
        printf 'Restart mapped CLI failed: %s\n' "$mode" >&2
        exit 1
    fi
    if ! printf '%s\n' "$row" | awk -F '\t' -v want="$want" '
        NR == 1 {
            for (i = 1; i <= NF; i++) {
                if ($i == "status") { status = i; nstatus++ }
                if ($i == "raw_hash") { hash = i; nhash++ }
            }
        }
        NR == 2 { ok = (nstatus == 1 && nhash == 1 && $status == "ok" && $hash == want) }
        END { exit !(NR == 2 && ok) }
    '; then
        printf 'Restart mapped DNG mismatch: %s (expected %s)\n%s\n' "$mode" "$want" "$row" >&2
        exit 1
    fi
    printf 'Restart mapped DNG %s: %s exact\n' "$mode" "$want"
done
