# Canon CR2 mosaic decoder (limited scope)

The decoder in `src/decoder/formats/cr2.blood` ports LamaRaw's earlier
LGPL-2.1-or-later CR2 implementation, retaining the LibRaw, RawSpeed and
RAWmakase notices. It recognizes little-endian CR2, lossless JPEG SOF3 with
predictor 1 and mosaic sampling (2 or 4 interleaved components), with no
restart interval or point transform. It does not claim sRAW/mRAW, CRW, all
Canon bodies, or complete LibRaw metadata parity.

## Architecture

- Validate bounded IFD traversal, strip ranges, JPEG headers and checked
  dimensions/slice geometry before allocating pixels; the dispatcher, probe,
  memory, path and region/strided C API use the same mosaic implementation.
- Equal-width slices are transposed in place by block cycles; only two
  slice-row scratch buffers and one byte per block are needed. Packed caller
  u16 output is the stream-order decode buffer, eliminating the second
  full-frame allocation for this subset.
- Unequal-width slices use temporary stream-order storage followed by packed
  placement. The current byte-oriented C ABI uses its established endian-safe
  u16 staging buffer; eliminating it without breaking unaligned input/output
  contracts is a follow-up. Region copies go directly into the caller's stride.
- Speculative Huffman work is released in bounded batches, rather than
  retaining the whole frame's speculative values. A finite memory budget
  takes the bounded serial entropy path and checks conservative input,
  frame and scratch allocations before decoding.

## Reference scope

The initial two separately downloaded CC0 files in the SHA-256-pinned public corpus
were decoded, with exact agreed pixel FNV-1a (u16 LE) in the Windows CLI
and actual C ABI consumer:

| Camera / mode | Dimensions | SHA-256 input | Agreed raw FNV-1a |
| --- | --- | --- | --- |
| EOS 5DS full mosaic RAW | 8896x5920 | `3fdb8b7ada3b4a69ed5756fa814bee9bd51c1c22b40e70252a46890e2855df07` | `3e2e5ff44f538920` |
| EOS-1D X Mark II full mosaic RAW | 5568x3708 | `2e372710d546c9b8903a343696af4e7fd245794571f64258ab607a89dfa6aa97` | `f3cb78658c90f41f` |

Use the manifest for exact source URLs and SHA-256 verification; no RAW
file or pixel dump belongs in Git. The raw hashes agree with LibRaw 0.22.3
and pinned RawSpeed develop-f04002f on these inputs.

## Sensor metadata semantics

ColorData v8 lengths/subversions 1560/12 and 1592/13 are explicitly checked. The expanded, separately verified layouts are listed below.
Observed native RGGB coefficients, black levels and specular white are
file values, not invented camera defaults. SensorInfo crop is in full
sensor coordinates; LibRaw's effective visible area and post-unpack
maximum differ on these two files.

| Public sample | Native RGGB black | Native specular white | Native WB RGGB | Native crop (left,top,w,h) | LibRaw effective maximum / visible crop |
| --- | --- | --- | --- | --- | --- |
| EOS 5DS | 2048/2048/2047/2047 | 15181 | 2068/1024/1024/2265 | 196,100,8688,5792 | 15510 / 160,64,8736,5856 |
| EOS-1D X II | 2048/2048/2048/2048 | 14888 | 1900/1024/1024/1594 | 84,50,5472,3648 | 15438 / 72,38,5496,3670 |

The ColorData offsets are from LibRaw 0.22.3's Canon maker-note parser
(LGPL-2.1, copyright LibRaw LLC). The local consumer verifies these
native fields; version layouts not recognized remain absent. Matrix
lookup remains the existing provenance-tagged camera database, not a
new claim of reference calibration parity. Canon-specific effective
black and white policies, alternative crop semantics, older ColorData
layouts, preview and conversion modes require further testing.

## Reproduction

Run `scripts/test_all.ps1` on Windows or `scripts/test_all.sh` on Unix.
The C consumer tests generated CR2 fixture bytes independently, including
unequal, equal and unsliced layouts, metadata, truncated inputs,
region/stride, narrow memory limits and bounded serial output. A standalone C++ consumer decodes both synthetic layouts concurrently via separate contexts (16 exact decodes). A dedicated
mutation smoke uses only the generated CR2 fixture. Tests for small
permutation geometry exercise independent indexing.

For a reference file stored outside the repository, use the public
corpus manifest to verify SHA-256 first, then the C consumer:

```text
build/test_cr2 <public-file> --reference <width> <height> <expected-fnv1a>
```

On Windows the executable is `build/test_cr2.exe`. Report precise
reference agreement, unsupported cases and untested platforms. See
[Engineering standards](ENGINEERING_STANDARDS.md); a successful raw
hash does not establish all metadata or camera-mode compatibility.

