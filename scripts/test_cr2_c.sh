#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Synthetic CR2 test fixtures and standalone C ABI check, with an existing library.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
mkdir -p build
CC=${CC:-clang}
"$CC" -std=c11 -O2 tests/c/gen_cr2.c -o build/gen_cr2
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_cr2.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_cr2
./build/gen_cr2 build/cr2-equal.cr2 64 16 2 2 1 14
./build/gen_cr2 build/cr2-unequal.cr2 64 16 2 3 2 14
./build/gen_cr2 build/cr2-unsliced.cr2 60 20 4 1 3 14
for mode in equal unequal unsliced; do
  ./build/test_cr2 "build/cr2-$mode.cr2" "build/cr2-$mode.cr2.expected"
done
# Independent restart fixtures exercise sequence wrap, two distinct Huffman
# tables, equal/unequal/unsliced CR2 layouts and equivalent DNG stream order.
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_restart_synth.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_restart_synth
./build/gen_cr2 build/cr2-rst-equal.cr2 64 20 2 2 17 14 1
./build/gen_cr2 build/cr2-rst-unequal.cr2 64 20 2 3 18 14 2
./build/gen_cr2 build/cr2-rst-unsliced.cr2 60 20 4 1 19 14 1
for mode in equal unequal unsliced; do
  ./build/test_restart_synth "build/cr2-rst-$mode.cr2" "build/cr2-rst-$mode.cr2.expected"
  ./build/test_cr2 "build/cr2-rst-$mode.cr2" "build/cr2-rst-$mode.cr2.expected"
done
# Large generated nonrestart scans cross bounded entropy windows. A phase
# that cannot be proven may fall back, but the entire result must be exact.
./build/gen_cr2 build/cr2-bounded-same.cr2 1600 1200 2 2 23 14
./build/gen_cr2 build/cr2-bounded-distinct.cr2 1600 1200 2 3 24 14 0 1
for mode in same distinct; do
  ./build/test_cr2 "build/cr2-bounded-$mode.cr2" "build/cr2-bounded-$mode.cr2.expected"
done
CXX=${CXX:-clang++}
"$CC" -std=c11 -Wall -Wextra -I include -c src/cabi/support/lamaraw_util.c -o build/lamaraw_util.o
"$CXX" -std=c++17 -pthread -Wall -Wextra -I include tests/c/test_cr2_threads.cpp build/lamaraw_util.o \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_cr2_threads
./build/test_cr2_threads build/cr2-equal.cr2 build/cr2-unequal.cr2
"$CXX" -std=c++17 -pthread -Wall -Wextra -I include tests/c/test_cr2_indexed.cpp \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_cr2_indexed
./build/test_cr2_indexed
"$CXX" -std=c++17 -pthread -Wall -Wextra -I include tests/c/test_cr2_reduced.cpp \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_cr2_reduced
./build/test_cr2_reduced
# Cross-format interleaving with independent contexts and shared immutable input.
"$CXX" -std=c++17 -pthread -Wall -Wextra -I include tests/c/test_mixed_context_threads.cpp \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_mixed_context_threads
./build/test_mixed_context_threads
# Canon EOS-1D/1Ds legacy thumbnail TIFF RAW: full-size synthetic mosaics,
# matching independent expected samples, both classic-TIFF byte orders.
"$CC" -std=c11 -O2 -Wall -Wextra tests/c/gen_canon_tif.c -o build/gen_canon_tif
"$CC" -std=c11 -O2 -Wall -Wextra -I include tests/c/test_canon_tif.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_canon_tif
./build/gen_canon_tif build/canon-1d-synth.tif 0 0
./build/test_canon_tif build/canon-1d-synth.tif 2496 1662
./build/gen_canon_tif build/canon-1ds-synth.tif 1 1
./build/test_canon_tif build/canon-1ds-synth.tif 4082 2718
