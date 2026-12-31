#!/bin/bash
# Fetches LibRaw 0.22.3 source (LGPL) into a temp dir and builds two static libraries:
#   lib/st/libraw.a   no OpenMP
#   lib/omp/libraw.a  OpenMP enabled (-fopenmp -DLIBRAW_FORCE_OPENMP; on MinGW, -fopenmp alone
#                     does NOT enable LibRaw's OpenMP paths, see libraw/libraw_types.h)
# LibRaw source is not stored in this repository.
set -e
export PATH=/mingw64/bin:$PATH
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$TEMP/lamaraw-libraw-src"
if [ ! -d "$SRC/LibRaw" ]; then
  mkdir -p "$SRC"
  git clone --depth 1 --branch 0.22.3 https://github.com/LibRaw/LibRaw.git "$SRC/LibRaw"
fi
cd "$SRC/LibRaw"
for v in st omp; do
  rm -rf "$HERE/lib/$v"; mkdir -p "$HERE/lib/$v/object" "$HERE/lib/$v/include"
  flags="-O3 -march=x86-64-v3 -w -I. -DUSE_ZLIB -DUSE_JPEG -DLIBRAW_NOTHREADS"
  [ $v = omp ] && flags="$flags -fopenmp -DLIBRAW_FORCE_OPENMP"
  # Compile in parallel; set JOBS to override (default 16).
  # *_ph.cpp files are placeholder sources that define duplicate symbols.
  export BUILD_FLAGS="$flags" BUILD_OBJ="$HERE/lib/$v/object"
  set -o pipefail
  for f in src/*.cpp src/*/*.cpp; do
    case "$f" in *_ph.cpp) continue ;; esac
    printf '%s\0' "$f"
  done | xargs -0 -r -n 1 -P "${JOBS:-16}" bash -c '
    f="$1"
    o="$BUILD_OBJ/$(echo "$f" | tr / _)"
    g++ -c $BUILD_FLAGS -o "${o%.cpp}.o" "$f"
  ' _
  set +o pipefail
  ar crs "$HERE/lib/$v/libraw.a" "$HERE/lib/$v/object/"*.o
  cp -r libraw "$HERE/lib/$v/include/"
  echo "$v: $(ls "$HERE/lib/$v/object" | wc -l) objects, OpenMP refs: $(nm "$HERE/lib/$v/libraw.a" | grep -c 'GOMP_parallel')"
done