Performance and memory evidence for the selected one-wave implementation is in [BASELINE.md](../bench/BASELINE.md#cr2-mosaic-integration-public-reference-subset-2026-12-31).


## Expanded physical-camera evidence (2026-12-31)

The nine additional CR2 inputs below are CC0 RawDB files identified by the
manifest. All were size/SHA-256 checked, then decoded via the Windows x64
release CLI and actual C ABI path/memory consumer with matching dimensions and
agreed u16 LE FNV-1a. The two original files were retested too (11/11 total).
The CR2 header at byte 12 selects the primary raw IFD ([LibOpenRaw format notes](https://libopenraw.freedesktop.org/formats/cr2/)); this corrected two
observed failures: EOS 20D previously selected a preview and rejected its DHT;
the EOS 5D Mark IV Dual Pixel sample previously selected the secondary raw
plane (wrong hash 01cd172c138c0a11). The new result matches the agreed primary
mosaic hash; the additional Dual Pixel plane itself is not exposed or verified.

| Camera / mode | Dimensions | SHA-256 | Agreed FNV-1a |
| --- | --- | --- | --- |
| EOS 2000D | 6096x4051 | 84015493df96c877c0387071a627d6940187d75695b0598694901ac0ff83876a | e687d928d4e7821e |
| EOS 20D | 3596x2360 | db78660d48589130d99e0bc621424851eb0f84df052634fb5bc89c7a02fe7033 | 20bfcfd03ec37915 |
| EOS 40D | 3944x2622 | 775c806358fedddec7622113a5e399a3330bd5a65e35e37ae1108d8bf58067be | d5467de0da70ff47 |
| EOS 5D Mark II | 5792x3804 | 81c5ee6da45c4e22584c5344807ac32e2c9ba82ad274486ba64745ef8dd4f69c | eaa7bd3df70be4c4 |
| EOS 5D Mark III | 5920x3950 | ec069b178b9383d80c72f8cdc1b79bd54ca451e7c20793b109d8ad73bef6bdf6 | 21cca83cb3ed0815 |
| EOS 5D Mark IV, primary mosaic of Dual Pixel RAW | 6880x4544 | 85bfec149261ffbae90797e45caae5e204e1e61ac62b92783925b5ee0f267d76 | f62ee9b96976b2cf |
| EOS 7D | 5360x3516 | b303a596a7d8888b56a265d3b9ec78ae4f3fa3dd68c20c8276a50250393fdb39 | 9f4e80435526b44a |
| PowerShot G7 X | 5632x3710 | e4b0a64df6f43252ab96b4789f698ca334e86586ab151d1e9f5616b80172abcd | e47b2d8a25669a60 |
| PowerShot G9 | 4104x3048 | ad27a4d751984cd709380e3be274a4a5243d36ca89c5fc711736ba8a9f5c932f | ee20d24464ec8952 |

ColorData layouts are restricted to the observed type, length and first
word. The older layout offset reference is the pinned LibRaw 0.22.3
Canon parser (LGPL-2.1, Copyright LibRaw LLC); native word values and
SensorInfo bounds were independently read directly from the TIFF maker-note
bytes and asserted through the C ABI. CFA tag 3 is GBRG; previous mapping
said GRBG and disagreed with the reference for the 2000D, 5D Mark II and
7D. The swapped tag 4 mapping follows the CR2CFAPattern tag definition
([ExifTool Exif.pm](https://github.com/exiftool/exiftool/blob/master/lib/Image/ExifTool/Exif.pm)); only tags 1 and 3 have physical-file evidence here.

| Camera | ColorData TIFF type/count/first word | CFA | Native RGGB black | ABI white | Native WB RGGB | Sensor crop (x/y/w/h) |
| --- | --- | --- | --- | --- | --- | --- |
| EOS 2000D | 3/1353/14 | GBRG | 2047/2048/2047/2047 | 15092 | 2356/1024/1024/1917 | 88/47/6000/4000 |
| EOS 20D | 3/582/1164 | RGGB | 128/128/128/127 | 4095* | 1774/1144/1144/2487 | 84/19/3504/2336 |
| EOS 40D | 3/692/3 | RGGB | 1023/1023/1023/1023 | 16383* | 1921/1171/1171/2241 | 40/23/3888/2592 |
| EOS 5D Mark II | 3/1250/6 | GBRG | 1023/1023/1023/1023 | 15312 | 2485/1024/1024/1589 | 168/56/5616/3744 |
| EOS 5D Mark III | 3/1312/10 | RGGB | 2047/2047/2047/2048 | 15321 | 1689/1024/1024/2217 | 140/96/5760/3840 |
| EOS 5D Mark IV | 3/1592/13 | RGGB | 511/512/511/512 | 14008 | 2013/1024/1024/1524 | 148/54/6720/4480 |
| EOS 7D | 3/1337/7 | GBRG | 2047/2047/2048/2048 | 12279 | 2427/1024/1024/1339 | 168/56/5184/3456 |
| PowerShot G7 X | 7/5120/65533 | RGGB | 512/512/512/512 | 4095* | 1853/878/878/1506 | 132/40/5472/3648 |

* Coded precision fallback, not measured or file-recorded white. G9 pixel
truth passed; its maker-note WB and calibration are not yet supported.
The 5DS and 1D X II rows above remain unchanged. The native levels are
not necessarily LibRaw effective post-unpack calibration values. This is
partial metadata coverage, not parity for lens, EXIF, previews or every
shooting mode.

The synthetic C suite now asserts primary-vs-secondary IFD selection,
invalid pointer rejection, both CFA tag orientations, all seven new
ColorData record layouts and wrong subversions. For a public sample,
the C consumer optionally asserts native metadata independently of the
pixel test:

```text
build/test_cr2 <file> --reference <width> <height> <fnv> <CFA> <b0/b1/b2/b3> <white> <w0/w1/w2/w3> <x/y/w/h>
```

With only width, height and hash, the consumer still verifies path/memory
and strided pixel output; unsupported optional WB is not falsely marked as
metadata parity. See [CAMERA_BACKLOG.md](CAMERA_BACKLOG.md) for the per-sample
proof ledger and remaining known Canon modes.
