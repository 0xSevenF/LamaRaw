# Native Canon CIFF / CRW (reference-verified subset)

The native HEAPCCDR CIFF parser and direct CRW differential entropy path are
ported in part from LibRaw 0.22.3 (LGPL-2.1/CDDL; dcraw by Dave Coffin). The
decoder uses bounded nested-record traversal, separately validated Huffman
tables, strict FF00 byte stuffing, two-column predictors and the optional
packed low-bit plane. Pixels write directly into one output without mutable
global state. A finite decode budget includes bounded entropy tables and
metadata; malformed records and short entropy codes fail.

Four adjacent low-bit samples now share one packed-byte load and two-column
predictor group when the sensor width permits. The width-2672 correction and
the high-bit-only path retain the scalar fallback. Every sample is checked
for predictor bounds before writing. The independent synthetic 8x8 fixture
checks high-only and low-plane pixels, caller padding, malformed input,
finite memory and native CIFF metadata; desktop and local mutation runners
exercise both seeds.

## Reference evidence (2027-01-01)

Seven CC0 public native CRW files were independently size/SHA-256 validated.
Full geometry, cpp=1, sample count and FNV-1a of little-endian u16 data matched
the agreed manifest, live LibRaw 0.22.3 and independent byte/typed C ABI
consumers on Linux x64. The source files used to test match code commit
`f37e81b5bf7710260db12c9f1a6d90b17ff0cf10` byte-for-byte; the earlier
ancestor plus the exact source patch was built under Blood 0.0.28 generic.

| Camera | Geometry | Input SHA-256 | FNV-1a |
| --- | --- | --- | --- |
| EOS 10D | 3152x2068 | `b0730eb3a67cc2281a32e0b2ee104199246928d954a68b7e5b72366514c73d02` | `b8a67781fa37b1df` |
| EOS 300D | 3152x2068 | `9e7f62239fe728046af28d0d4a8a722d35d40146a79794a5bda1775306af4383` | `f0c398e8be7858cc` |
| EOS D30 | 2224x1456 | `4ee482f2b6f9f1a8d370703ea04e9f2abaa49356973a7f56b229af93a78e8a2e` | `1394ca5c1cb8816d` |
| EOS D60 | 3152x2068 | `2b98659ecff170af1dfe44f89b493139e75e995b2979686f6ff0847cfb56b97f` | `63e248973fe41cef` |
| EOS Digital Rebel | 3152x2068 | `d6a3131bfac390fde01b96882ec378211f04570c3252708b58f0d05b33a9fdfc` | `0db1b751a769aa32` |
| PowerShot G1 | 2144x1560 | `f39be5acf14057ce04527fd8d0574e57ec8ed5fed082d7bfaff763075a44ee8a` | `29e5400846b7a54b` |
| PowerShot G6 | 3160x2344 | `244378e1f5660b6cc6cefc93a75ed4928d0b28aa6304ff327b61c748538f4fef` | `a7fabe9530365b64` |

The eighth input, PowerShot G5, SHA
`bb084223d714871b99de4f549eaf00513e30a7080feeead700252c2008060196`,
produced 2672x1968 and FNV `87938c35d6b338c4` matching live LibRaw,
manifest RawSpeed and rawler, and both C ABI outputs. RAWmakase's manifest
hash is `ea5e2d99c6e96c84`. This remains a **disputed** row, not counted as
exact consensus. Only native CIFF containers were tested; CHDK dumps are
not interchangeable with CIFF and remain unsupported.

### Native metadata (partial, independently checked)

CIFF SensorInfo 0x1031 gives inclusive crop and left optical mask; validated
rectangles are converted to x,y,width,height. 0x1810 gives the native rotation.
For 66/82-byte ColorBalance 0x10a9, the recorded black values and the Auto WB
row (ShotInfo WB mode zero) are exposed in RGGB order. Other WB modes and
complementary-color coefficients are not inferred. Absent native black is
reported absent (the scalar ABI returns zero); the exposed white is the coded
precision ceiling, not a camera-specific specular white.

| Camera | Native crop | Left optical mask | TIFF orientation | Native black | Native WB |
| --- | --- | --- | --- | --- | --- |
| EOS 10D | 72,16,3072,2048 | 24,224,17,1633 | 1 | 126,127,126,127 | 1742,832,832,1241 |
| EOS 300D | 72,16,3072,2048 | 24,224,17,1633 | 8 | 124,124,124,125 | 1855,830,833,976 |
| EOS D30 | 56,12,2160,1440 | 8,220,33,1025 | 1 | absent | absent |
| EOS D60 | 72,16,3072,2048 | 24,224,17,1633 | 1 | 126,127,126,126 | 1989,758,756,832 |
| EOS Digital Rebel | 72,16,3072,2048 | 24,224,17,1633 | 1 | 259,259,260,259 | 1966,1209,1234,2048 |
| PowerShot G1 | 24,15,2048,1536 | 2108,15,4,1536 | 1 | absent | absent |
| PowerShot G5 (disputed pixels) | 24,14,2592,1944 | 2640,14,4,1944 | 1 | absent | absent |
| PowerShot G6 | 64,24,3072,2304 | 36,24,4,2304 | 1 | absent | absent |

All eight native metadata rows passed the actual C ABI consumer
`tests/c/test_crw.c` against bounded direct CIFF tag inspection and live
LibRaw native crop, orientation, black and available WB coefficients. The G1
complementary mosaic is deliberately not guessed as RGB CFA. This does not
claim full metadata parity. CRW C ABI output and pixel comparison are
separate from metadata; the disputed G5 remains excluded from exact counts.

The Linux candidate passed 83 of 84 release tests; the only missing test
required an unavailable libtiff development header to generate its corpus.
The exact Windows committed code generated all 25 libtiff fixtures and
passed 84/84 tests, 36 required ABI exports, C and C++ consumer checks
(including 32 concurrent CR2 byte/typed calls), and 1,165 fuzz mutations
(287 general, 293 CR2, 290 CR3, 295 CRW) without findings. The unchanged
history/staged privacy gate passed. See [CRW benchmark evidence](../bench/BASELINE.md#crw-native-ciff-linux-reference-subset-2027-01-01)
for measured speed and limitations.

The separate Windows edge suite passed 62/62 cases, 12 serial/parallel
properties and another 267 short mutations, making 1,432 mutations with no
findings for the exact code. Android ARM64 API 28 cross-build passed all
41 required exports, 16 KiB ELF alignment and DNG/CR2 consumer linking;
SHA-256 `539bad386a3d23f0f67cd1e1cbf454dcb59d2d47be4a2c84ae506f2bb269f9f6`.
Android device runtime and iOS runtime remain unverified.
