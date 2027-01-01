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
historical; they do not establish current LamaRaw parity. Compression 34713
(Huffman), legacy NRW packed-word, Nikon lossy/high-efficiency modes,
non-ascending strip offsets, and private MakerNote calibration remain pending.

Windows release evidence: 94/94 Blood unit tests, 36 required ABI symbols, all actual C/C++ tests including the eight Nikon layout cases (both byte/typed and both budgets), 32 concurrent CR2 checks, Sony SR2 and six compressed RAF modes; 2,075 general/format-specific mutations without findings. This establishes synthetic pixel truth only.

Exact decoder source commit 6dfd94ddd6baad7d8635baa1742de3b120ea13a5 also passed 62/62 malformed-input cases, 12 serial/parallel properties and 297 edge mutations without crash or hang. Android ARM64/API28 cross-build passed all 41 exports, 16 KiB ELF alignment and DNG/CR2 C consumer links; SHA-256 e39417a44e7f36189855e18db0ed859718314a35a79b5fb7fc7aadc2756ff085. No device execution or iOS claim.

The same exact source reproduced all 23 locally available public Canon full mosaics (21 CR2, two CR3) with live reference decoders, CLI and C ABI byte/typed ([regression evidence](../bench/evidence/canon-format-regression-windows-2027-01-01.csv)). All six existing public DNG ledger hashes also matched CLI and both ABI paths. Regression checks only; no new camera coverage or timed speed comparison.
