#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# One physical Z6 native-stage proof against fresh independent scalar
# and previously verified, SHA-pinned live LibRaw reference digests.
# Temporary raw/raster files only, no artifacts, upload, retry or rendering.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/lamaraw-nef-z6.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
g++ -std=c++17 -O2 bench/nef_native_file_fnv.cpp -o "$work/fnv"
g++ -std=c++17 -O2 -Iinclude bench/nef_native_abi_compare.cpp -Lbuild -llamaraw -Wl,-rpath,"$root/build" -pthread -o "$work/abi"
g++ -std=c++17 -O2 -Iinclude bench/nef_native_lossy14_malformed.cpp -Lbuild -llamaraw -Wl,-rpath,"$root/build" -pthread -o "$work/malformed"
g++ -std=c++17 -O2 bench/nef_scalar_native_oracle_v3.cpp -o "$work/scalar"
"$work/scalar" --self-test
printf 'candidate=%s tree=%s\n' "$(git rev-parse HEAD)" "$(git rev-parse HEAD^{tree})"
input="$work/z6.nef"; prefix="$work/z6.scalar"; dump="$work/z6.actual.u16le"
input_sha=3cbd9acf9e9bfd7d0c62c46436109556a101f7535c5fd25f86dad6ea61bf3886
native_sha=21a8b49581eca7f29f81f88ba229087b2863456dae2a5775e07077eeaa104630
fnv=a63b22e83bb7c82f
dither_sha=466f256b46231f4806243d48b74f93de89045920ae364e5164011e44990f2e2a
dither_fnv=c543f5193463a9c6
size=21153854
w=6064; h=4040; bytes=$((w*h*2))
if curl --fail --silent --show-error --location --max-redirs 3 --retry 0 --max-time 120 --max-filesize "$size" --output "$input" 'https://rawdb.dnglab.org/api/download/Nikon/Z%206/raw_modes/NIKON%20Z%206_Large_ISO_100_12bits_Lossy%20%28type%202%29.NEF'; then
    sleep 45
else
    sleep 45
    echo 'Physical Z6 input unavailable'; exit 1
fi
test "$(stat -c %s "$input")" = "$size"
printf '%s  %s\n' "$input_sha" "$input" | sha256sum -c -
perl bench/nef_interp12_bounds_probe.pl "$input" 13680 199834 4586496 16567358 72204 6064 4040 4040 le 17 0 40 16932
"$work/scalar" "$input" 4586496 16567358 72204 624 "$w" "$h" 12 le "$prefix" strict dither | tee "$work/z6.scalar.log"
grep -q 'domain=1024 ' "$work/z6.scalar.log"
test "$(stat -c %s "$prefix.direct.u16le")" = "$bytes"
printf '%s  %s\n' "$native_sha" "$prefix.direct.u16le" | sha256sum -c -
test "$("$work/fnv" "$prefix.direct.u16le" "$bytes")" = "$fnv"
printf '%s  %s\n' "$dither_sha" "$prefix.dither.u16le" | sha256sum -c -
test "$("$work/fnv" "$prefix.dither.u16le" "$bytes")" = "$dither_fnv"
for mode in bench bench-mapped; do
    for budget in 0 268435456; do
        ./lamaraw "$mode" --runs 1 --max-memory "$budget" --dump "$dump" "$input"
        cmp "$prefix.direct.u16le" "$dump"
        printf '%s  %s\n' "$native_sha" "$dump" | sha256sum -c -
        test "$("$work/fnv" "$dump" "$bytes")" = "$fnv"
        rm "$dump"
        printf 'Z6 %s budget=%s exact SHA=%s FNV=%s\n' "$mode" "$budget" "$native_sha" "$fnv"
    done
done
"$work/abi" "$input" "$prefix.direct.u16le" "$w" "$h" | tee "$work/z6.abi.log"
test "$(grep -c ' exact$' "$work/z6.abi.log")" = 14
"$work/malformed" "$input" "$w" "$h" 12 0 settings10 | tee "$work/z6.guards.log"
test "$(grep -c 'guard=exact' "$work/z6.guards.log")" = 33
printf 'VERIFIED Z6 input=%s native_sha256=%s native_fnv64=%s nominal=12 coded-domain=1024 declaration=settings10 ABI=14 CLI=4 guards=33 separate_recorded_dither=%s\n' "$input_sha" "$native_sha" "$fnv" "$dither_fnv"
