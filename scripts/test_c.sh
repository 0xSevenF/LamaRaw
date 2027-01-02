#!/bin/sh
# SPDX-License-Identifier: LGPL-2.1-or-later
# Build and run C ABI tests against synthetic DNGs. No camera samples.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
mkdir -p tests/synthetic/out
CC=${CC:-clang}
"$CC" -std=c11 -O2 -o build_gen_uncomp16 tests/c/gen_uncomp16.c
mkdir -p build
mv build_gen_uncomp16 build/gen_uncomp16
./build/gen_uncomp16 tests/synthetic/out/uncomp16.dng
scripts/build_lib.sh
CC=${CC:-clang}
"$CC" -std=c11 -Wall -Wextra -I include -I build \
  tests/c/test_abi.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" \
  -o build/test_abi
"$CC" -std=c11 -Wall -Wextra -I include -I build \
  examples/c/decode.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" \
  -o build/lamaraw_decode_example
./build/test_abi
./build/lamaraw_decode_example tests/synthetic/out/uncomp16.dng
sh scripts/test_cr2_c.sh
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_arw_synth.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_arw_synth
./build/test_arw_synth
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_raf_synth.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_raf_synth
./build/test_raf_synth
"$CC" -std=c11 -O2 -Wall -Wextra tests/c/test_raf_stripe_native.c src/decoder/native/raf_stripe.c -o build/test_raf_stripe_native
./build/test_raf_stripe_native
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_nef_synth.c src/cabi/support/lamaraw_util.c \
  -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_nef_synth
./build/test_nef_synth
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_rw2_synth.c src/cabi/support/lamaraw_util.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_rw2_synth
./build/test_rw2_synth
"$CC" -std=c11 -O2 -Wall -Wextra -DRW2_NATIVE_ONLY tests/c/test_rw2_synth.c src/decoder/native/rw2_delta.c -o build/test_rw2_native
./build/test_rw2_native
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_rw2_extended.c src/cabi/support/lamaraw_util.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_rw2_extended
./build/test_rw2_extended
"$CC" -std=c11 -O2 -Wall -Wextra -DRW2_NATIVE_ONLY tests/c/test_rw2_extended.c src/decoder/native/rw2_extended.c -o build/test_rw2_extended_native
./build/test_rw2_extended_native
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_orf_synth.c src/cabi/support/lamaraw_util.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_orf_synth
./build/test_orf_synth
"$CC" -std=c11 -O2 -Wall -Wextra -DORF_NATIVE_ONLY tests/c/test_orf_synth.c src/decoder/native/orf_adaptive.c -o build/test_orf_native
./build/test_orf_native
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_pef_synth.c src/cabi/support/lamaraw_util.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_pef_synth
./build/test_pef_synth
"$CC" -std=c11 -O2 -Wall -Wextra -DPEF_NATIVE_ONLY tests/c/test_pef_synth.c src/decoder/native/pef_huffman.c -o build/test_pef_native
./build/test_pef_native
"$CC" -std=c11 -O2 -Wall -Wextra tests/c/test_lj92_rect_native.c src/decoder/native/lj92_rect.c -o build/test_lj92_rect_native
./build/test_lj92_rect_native
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_cr3_tracks.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_cr3_tracks
./build/test_cr3_tracks
"$CC" -std=c11 -Wall -Wextra -I include tests/c/test_pro70.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_pro70
./build/test_pro70
"$CC" -std=c11 -O2 -Wall -Wextra -I include tests/c/test_dng_float.c -L build -llamaraw -Wl,-rpath,"$ROOT/build" -o build/test_dng_float
./build/test_dng_float
echo "test_c.sh: ok"
