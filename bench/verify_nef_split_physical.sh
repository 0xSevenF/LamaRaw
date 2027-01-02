#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# Distinct physical native-stage proof. Stored SHA-256 and FNV values were
# independently reproduced twice against both pinned live LibRaw versions.
# No reference renderer, no sample/pixel upload, no automatic retry.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/lamaraw-nef-split.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
g++ -std=c++17 -O2 bench/nef_native_file_fnv.cpp -o "$work/fnv"
g++ -std=c++17 -O2 -Iinclude bench/nef_native_abi_compare.cpp -Lbuild -llamaraw -Wl,-rpath,"$root/build" -pthread -o "$work/abi"
g++ -std=c++17 -O2 -Iinclude bench/nef_native_lossy14_malformed.cpp -Lbuild -llamaraw -Wl,-rpath,"$root/build" -pthread -o "$work/malformed"
g++ -std=c++17 -O2 bench/nef_scalar_native_oracle_v3.cpp -o "$work/scalar"
"$work/scalar" --self-test
printf 'candidate=%s tree=%s\n' "$(git rev-parse HEAD)" "$(git rev-parse HEAD^{tree})"

prove() {
    local model=$1 bytes=$2 input_sha=$3 url=$4 native_sha=$5 fnv=$6 split=$7 guards=$8
    shift 8
    local input="$work/$model.nef" ref="$work/$model.ref.u16le" dump="$work/$model.actual.u16le"
    # Exactly one download attempt. Even failure leaves the pacing gap.
    if curl --fail --silent --show-error --location --max-redirs 3 --retry 0 --max-time 120 --max-filesize "$bytes" --output "$input" "$url"; then
        sleep 45
    else
        sleep 45
        echo "Physical input unavailable: $model"; return 1
    fi
    test "$(stat -c %s "$input")" = "$bytes"
    printf '%s  %s\n' "$input_sha" "$input" | sha256sum -c -
    # Independent bounded metadata observer; no raw data printed.
    perl bench/nef_interp12_bounds_probe.pl "$input" "$@" 4352 2868 2868 be 16 "$split"
    for mode in bench bench-mapped; do
        for budget in 0 268435456; do
            ./lamaraw "$mode" --runs 1 --max-memory "$budget" --dump "$dump" "$input"
            test "$(stat -c %s "$dump")" = 24963072
            printf '%s  %s\n' "$native_sha" "$dump" | sha256sum -c -
            test "$("$work/fnv" "$dump" 24963072)" = "$fnv"
            if [ ! -f "$ref" ]; then mv "$dump" "$ref"; else cmp "$ref" "$dump"; rm "$dump"; fi
            printf '%s %s budget=%s exact SHA=%s FNV=%s\n' "$model" "$mode" "$budget" "$native_sha" "$fnv"
        done
    done
    # All C ABI data/ROI paths compare against the independently SHA-verified full raster.
    "$work/abi" "$input" "$ref" 4352 2868 4095 12 | tee "$work/$model.abi.log"
    test "$(grep -c ' exact$' "$work/$model.abi.log")" = 14
    "$work/malformed" "$input" 4352 2868 12 "$split" | tee "$work/$model.guards.log"
    test "$(grep -c 'guard=exact' "$work/$model.guards.log")" = "$guards"
    rm -f "$input" "$ref" "$dump"
    printf 'VERIFIED %s input=%s native_sha256=%s native_fnv64=%s split=%s ABI=14 CLI=4 guards=%s\n' "$model" "$input_sha" "$native_sha" "$fnv" "$split" "$guards"
}
prove D5000 14319772 b6fb03eaded625af8ed024da232fdd7d433c06a457bd9a7a27a6f9ca2c42a228 \
'https://rawdb.dnglab.org/api/download/Nikon/D5000/raw_modes/NIKON%20D5000_ISO_200_12bits_Lossy%20%28type%202%29.NEF' \
06f8915412beb6982e48dd815e53a6a7fd4259256ce56cd61f74b2156676a013 79cc4aa92865036f 1037 25 \
1286 120750 1728098 12534074 9660
prove D90 11653767 9eb3daa4e3d1c1614bccc4c6d136c4166960f936f17c437cc4d11a5786b2df06 \
'https://rawdb.dnglab.org/api/download/Nikon/D90/raw_modes/NIKON%20D90_ISO_250_12bits_Lossy%20%28type%202%29.NEF' \
75a83a841b6dabc831d5b81263e3f0803f90ad03ad3636d91da269f39b41e56d 648c5bdf72874b88 0 23 \
1012 126354 1833152 9820615 9216
