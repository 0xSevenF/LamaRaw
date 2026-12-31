#!/bin/bash
# Fetches RawSpeed (darktable-org/rawspeed, LGPL-2.1) into a temp dir, builds it as a
# static library (Release, OpenMP, -march=native) and builds the baseline tool.
# RawSpeed source is not stored in this repository.
# Needs MSYS2 mingw64: gcc, cmake, ninja, and pacman packages
#   mingw-w64-x86_64-pugixml mingw-w64-x86_64-zlib mingw-w64-x86_64-libjpeg-turbo
set -e
export PATH=/mingw64/bin:$PATH
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="${RAWSPEED_SRC:-$(cygpath -u "$LOCALAPPDATA")/Temp/lamaraw-setup/src/rawspeed}"
REV="${RAWSPEED_REV:-f04002f5e698dd81e994959dfb88806e345901b3}"
if [ ! -d "$SRC/.git" ]; then
  mkdir -p "$(dirname "$SRC")"
  git clone https://github.com/darktable-org/rawspeed.git "$SRC"
fi
git -C "$SRC" checkout -q "$REV"
B="$SRC/build-mingw64"
cmake -S "$SRC" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release -DWITH_OPENMP=ON \
  -DBUILD_TESTING=OFF -DBUILD_BENCHMARKING=OFF -DBUILD_TOOLS=OFF -DBUILD_FUZZERS=OFF \
  -DUSE_XMLLINT=OFF -DRAWSPEED_ENABLE_WERROR=OFF -DRAWSPEED_ENABLE_DEBUG_INFO=OFF \
  -DCMAKE_CXX_FLAGS_RELEASE="-O3 -march=native -DNDEBUG" > /dev/null
cmake --build "$B" --target rawspeed
mkdir -p "$HERE/bin"
SHORT=$(git -C "$SRC" rev-parse --short HEAD)
g++ -O3 -march=native -std=c++20 -fopenmp -DRAWSPEED_VERSION_STR=\"develop-$SHORT\" \
  -I "$SRC/src/librawspeed" -I "$SRC/src/external" -I "$B" -I "$B/src" -I "$B/src/librawspeed" \
  -o "$HERE/bin/rawspeed_baseline.exe" "$HERE/rawspeed_baseline.cpp" "$B/librawspeed.a" \
  $(ls "$B"/src/librawspeed/common/librawspeed_get_number_of_processor_cores.a 2>/dev/null) \
  -lpugixml -ljpeg -lz -static-libgcc -static-libstdc++
# cameras.xml is RawSpeed data (CC-BY-SA 3.0); copied next to the tool, not committed.
cp "$SRC/data/cameras.xml" "$HERE/bin/cameras.xml"
for d in libgomp-1.dll libpugixml.dll libjpeg-8.dll zlib1.dll libwinpthread-1.dll libgcc_s_seh-1.dll libstdc++-6.dll; do
  [ -f /mingw64/bin/$d ] && cp /mingw64/bin/$d "$HERE/bin/"
done
echo "built $HERE/bin/rawspeed_baseline.exe (RawSpeed $SHORT)"
