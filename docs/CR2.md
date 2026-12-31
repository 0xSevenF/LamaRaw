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

Two separately downloaded CC0 files in the SHA-256-pinned public corpus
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

ColorData v8 lengths/subversions 1560/12 and 1592/13 are explicitly checked. Other subversions remain absent until verified.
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
