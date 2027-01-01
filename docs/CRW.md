# Native Canon CIFF / CRW (validation in progress)

The native HEAPCCDR CIFF parser and direct CRW differential entropy path
are ported in part from LibRaw 0.22.3 (LGPL-2.1/CDDL; dcraw by Dave Coffin).
The decoder uses bounded nested-record traversal, separately validated
Huffman tables, strict FF00 byte stuffing, two-column predictors and the
optional packed low-bit plane. Pixels write directly into one output.
No process-global state. A finite decode budget includes bounded entropy
tables and metadata; malformed records and short entropy codes fail.

The independent synthetic 8x8 fixture verifies both 10-bit predictor values
and separate two-bit low-plane values, full/caller output, short buffers,
truncation and memory limits. The desktop CI and local mutation runner
include both generated seeds. Physical camera exactness is not claimed until
the SHA-pinned inputs are tested. In particular, many files with a CRW
extension are CHDK dumps rather than native CIFF containers. Complementary
colour mosaics are not represented as RGB CFA guesses. Native white balance,
black levels and visible crop remain unverified.
