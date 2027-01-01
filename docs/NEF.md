# Nikon NEF / NRW (experimental, synthetic evidence only)

This is the first bounded Nikon decoder integration. The TIFF raw-directory
and packing interpretation are adapted from the earlier user-owned RawBlood
NEF branch, with no inferred camera-specific metadata. DNG dispatch takes
precedence over Nikon identity.

- Classic II/MM TIFF CFA sensor directory, explicit compression 1,
  12/14/16-bit samples in u16 words or tightly packed 12/14-bit rows. The
  packed row bit order follows the earlier Nikon format implementation:
  little-endian LSB or big-endian MSB. No implicit sample shifts.
- A strip must have the exact row count and payload length. The bounded
  strip table allows ascending noncontiguous strips, a short final strip,
  and single-strip images; overlapping, truncated, padded, tiled or special
  compressed layouts are rejected before output allocation.
- The common packing kernels handle word/pair extraction and the new bounded
  bit reservoir. A single strip is split by row bands across workers;
  multiple strips can be decoded in parallel. Mapped LE16 uses native direct
  copy, and all mapped paths write disjoint output bands to a demand-zero
  allocation. Finite caller budgets include the file and ABI staging and
  select serial decode. No whole-frame strip staging is needed.
- Only a recognized explicit 2x2 Bayer pattern is exposed. Native black,
  white calibration, WB and active/crop metadata remain absent or unverified;
  the white field is the coded precision ceiling, not a calibrated level.

The six Blood-generated little/big-endian packed12, packed14 and word16
combinations use odd width, three noncontiguous strips, and a short final
strip. Every sample is independently known, and both serial/parallel and
mapped/caller paths match in finite/unlimited budgets. A large 1024x300
single strip checks multi-band boundaries in both packed14 byte orders.
Overlapping ranges and truncated files are rejected. The independent C
ABI fixtures test eight layouts (including 14-bit raw words) in both byte
and typed caller paths and both budgets, with explicit BGGR CFA and exact
pixels. Generated fixtures are also mutation seeds.

No physical Nikon sample has been verified in this integration, and no
camera backlog entry is promoted. Earlier format-branch bench figures are
historical; they do not establish current LamaRaw parity. Legacy NRW packed-word, other Nikon lossy/high-efficiency modes,
non-ascending strip offsets, and private MakerNote calibration remain pending.

Windows release evidence: 94/94 Blood unit tests, 36 required ABI symbols, all actual C/C++ tests including the eight Nikon layout cases (both byte/typed and both budgets), 32 concurrent CR2 checks, Sony SR2 and six compressed RAF modes; 2,075 general/format-specific mutations without findings. This establishes synthetic pixel truth only.

Exact decoder source commit 6dfd94ddd6baad7d8635baa1742de3b120ea13a5 also passed 62/62 malformed-input cases, 12 serial/parallel properties and 297 edge mutations without crash or hang. Android ARM64/API28 cross-build passed all 41 exports, 16 KiB ELF alignment and DNG/CR2 C consumer links; SHA-256 e39417a44e7f36189855e18db0ed859718314a35a79b5fb7fc7aadc2756ff085. No device execution or iOS claim.

The same exact source reproduced all 23 locally available public Canon full mosaics (21 CR2, two CR3) with live reference decoders, CLI and C ABI byte/typed ([regression evidence](../bench/evidence/canon-format-regression-windows-2027-01-01.csv)). All six existing public DNG ledger hashes also matched CLI and both ABI paths. Regression checks only; no new camera coverage or timed speed comparison.

## Identity-curve lossless Huffman (synthetic subset)

Compression 34713 is accepted only for an explicit classic Nikon type-3
MakerNote containing a bounded 0x0096 table with identity-lossless version
0x46/0x00, 12/14-bit samples, and a single validated strip. The parser rejects
unknown versions, curves and malformed offsets rather than guessing a mode.
The lossless decoder uses canonical Nikon Huffman codebooks (the earlier
RawBlood trees 2/5), a fused 12-bit lookup for common differences, and a
bounded no-stuffing MSB reservoir. Every tail/code consumption checks the
actual remaining bits. Four parity-row initial predictors and subsequent
same-color two-column predictors write directly into one caller or mapped
sample buffer. Out-of-domain predictors are rejected rather than silently
clamped. The dependency chain is serial in this checkpoint; no compressed
speed claim follows from the synthetic tests.

The Blood tests generate known signed differences (-2 through +2), use
explicit canonical encoder codewords rather than the decoder LUT, compare
all four bit-depth/byte-order combinations against independent expected
samples, test both output ownership paths and finite/unlimited budgets,
and reject shortened entropy and oversized MakerNote value ranges. A
separate C encoder exercises the same four combinations with independent
fixture geometry and verifies both C ABI paths. These fixtures are included in
the targeted Nikon mutation suite. Actual cameras remain unverified; a bounded regular-grid lossy and split-row extension is described below. Other proprietary modes remain unsupported.
Additional independent decoder unit: explicit length-10 and maximum length-14 Huffman differences, +1023/-1023 and +16383/-16383, read exactly from four/six-byte streams. One-byte truncation in both cases returns an error instead of reading or inventing tail bits.

Windows release suite: 95/95 Blood tests plus the subsequently added focused long-code test passed, all 36 required ABI symbols, C/C++ checks including four lossless Nikon variants and eight uncompressed variants (both output methods and budgets), 2,050 general/format mutation cases without findings. Privacy check passed; lossless physical-camera verification is still pending.

## Regular-grid lossy Huffman and split rows (synthetic subset)

The Huffman core now also accepts explicit 0x44/0x20 (12/14-bit) and
0x44/0x40 (14-bit output, 12-bit coded predictor domain) from the same bounded
Type-3 Nikon MakerNote. Curve control points must be monotonic, explicitly
present, in range and on an exact regular grid. Linear interpolation is integer
and bounded; unsupported partial grids, out-of-range splits and unknown
versions return errors. The pre-/post-split canonical Huffman trees use the
native length/shift difference encoding; the coded bit count, not zero padding,
controls every read. The same direct one-buffer serial path handles both
lossless and lossy; no speculative or physical speed claim.

Six independent synthetic configurations (three modes, both byte orders)
cover varying signed simple residuals, positive/negative shifted residuals
on a split row, integer curve interpolation and 12-bit-domain-to-14-bit
output. Each matches exact known pixels through Blood serial and mapped/caller
paths and both independent C ABI paths at finite and unlimited budgets. Invalid
split rows and nondivisible curve grids are rejected. All six are fuzz seeds.

Windows release: 97/97 unit tests, 36 exports, all C/C++ consumers including
six lossy, four lossless and eight uncompressed Nikon cases, 2,069 total
mutation cases without findings; 62/62 edge cases, 12 properties and 297
additional edge mutations passed. No physical Nikon or speed promotion.
Exact source de70606a45e31c3485da8f043fd18ef1fa205506 also cross-built Android ARM64/API 28 with 41 required ABI symbols, 16 KiB ELF alignment and DNG/CR2 consumer linkage; SHA-256 20df5c7c583a2fe30556260b4c80d2ab71f4e6de524570559f1262a23e7b7e62. No device/iOS runtime proof.
