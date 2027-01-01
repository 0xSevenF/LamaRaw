# Olympus ORF / OM System - experimental adaptive 12-bit subset

The bounded parser accepts the classic ORF magic values 0x4f52 and 0x5352
(in either TIFF byte order), a recognized Olympus or OM Digital Solutions
make, exactly one explicit non-reduced CFA mosaic IFD, nominal 12-bit
precision, compression tag 1, even width up to 10400 and height up to
7796. The single bounded strip must be shorter than packed 12-bit data
and begin with the exact seven-byte marker 00 00 00 00 01 00 00. Ambiguous
packed, uncompressed, legacy, 14-bit and multi-strip layouts are not
interpreted by this path. This deliberately narrow header contract is
synthetically tested, not asserted for all Olympus camera files.

The serial native MSB reader consumes only actual bits, decodes the unary
and escape residuals with two adaptive carry channels, and uses output
samples two rows/columns earlier as the predictor. Out-of-range 12-bit
samples and truncated codes fail closed; there is no secondary frame
allocation. Vec, mapped byte and typed caller-owned paths use the same
checked algorithm. No full-image parallelism or speed win is asserted.

Only explicit, valid 2x2 CFA and orientation are available. Nominal white
4095 is not a calibrated sensor white. No guessed native black, WB or crop.
No physical ORF or OM System model has been validated.

## Synthetic proof

The independent test encoder builds known 64x16 sample arrays, then
computes residuals from the expected spatial predictions. Three patterns,
both byte orders, both ORF magic values, actual-bit truncation, escape
codes, signed residuals, finite/unlimited memory budgets, canaries, short
destination, and unknown header/14-bit rejection are covered. All six
generated C ABI cases matched both byte and typed output, and all three
native patterns matched the exact expected arrays in optimized and
ASan/UBSan runs with 1,800 mutated payloads. A further 1,800 mutated container inputs passed the finite-memory C ABI canary and trap checks.

Live pinned RawSpeed f04002f5e698dd81e994959dfb88806e345901b3
OlympusDecompressor, directly linked by bench/orf_synthetic_reference.cpp
(not a full ORF container oracle), matched all six fixtures:

| Pattern | Order | FNV-1a u16 LE |
| --- | --- | --- |
| 0 | II/MM | 36529d3936589a55 |
| 1 | II/MM | 628cc6269c43c2a5 |
| 2 | II/MM | 947739abde4ad965 |

No camera evidence ledger row is added: the generated fixtures are not
physical photographs. Real ORF sample evidence, broader layouts, metadata
and measured performance remain pending.

Regression on exact source 8b1bee872500f3668b9a4c31a812e81bae36aefb:
99/99 Windows release Blood tests, 36 required ABI exports, all C/C++
consumers, 2,684 full-suite mutations without findings, 62 edge cases,
12 serial/parallel properties and 300 edge mutations passed. Android API
28 arm64 cross-build passed 41 exports, 16 KiB ELF alignment and DNG/CR2
consumer linkage; SHA-256
D0AF390CA0C5ED1497F519646C6798EBC85284B10685E35E2079CD02D2E6968B.
No Android device execution claimed.
