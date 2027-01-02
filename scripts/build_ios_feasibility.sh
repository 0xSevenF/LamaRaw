#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Experimental iOS build/link probe only. No releases or runtime claims.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
    echo 'iOS feasibility requires a macOS arm64 host with Xcode.' >&2
    exit 1
fi
case ${1:-} in
    ios-arm64)     target=ios-arm64; sdk=iphoneos; triple=arm64-apple-ios17.4; platform=2; platform_name=IOS ;;
    ios-sim-arm64) target=ios-sim-arm64; sdk=iphonesimulator; triple=arm64-apple-ios17.4-simulator; platform=7; platform_name=IOSSIMULATOR ;;
    *) echo "usage: $0 ios-arm64|ios-sim-arm64" >&2; exit 2 ;;
esac
command -v blood >/dev/null
version=$(blood --version)
printf '%s\n' "$version"
[ "$(printf '%s\n' "$version" | awk '{print $2}')" = 0.0.28 ] || {
    echo 'expected pinned Blood 0.0.28' >&2; exit 1;
}
xcodebuild -version
sdk_root=$(xcrun --sdk "$sdk" --show-sdk-path)
[ -d "$sdk_root" ] || { echo "missing $sdk SDK" >&2; exit 1; }
printf 'SDK %s %s\n' "$sdk" "$(xcrun --sdk "$sdk" --show-sdk-version)"
case "$sdk" in
    iphoneos) BLOOD_IOS_SDK=$sdk_root; export BLOOD_IOS_SDK ;;
    iphonesimulator) BLOOD_IOS_SIMULATOR_SDK=$sdk_root; export BLOOD_IOS_SIMULATOR_SDK ;;
esac
export BLOOD_CPU=generic
mkdir -p build
out=$(mktemp -d "build/ios-feasibility-${target}.XXXXXX")
archive="$out/liblamaraw.a"
generated="$out/lamaraw_gen.h"
consumer="$out/test_abi"
printf 'source %s, target %s, output %s\n' "$(git rev-parse HEAD)" "$triple" "$out"
blood build lamaraw-cabi --target "$target" --emit staticlib --release --opt 3 \
    --emit-header "$generated" -o "$archive"
[ -s "$archive" ] && [ -s "$generated" ]
sh scripts/filter_generated_header.sh "$generated"

# arm64 alone cannot distinguish macOS, iOS device and iOS simulator.
# Reject a wrong-platform load command; require LC_BUILD_VERSION for this
# modern deployment target even when inspecting a multi-member archive.
check_platform() {
    object=$1
    [ "$(xcrun lipo -archs "$object")" = arm64 ] || {
        echo "not a thin arm64 binary: $object" >&2; exit 1;
    }
    xcrun otool -l "$object" > "$object.load_commands.txt"
    awk -v expected="$platform" -v name="$platform_name" '
        $1 == "cmd" && $2 == "LC_BUILD_VERSION" { build++; active=1; next }
        $1 == "cmd" {
            active=0
            if ($2 ~ /^LC_VERSION_MIN_/) bad=1
        }
        active && $1 == "platform" {
            seen++
            value=toupper($2)
            if (value != expected && value != name) bad=1
            active=0
        }
        END { if (!seen || build != seen || bad) exit 1 }
    ' "$object.load_commands.txt" || {
        echo "unexpected or missing Apple platform metadata: $object" >&2; exit 1;
    }
    printf 'Apple arm64 platform verified: %s (%s)\n' "$object" "$platform_name"
}
check_platform "$archive"
sh scripts/check_abi.sh "$archive"

# Compile the generated header separately (avoids double declarations with
# the stable public header). Link the real C ABI test under its OWN SDK and
# triple. No host/Mac Catalyst fallback, no permissive linker workarounds.
printf '#include "lamaraw_gen.h"\n' | xcrun --sdk "$sdk" clang \
    -target "$triple" -isysroot "$sdk_root" -std=c11 -I "$out" -x c -fsyntax-only -
xcrun --sdk "$sdk" clang -target "$triple" -isysroot "$sdk_root" \
    -std=c11 -Wall -Wextra -I include tests/c/test_abi.c \
    src/cabi/support/lamaraw_util.c "$archive" -Wl,-fatal_warnings -o "$consumer"
[ -s "$consumer" ]
check_platform "$consumer"
shasum -a 256 "$archive" "$generated" "$consumer"
printf 'PASS: %s static archive and synthetic ABI consumer linked; target execution NOT RUN.\n' "$target"
