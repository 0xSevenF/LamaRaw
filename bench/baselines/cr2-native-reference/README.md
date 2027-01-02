# Independent CR2 native reference probes (reduced and dual-pixel)

These are standalone consumers of public upstream API/entropy decoder,
not a LamaRaw implementation or a claim of a passing LamaRaw test. No
raw image or decoded pixel dump is checked in. Use exact CC0 SHA-pinned
inputs in the corpus manifest.

References:
* LibRaw 0.22.3 cf02d66eb5c19d4e46df7aee0582e47a4918509a.
* LibRaw 0.23.0-Snapshot202611 42f89c165763272a5482a254c446337f8048e0df.
  Both built release -O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB (GCC 14.2).
  Compile the C++17 probe separately against each build:
  `g++ -O2 -std=c++17 -I "$libraw" libraw_native_probe.cpp "$libraw/lib/libraw.a" -lz -pthread -lm -o native_ref`.
* Rawler 0.9.0 upstream exact commit 1da3b50034e37aa57b6d15a16d9567ae15234d50,
  Cargo.lock SHA-256 4d989e3d2d708a1acf62850d5cc6d03363499829a52817c0eac4e109b6d67249.
  Copy the two Rust consumers as rawler/examples/cr2_native_strip_probe.rs
  and rawler/examples/cr2_native_mosaic_probe.rs; build with
  `cargo build -p rawler --release --locked --example cr2_native_strip_probe --example cr2_native_mosaic_probe`
  (official Rust/Cargo 1.98.0 on Linux x64). The low-level public
  LjpegDecompressor is called directly on the selected strip, before
  any CR2 RGB conversion, chroma interpolation or rendering. The probe
  reassembles the explicit container slice geometry and serializes a
  new independently specified packed native layout.

Compile the container inspector with `g++ -O2 -std=c++17 container_probe.cpp -o container_probe`.
It reads only the TIFF/CR2 structure and JPEG SOF/SOS, no identifying
EXIF data. Validate exact input size and SHA first, then inspect the
IFD strip and slice geometry.

For the exact EOS 50D mRAW file:
```sh
./native_ref "$mraw" 420 0 mraw-libraw-default.u16le
./native_ref "$mraw" 420-full 0 mraw-libraw-full.u16le
./cr2_native_strip_probe "$mraw" 3838268 9286082 3344 2178 mraw-rawler-full.u16le 418 418 418 418 418 418 418 418
cmp mraw-libraw-full.u16le mraw-rawler-full.u16le
perl -e 'use strict; use warnings; binmode STDIN;binmode STDOUT;my $rows=0;while(my $n=read(STDIN,my $b,20064)){die "bad row" unless $n==20064;print substr($b,0,19632);$rows++;}die "bad height" unless $rows==1089;' <mraw-rawler-full.u16le >mraw-rawler-default-width.u16le
cmp mraw-libraw-default.u16le mraw-rawler-default-width.u16le
```

LibRaw NO_INTERPOLATE returns color4 storage for this mode, but the
probe extracts only 2x2 luma and original sampled signed chroma
(restores +8192 to coded unsigned chroma); no RGB output.
The 420-full diagnostic is explicitly restricted to this fixture
geometry/margins and sets the public width/iwidth to raw_width before
unpack. It does not modify or patch upstream reference source. This
explicit nondefault diagnostic is needed because normal LibRaw has
a width normalization 3344->3272 for 15-bit Canon reduced RAW.
Neither result establishes the manifest's rendered color4 hashes.

For the exact EOS 5D IV Dual Pixel CR2 file:
```sh
./native_ref "$dp" mosaic 0 dp-libraw-primary.u16le
./native_ref "$dp" mosaic 1 dp-libraw-secondary.u16le
./cr2_native_mosaic_probe "$dp" 2899056 30199466 6880 4544 dp-rawler-primary.u16le 3440 3440
./cr2_native_mosaic_probe "$dp" 33098522 28841907 6880 4544 dp-rawler-secondary.u16le 3440 3440
cmp dp-libraw-primary.u16le dp-rawler-primary.u16le
cmp dp-libraw-secondary.u16le dp-rawler-secondary.u16le
```

The LibRaw probe checks raw_count and explicit shot_select before
unpack, raw mosaic storage and exact row pitch. Rawler receives the
independent IFD strip offsets and validated slice widths, no fallback.
All output is packed u16 little-endian, row-major; compare complete
byte arrays, SHA-256 and FNV-1a. Do not infer any physical
left/right pixel reconstruction or camera calibration from secondary
mosaic equality.

## Additional physical reduced modes

For the exact EOS 7D Mark II sRAW file (4:2:2):
```sh
./native_ref "$sraw7d2" 422 0 7d2-sraw-libraw.u16le
./cr2_native_strip_probe "$sraw7d2" 1684816 8173046 2736 1824 7d2-sraw-rawler.u16le 684 684 684 684
cmp 7d2-sraw-libraw.u16le 7d2-sraw-rawler.u16le
```

For the exact EOS 7D Mark II mRAW file (4:2:0), source SOF
2736x4104 and independently recorded raw raster 4104x2736:
```sh
./native_ref "$mraw7d2" 420 0 7d2-mraw-libraw.u16le
./cr2_native_strip_probe "$mraw7d2" 1684128 13089879 4104 2736 7d2-mraw-rawler.u16le 684 684 684 684 684 684
cmp 7d2-mraw-libraw.u16le 7d2-mraw-rawler.u16le
```

For the exact EOS 5D Mark II mRAW file (4:2:0):
```sh
./native_ref "$mraw5d2" 420 0 5d2-mraw-libraw-default.u16le
./native_ref "$mraw5d2" 420-full 0 5d2-mraw-libraw-full.u16le
./cr2_native_strip_probe "$mraw5d2" 2957572 12487543 3872 2574 5d2-mraw-rawler-full.u16le 352 352 352 352 352 352 352 352 352 352 352
cmp 5d2-mraw-libraw-full.u16le 5d2-mraw-rawler-full.u16le
perl -e 'use strict;use warnings;binmode STDIN;binmode STDOUT;my $rows=0;while(my $n=read(STDIN,my $b,23232)){die "bad row" unless $n==23232;print substr($b,0,23196);$rows++;}die "bad height" unless $rows==1287;' <5d2-mraw-rawler-full.u16le >5d2-mraw-rawler-default-width.u16le
cmp 5d2-mraw-libraw-default.u16le 5d2-mraw-rawler-default-width.u16le
```

The updated diagnostic full-width LibRaw probe permits only the
two observed margin-zero geometry cases 3344x2178/3272x2178
and 3872x2574/3866x2574 for 420-full; no general forced geometry.
