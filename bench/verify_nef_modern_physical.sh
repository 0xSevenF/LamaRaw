#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# Scoped physical native-stage proof against fresh independent scalar and
# prior immutable SHA-pinned actual live LibRaw reference digests.
# No RAW/pixel artifacts, no retry, no rendering or performance claim.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/lamaraw-nef-modern.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
g++ -std=c++17 -O2 bench/nef_native_file_fnv.cpp -o "$work/fnv"
g++ -std=c++17 -O2 -Iinclude bench/nef_native_abi_compare.cpp -Lbuild -llamaraw -Wl,-rpath,"$root/build" -pthread -o "$work/abi"
g++ -std=c++17 -O2 -Iinclude bench/nef_native_lossy14_malformed.cpp -Lbuild -llamaraw -Wl,-rpath,"$root/build" -pthread -o "$work/malformed"
g++ -std=c++17 -O2 bench/nef_scalar_native_oracle_v3.cpp -o "$work/scalar"
"$work/scalar" --self-test
printf 'candidate=%s tree=%s\n' "$(git rev-parse HEAD)" "$(git rev-parse HEAD^{tree})"

prove() {
    local model=$1 w=$2 h=$3 size=$4 input_sha=$5 url=$6 native_sha=$7 fnv=$8 dither_sha=$9
    shift 9
    local dither_fnv=$1 kind=$2 guards=$3 mo=$4 ml=$5 ro=$6 rl=$7 co=$8 minor=$9
    local bytes=$((w*h*2))
    local input="$work/$model.nef" prefix="$work/$model.scalar" dump="$work/$model.actual.u16le"
    if curl --fail --silent --show-error --location --max-redirs 3 --retry 0 --max-time 120 --max-filesize "$size" --output "$input" "$url"; then
        sleep 45
    else
        sleep 45
        echo "Physical input unavailable: $model"; return 1
    fi
    test "$(stat -c %s "$input")" = "$size"
    printf '%s  %s\n' "$input_sha" "$input" | sha256sum -c -
    perl bench/nef_interp12_bounds_probe.pl "$input" "$mo" "$ml" "$ro" "$rl" "$co" "$w" "$h" "$h" le 17 0 "$minor"
    "$work/scalar" "$input" "$ro" "$rl" "$co" 624 "$w" "$h" 12 le "$prefix" strict dither | tee "$work/$model.scalar.log"
    if [ "$kind" = coded10 ]; then grep -q 'domain=1024 ' "$work/$model.scalar.log"; else grep -q 'domain=4096 ' "$work/$model.scalar.log"; fi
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
            printf '%s %s budget=%s exact SHA=%s FNV=%s\n' "$model" "$mode" "$budget" "$native_sha" "$fnv"
        done
    done
    # Default comparison contract checks nominal file bits=12, not D6's coded domain.
    "$work/abi" "$input" "$prefix.direct.u16le" "$w" "$h" | tee "$work/$model.abi.log"
    test "$(grep -c ' exact$' "$work/$model.abi.log")" = 14
    "$work/malformed" "$input" "$w" "$h" 12 0 "$kind" | tee "$work/$model.guards.log"
    test "$(grep -c 'guard=exact' "$work/$model.guards.log")" = "$guards"
    rm -f "$input" "$prefix".* "$dump"
    printf 'VERIFIED %s input=%s native_sha256=%s native_fnv64=%s nominal=12 declaration=%s ABI=14 CLI=4 guards=%s separate_recorded_dither=%s\n' "$model" "$input_sha" "$native_sha" "$fnv" "$kind" "$guards" "$dither_fnv"
}
prove D4S 4936 3288 13168845 3120d2b3680ec2b9cd017553dd32be2081e62ca220b6e2e7e8988016662042d4 \
'https://rawdb.dnglab.org/api/download/Nikon/D4S/raw_modes/NIKON%20D4S_ISO_280_12bits_Lossy%20%28type%202%29.NEF' \
e8f99f14820508b3df7a1246023a1032150e5b6bd0d8ca0aea59f416ac223c53 f6f0d89a55a62e6a faccfa997e5fda30d33a4cbd2a6183797807fd0c8a8c25a4b459907b4c93d525 \
10a806bb97a70f42 modern-generic 24 13448 151294 1924608 11244237 31540 20
prove D6 5584 3728 14562481 3a098e704d0e1af97efc37541b43a37e5b3457d2f4e7828c0d8d9af37332f233 \
'https://rawdb.dnglab.org/api/download/Nikon/D6/raw_modes/NIKON%20D6_ISO_100_12bits_Lossy%20%28type%202%29.NEF' \
1fc2203cafc67a05a4802969ecce030f38bed8bce2b58d2650a5a39823ea5e57 272425c271bb0d76 8b6f03bb3547a30b00499d73173823756d9255b31e8eca3beecfaf0c45a68f1b \
e6e47c947ecea1be coded10 26 34152 112494 1029120 13533361 90108 40
prove D500 5600 3728 16691242 33c96a2ba7167f780928767c0545719737d601883e5f98e5edba4f71bdc99d83 \
'https://rawdb.dnglab.org/api/download/Nikon/D500/raw_modes/NIKON%20D500_Large_ISO_100_12bits_Lossy%20%28type%202%29.NEF' \
428ed99d3ef986af205e611b1a7d7229da95baeb0fc06fc941dc479e0ea45e3b 9482f4ef7856ad4e 78845b55d8f589092098914a259e390924bdf0269ae3db233e1641ae7daa4804 \
ecca837a63703f0d modern-generic 24 13428 185638 2620416 14070826 34696 20
