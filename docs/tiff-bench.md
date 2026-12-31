# TIFF / BigTIFF decoder

Regular (non-RAW) TIFF and BigTIFF decoding lives in the `lamaraw-tiff` package. It reuses the shared IFD parser in `src/decoder/tiff.blood`, which accepts classic TIFF (magic 42) and BigTIFF (magic 43) in both byte orders.

Output is the concatenation of libtiff `TIFFReadEncodedStrip` / `TIFFReadEncodedTile` payloads: decompressed, predictor undone, native little-endian samples. Edge tiles keep their padding.

## Supported matrix

| Axis | Supported |
| --- | --- |
| Container | Classic TIFF, BigTIFF |
| Byte order | II little-endian, MM big-endian |
| Organization | Strips and tiles; chunky and planar |
| Samples | 1 / 8 / 16 / 32-bit integer; 16 / 32-bit IEEE float |
| Compression | None (1), LZW (5), Adobe Deflate (8), Deflate (32946), PackBits (32773) |
| Predictor | 1 (none), 2 (horizontal), 3 (floating-point) |
| Fill order | 1 and 2 |

The decoder memory-maps the input, allocates one output buffer, and parallelizes independent strips and tiles. Uncompressed native strips that sit contiguously in the file are copied in one pass from the mapped bytes into that output buffer.

LZW keeps a 64-bit MSB accumulator and emits several codes per refill. Each dictionary entry stores the output offset of its prefix, the suffix byte, the first byte, and the length. Emission copies the prefix from bytes already written, then appends the suffix. Short prefixes are unrolled; longer ones use 8-byte loads.

## Correctness

Truth is libtiff 4.5.1 decoded strip/tile bytes. The corpus is generated in-process from synthetic gradients, noise, bilevel patterns, and odd sizes; no photographs are downloaded.

```
./lamaraw-dev gen-tiff-corpus --out /tmp/lamaraw-tiff-corpus --large
blood test --release
```

Status on this VM: **89 / 89 corpus files bit-exact**, including 100 MP 8-bit and 64 MP 16-bit images, both byte orders, BigTIFF, tiles, planar, LZW, Deflate, PackBits, and predictors 2 and 3. Truncated and corrupted files return `DecodeError` and do not crash.

## Benchmarks

Machine: 4 vCPU Linux server CPU (KVM), Linux x86-64, warm page cache. Single-thread runs are pinned with `taskset -c 0`. libtiff writes a full concatenated output buffer, matching LamaRaw. Times are median milliseconds of 7 runs. Peak RSS is the process high-water mark.

| File | libtiff ST | LamaRaw ST | LamaRaw MT (4) | libtiff RSS | LamaRaw RSS |
| --- | ---: | ---: | ---: | ---: | ---: |
| 10000×10000 8-bit, uncompressed (100 MP) | 71.1 ms | 66.9 ms | 63.9 ms | 195 MB | 193 MB |
| 10000×10000 8-bit, LZW (100 MP) | 139.2 ms | 135.1 ms | 38.2 ms | 117 MB | 115 MB |
| 8000×8000 16-bit, uncompressed (64 MP) | 88.4 ms | 81.4 ms | 79.3 ms | 248 MB | 246 MB |
| 8000×8000 16-bit, Deflate + predictor 2 (64 MP) | 331.6 ms | 128.3 ms | 35.6 ms | 127 MB | 125 MB |

The 100 MP uncompressed file is 100,001,520 bytes and the decoded output is 100,000,000 bytes. LamaRaw peak RSS is 197,588 KB, which is the mapped input plus the one output buffer. There is no second full-size image buffer.

Single-thread LZW is ahead of libtiff on the 100 MP file (135.1 ms vs 139.2 ms). Multi-thread LZW is about **3.6×** faster than libtiff. Single-thread Deflate+predictor is about **2.6×** faster than libtiff after the 16-bit horizontal predictor was rewritten as a running accumulation.

### Deflate inflate profile

The same 250 Deflate strips from the 64 MP 16-bit file were inflated in isolation, without predictor undo:

| Inflater | Time for all strips |
| --- | ---: |
| zlib `uncompress` | 81.0 ms |
| libdeflate zlib decompress | 117.2 ms |
| LamaRaw full decode, including predictor (ST) | 125.4 ms |

LamaRaw uses the Blood `std.compress.deflate` inflater with a reusable scratch table, then undoes the predictor in place. The remaining gap versus raw zlib is the predictor pass plus strip setup, not a second full-image copy.

Reproduce:

```
cc -O2 -o /tmp/tiff_libtiff_bench tools/tiff_libtiff_bench.c -ltiff
blood build lamaraw_tiff_cli.main --release -o /tmp/lamaraw-tiff
taskset -c 0 /tmp/tiff_libtiff_bench --runs 7 /tmp/lamaraw-tiff-corpus/images/large_u8_lzw.tif
BLOOD_THREADS=1 taskset -c 0 /tmp/lamaraw-tiff bench --runs 7 /tmp/lamaraw-tiff-corpus/images/large_u8_lzw.tif
/tmp/lamaraw-tiff bench --runs 7 /tmp/lamaraw-tiff-corpus/images/large_u8_lzw.tif
```

## Remaining gaps

- JPEG, JPEG-XL, ZSTD, LZMA, WebP, and CCITT fax compressions
- 2 / 4 / 10 / 12 / 14 / 24 / 64-bit samples, and mixed `BitsPerSample` arrays
- Old-style LZW (bit order reversed)
- Multi-page files: only the first IFD with `ImageWidth` / `ImageLength` is decoded
- Palette images are returned as raw indices, not expanded RGB
