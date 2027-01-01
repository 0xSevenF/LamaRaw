# Fujifilm RAF (experimental, synthetic evidence only)

This prototype integrates bounded uncompressed and compressed RAF subsets
with LamaRaw's common raw API. The earlier LGPL RawBlood format branch supplied
the RAF container layout, with LibRaw and RAWmakase source notices retained.
The usual TIFF decoder is reused for the private raw directory. A dedicated
bounds-checked RAF header-record reader validates the big-endian container
pointers, explicit geometry and byte counts before output allocation.

- Embedded classic little-endian TIFF, contiguous raw words (12–16-bit
  declared precision) and tightly packed little-endian 12-bit pairs.
- The IS compressed stream supports 768-column stripes, six-row groups, 12/14/16-bit lossless and lossy Bayer/X-Trans. Its exact stride, geometry, quantizer table, strip lengths and coded byte range are checked before any output allocation. The native kernel reuses fixed-size predictor lines and writes disjoint columns through a scoped borrowed buffer; workers join before release. No full-frame stripe staging.
- Independent 2x2 Bayer phase and 6x6 X-Trans layout from explicit native
  fields. Missing or unverified camera metadata is not invented; black,
  WB, active crop and actual calibrated white remain unverified.
- Serial, parallel, caller-owned byte/typed C ABI and mapped output share
  a checked plan. Native LE16 bands go straight into the demand-zero output
  owner. The packed-pair and word unpack kernels are shared with Sony in
  `src/decoder/packing.blood`, not duplicated or called through another format.
- Finite budgets choose the serial path and account for input/output staging
  in the C ABI. Unknown compression, legacy/SuperCCD, vertical tiles,
  packed-word and padded-row layouts remain unsupported.

The two Blood tests generate exact independent TIFF structures at 32x16 and
1024x300, checking all four combinations of word/packed storage and
Bayer/X-Trans, sample equality, multiple disjoint bands, both memory budgets,
caller padding, short output, corrupt layout and truncated file rejection.
A separate C generator independently writes four deterministic synthetic
fixtures and verifies geometry, CFA and both C ABI output methods with
unlimited/finite memory. Those fixtures are used by the mutation runner.

No physical RAF sample has been verified in this integration. Earlier
RawBlood format-branch performance measurements are historical and do not
establish current LamaRaw parity. The public corpus could not be fetched
during this integration. No camera backlog entry is promoted and no speed/memory
advantage is claimed from synthetic runs alone.

Windows release validation: 90/90 unit tests, all 36 required ABI exports, C and C++ consumers including four generated RAF combinations and five Sony modes (both byte and typed, unlimited and finite budgets), and 1,742 general/format-specific mutation cases completed without findings. No speed claim and no physical support promotion follow from these synthetic tests.

Exact source commit 0e7ac588a54ad1fa162447ec6f92207a02b147d1 also passed 62/62 edge cases, 12 serial/parallel properties, and 291 additional edge mutations. All 21 available public CR2 and two CR3 files reproduced the existing consensus truth with live reference decoders and both C ABI paths (see [regression evidence](../bench/evidence/canon-tiff-regression-windows-2027-01-01.csv)). The six available public DNGs reproduced the previously verified ledger hashes through CLI and both ABI paths. These are regression checks, not new physical coverage or performance figures. Android ARM64/API 28 cross-build: 41 exports, 16 KiB alignment and DNG/CR2 C consumer links verified; SHA-256 4a95a0a585453dd079fafb965e233ec384a911c9a018f692353111abeefc35e5. No device runtime or iOS proof.

## Compressed stripe synthetic truth (1 Jan 2027)

The earlier RawBlood generated predictor-lattice fixtures are retained as text hex under `tests/synthetic/raf/`; they are not camera photographs. The independent expected FNV-1a hashes are unchanged. All six now match in release parallel, serial, mapped and caller-output runs, with both explicit finite-budget and unlimited C ABI byte/u16 tests.

| Synthetic mode | Geometry | FNV-1a u16 little-endian |
| --- | --- | --- |
| X-Trans lossless 14-bit | 1700x30 | `8f47926df274b63e` |
| Bayer lossless 14-bit | 1600x24 | `b1f04ebb4a9a7017` |
| X-Trans lossy 14-bit | 1500x36 | `625d8700cb6b4934` |
| Bayer lossy 12-bit | 800x18 | `ce49f8517d6578b3` |
| X-Trans lossless 16-bit | 768x12 | `b2492fd7e0a6ce85` |
| Bayer lossless 16-bit | 769x18 | `8edacaad10376cbc` |

The native port prevents short-tail 64-bit prefetches, checks wide Golomb code arithmetic and uses a length-checked output descriptor, rather than storing an integer address. Direct native tests run 901 boundary/entropy mutations with exact-sized input allocations and verify adjacent column/padding canaries; both optimized and Windows Clang ASan+UBSan builds passed. No real camera compatibility or speedup follows from synthetic hashes.
Windows release validation after the integration: 91/91 unit tests, 36 required exported ABI symbols, all four uncompressed and six compressed RAF synthetic C fixtures (both byte/typed, both budgets), five Sony synthetic ABI modes, 32 concurrent CR2 ABI decodes, 2,681 full-suite mutations without findings. Native stripe test: 901 direct optimized and 901 ASan+UBSan cases. The public sample network gate blocked the remaining downloads, so no physical-camera status was promoted.

At exact source commit a974687d208aaa4a55d636fa8e9717cb3327a49b, the extended edge suite also passed 62/62 malformed inputs, 12 serial/parallel properties, and 297 more edge mutations with no crash/hang. Android ARM64/API 28 cross-build passed 41 exports, 16 KiB ELF alignment and DNG/CR2 consumer linkage, SHA-256 8f508df3b4e723ff67543e961d9936610ae2d3a6da03e0ab83d3f6ce0baa06dd. No Android device or iOS runtime claim.
