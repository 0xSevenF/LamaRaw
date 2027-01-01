# Fujifilm RAF (limited physical and synthetic evidence)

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
  fields. Uniform native black, as-shot green/red/blue and recorded inset crop are accepted only from bounded explicit records. Other calibration, nonuniform black order, adjusted active crop and calibrated white remain unverified.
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

At the initial synthetic-only integration point no physical RAF sample had been verified. Earlier
RawBlood format-branch performance measurements are historical and do not
establish current LamaRaw parity. The public corpus could not be fetched
during this integration. No camera backlog entry or speed/memory advantage is claimed from synthetic runs alone. The later native physical X-T50 proof is below.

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

## Native X-T50 RAF physical truth (1 Jan 2027)

The CC0 RawDB file `raf/Fujifilm/X-T50/XT50_14bit_lossless.RAF`, SHA-256 `2353162430a3d4e47ed4adf3e220f2ccdb1ef364a10528bb492432090d448894`, 47,235,856 bytes, was already available as the public source of the derived DNG benchmark. Its native stored mosaic is 7872x5196, one plane, 40,902,912 u16 samples, FNV-1a `8d06ef475245ca81`. LamaRaw CLI, mapped output and both byte/typed C ABI outputs match all four live references: LibRaw, RawSpeed, RAWmakase and rawler. This verifies only one physical compressed 14-bit lossless X-Trans mode, not other cameras or lossy modes.

Fujifilm native record IDs 0x0100, 0x0110, 0x0111 carry full geometry, inset top/left and inset size; the raw private IFD 0xf00a stores a repeat black grid, 0xf00e is as-shot G/R/B. These semantics agree with LibRaw's LGPL source `src/metadata/fuji.cpp` and `src/metadata/tiff.cpp` at 0.22.3. Input tags on this exact RAF record:

- CFA: `GGRGGBGGBGGRBRGRBGGGBGGRGGRGGBRBGBRG`, identical to live LibRaw and rawler.
- 36 uniform native black entries, all 1020. Live LibRaw repeat-grid values (`cblack[6..41]`), RawSpeed, and rawler agree. LibRaw's first four channel-black values are zero; those are not the repeat grid.
- File-native as-shot WB G/R/B = 302/594/551; LibRaw `cam_mul` R/G/B = 594/302/551. The four-slot ABI expresses the single recorded green value in both green slots, 594/302/302/551; no independent second green coefficient is invented.
- Native inset [left,top,width,height] = [12,21,7728,5152]. LibRaw's processed inset [12,24,7728,5149] and derived active area [0,6,7752,5178] differ. LamaRaw exposes the file records without alignment/crop guesses.
- White 16383 is a coded precision ceiling, consistent with references, not a newly inferred calibration. No optical black rectangle or unverified metadata is invented.

`bench/raf_metadata_check.c` tests the actual public file through the public ABI; `tests/c/test_raf_synth.c` verifies valid and malformed-tag abstention on independently constructed native records. The reported physical pixel truth and metadata are not synthetic benchmarks.
Regression on code 0d142013: 97/97 release tests, 36 required ABI symbols,
C consumers (including five native metadata cases, six compressed modes
and 901 native stripe mutations), 2,094 full-suite mutated inputs without
findings, 62 edge cases, 12 serial/parallel properties, and 298 further
edge mutations passed on Windows. Android API 28 arm64 cross-build passed
41 ABI exports, 16 KiB alignment and DNG/CR2 consumer linkage; shared
object SHA-256 `994dc043ef09b7c7692add3e0b653f2ea51d96c8ed2e506d9da7d4474e5ae805`.
This is build/link evidence, not Android device execution.
