# Pentax PEF — experimental compressed single-mosaic subset

This path supports classic TIFF proprietary compression 65535 with exactly
one non-reduced mosaic directory, explicit recognized Pentax, Ricoh Imaging
or Samsung Techwin make, single bounded strip, 12/14-bit nominal precision,
one component, even width up to 8384 and height up to 6208. It does not
claim uncompressed PEF, pixel-shift/multiframe, other compression variants,
or physical camera parity. DNG dispatch takes precedence.

The shared classic-IFD parser is used for the top-level, Exif and private
MakerNote directories. Known AOC (absolute TIFF offsets), PENTAX and
SAMSUNG (note-relative offsets) headers have validated byte order and
MakerNote bounds. A 0x0220 undefined Huffman table is accepted only if its
explicit aligned prefixes match a canonical nonoverlapping description.
Out-of-note table values, duplicate tags, overlapping directories/strip,
truncated table and malformed headers fail rather than guessing a legacy
table. The legacy canonical table is used only when no table is present
in an absent or recognized valid MakerNote.

The native serial MSB entropy reader consumes only actual input bits;
short trailing codes fail, no synthetic zero extension. The first two
samples of a row predict from the row two above (initial zero); later
samples predict two columns left. Signed differences yield exact u16
values without clipping to nominal precision, rejecting out-of-range
values. There is no speculative second frame. Byte and typed caller
output, Vec and mapped owners use a bounded table and one output buffer.
Serial entropy remains a performance target, not an asserted speed win.
The native port retains LGPL-compatible LibRaw/RawSpeed notices.

Explicit CFA 2x2 pattern and uniform four-value MakerNote black are exposed
where valid, otherwise omitted. The coded precision ceiling is not a
camera-calibrated saturation measurement; no synthetic white balance,
crop, calibration or per-camera BGGR/RGGB guess is supplied. Metadata
parity and real camera support remain unverified.

## Synthetic reference proof

Independent generated 32x18 mosaics exercise eight combinations: legacy
TIFF II/MM, modern PENTAX/AOC/SAMSUNG note headers with both container
byte orders (note byte order opposite), signed residuals, long residual at
the final sample, explicit known 2x2 CFA and uniform black, malformed
table prefix and offset rejection and declared entropy truncation. Both
byte/typed C ABI paths pass finite/unlimited budgets and canaries, short
output rejection and actual-bit-tail failure. Native 1,200 mutated
streams pass optimized and ASan/UBSan with canaries.

Optional `bench/pef_synthetic_reference.cpp` links the pinned RawSpeed
f04002f PentaxDecompressor directly on the generated fixtures (not a
general parser). All eight independent synthetic candidate and live
reference hashes match:

| Table/mode | II/MM | FNV-1a u16 LE |
| --- | --- | --- |
| Legacy | both | 89a549583ccea41d |
| PENTAX modern relative | both | 86257ca0b05d955d |
| AOC modern absolute | both | 86257ca0b05d955d |
| SAMSUNG modern relative | both | 86257ca0b05d955d |

This is synthetic-reference equivalence, not a claim of native Pentax,
Ricoh or Samsung physical files. No physical evidence ledger row added.

Regression on exact source c780c59261dcb681cd1e72afd5a0f62eb6380707:
97/97 Blood release tests, 36 required ABI exports, all C/C++ tests,
2,679 full-suite mutations without findings, 62 edge cases, 12
serial/parallel properties and 302 edge mutations passed on Windows.
All eight generated mapped CLI hashes also match. Android API 28
arm64 cross-build passed 41 exports, 16 KiB ELF alignment and DNG/CR2
consumer linkage; shared object SHA-256
`841f7de5ad73d7cb3975717d3297f877dfb0573836761541b05d708ee726dc83`.
No Android device execution is claimed.
