# Nikon NEF / NRW (reference-verified subset)

Fifty-one selected physical Nikon files are now standard native-exact;
see [joint evidence](#combined-physical-verification). Other camera modes and complete metadata remain open.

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

At this historical checkpoint no physical Nikon sample was verified;
see the later physical evidence below. Earlier format-branch bench figures
are historical; they do not establish current LamaRaw parity. Legacy NRW packed-word, other Nikon lossy/high-efficiency modes,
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

## Physical Nikon packed raster verification (first five files, scoped)

The initial synthetic-only sections above describe their historical checkpoints;
the following separately scoped physical cohort passed on isolated public-base
candidate `c96e72ee0697bd4b97a8f7af94607ef2eb6a3307` (parent `2ee9579`).
It is not a claim about latest published or owner-local code, all Nikon
cameras, calibrated metadata parity, or speed. The per-input CC0 1.0 SHA-256,
native shape, stored u16 LE output SHA-256, four-reference manifest consensus,
live three-oracle FNVs, four CLI paths and 14 guarded C ABI paths are recorded
in [Nikon first-five evidence](../bench/evidence/nikon-first-five-native-linux-2027-01-01.tsv).
Physical input files and output dumps remain outside Git. Native same-stage
reference APIs: LibRaw 0.22.3 `cf02d66e` and 0.23 snapshot `42f89c16`,
Rawler 0.9.0 `1da3b500` integer raw image. Complete byte arrays were
compared independently, not only hashes.

| Native camera mode | Stored shape/CFA | Native u16 LE FNV-1a |
|---|---|---|
| D2Hs 12-bit uncompressed | 2496x1648 GBRG | 9f70b976d7d0a5a8 |
| D1X 12-bit uncompressed | 4028x1324 BGGR | b6dce933d2f259f1 |
| D100 12-bit uncompressed, MakerNote flag | 3040x2024 GRBG | b8bea8165563c3b6 |
| Coolpix E8800 12-bit uncompressed | 3280x2454 BGGR | 87b50687478e24a3 |
| E8400 12-bit uncompressed | 3280x2454 BGGR | 5caa4771c4ef43c5 |

The baseline returned Unsupported on the D100 raw file whose nominal TIFF
width is 3034, compression tag 34713 but explicit Nikon type-3 MakerNote
0x0093=2 (uncompressed). Independent bit extraction proved all 6,152,960
samples from 615,296 groups of 16 bytes, each 15-byte MSB-packed 10-pixel
payload plus a zero padding byte. The decoder narrowly gates the exact
model, maker, TIFF endianness, nominal dimensions, bit depth, native
uncompressed flag, stored strip length and disjoint MakerNote bounds. It
exposes native stored width 3040; reference effective active crop width 3037
is not substituted into the raw raster. Nonzero group padding is rejected.

E8800/E8400 previously decoded successfully with incorrect hashes
(5c4ad59617d51422 / 8317bf0822493983). The actual LE TIFF containers hold
a BE 12-bit packed strip in even-row then odd-row field order, independently
confirmed against complete native reference rasters. Exact identity and
geometry gates select this layout without changing the general LE/BE
packing rule. The new path scatters directly into disjoint row bands
without a full-frame scratch or rearrangement. Finite budgets remain
serial. D2Hs and D1X are unchanged ordinary packing controls.

For each file, four CLI full-raster paths (Vec and mapped, unlimited and
256 MiB budget) and seven guarded C ABI paths at each budget passed:
byte full, byte strided full, typed full, borrowed typed full, byte ROI,
byte strided ROI and typed strided ROI. Blood 0.0.28 check and two focused
independent packed/field/MakerNote malformed tests passed; the isolated
candidate's 49 required ABI symbol check passed. Full joint suite and
cross-platform CI are separately required; timings from correctness
runs are not comparable benchmarks and no performance improvement is
claimed here. Metadata remains partial: explicit CFA and coded bit
precision are preserved, calibrated black/white, native WB and crop
are not supplied by this patch. Effective reference crop, white and
linear maximum may differ in semantic source; never infer native values
from those effective fields.

## Combined physical verification

Joint runtime `281677771f7d3dc1669e94c9c2a46d504a20efc6` passed Blood
check, 121/121 release tests, all C/C++ consumers including 50 required ABI
exports and 160/160 mixed independent-context cases on Linux. All five
SHA-pinned source inputs were rechecked with both pinned live LibRaw
versions and Rawler from the preceding proof (the retained full native
reference array compared byte-for-byte; source and output SHA-256 verified).
The joint CLI rechecked four full paths per input (Vec and mapped, unlimited
and 256 MiB budget), then all fourteen guarded full/ROI ABI paths per input
against the same reference bytes. All 90 checks were exact; see
[joint evidence](../bench/evidence/nikon-first-five-native-joint-linux-2027-01-01.tsv).
The standard selected Nikon ledger now records 5/242 exact; metadata
remains partial (CFA/geometry/precision only), not full calibration parity.
Cross-platform runtime, remaining compression modes and paired performance
checks are not established by this proof.

For reproducing the physical native comparison, build
[`nikon_native_reference.cpp`](../bench/nikon_native_reference.cpp) against each
pinned static LibRaw reference (no OpenMP, zlib), and
[`nikon_native_reference.rs`](../bench/nikon_native_reference.rs) against
the pinned Rawler 0.9.0. Pass the SHA-pinned raw input and a disposable
output path to each probe, then compare the three complete u16le rasters
and SHA-256 before testing LamaRaw. No raw photos or reference raster data
are committed. After building LamaRaw, run
`build/nef-native-abi /path/input.nef /path/reference.u16le WIDTH HEIGHT` (compile [C++ ABI consumer](../bench/nef_native_abi_compare.cpp) as documented in [physical proof tools](TESTING.md))
for both finite and unlimited caller budgets with trailing guards and
strided ROI padding. CLI `bench` and `bench-mapped` with `--runs 1 --max-memory 0`
and `--max-memory 268435456`, `--dump` to a disposable file, must reproduce
the same full reference bytes. These correctness runs are not performance
benchmarks.

Two additional ordinary BE 12-bit uncompressed Nikon files, D3
(4288x2844, RGGB, b0c5fa3d43df5aad) and D300 (4352x2868, RGGB,
642f812d2a22148b), passed the same complete-byte three-reference
comparison, four CLI paths and 14 guarded ABI paths each on the
jointly built runtime 2816777. Exact binary and input/output SHA-256
values are recorded in [D3/D300 native evidence](../bench/evidence/nikon-d3-d300-native-linux-2027-01-01.tsv).
No decoder change, calibrated metadata completion or timing claim is
required for these two sample-specific pixel passes.

## Physical Nikon native as-shot WB (five explicit native layouts)

Source `ea6f7c801b8a0d79570337275f851fd7ef4cff9c` adds native RGBG-to-RGGB
coefficient interpretation only in the metadata API. The decode and
shape-only paths do not scan the new tags. Exact per-input raw words or
rational pairs, independent LibRaw semantic comparison and ABI outputs
are recorded in [Nikon native WB evidence](../bench/evidence/nikon-native-wb-linux-2027-01-01.tsv).
D2Hs, D3 and D300 type-3 2/16 and D1X legacy IFD have a native 0x000c
four-rational block containing recorded R, B, green1, green2. The
validated common positive denominator and both unity green ratios
allow exact numerators to be returned in RGGB order with the recorded
denominator retained as each green numerator. The D100 type-3 2/0
0x0097 ColorBalance version 0100 count156 has four actual 16-bit RBGG
words at byte72, reordered without normalization. Unknown identities,
versions, lengths, types, truncated/range-invalid and overlapping
MakerNotes, absent flags and incompatible rational scales remain
absent rather than synthesizing metadata.

E8800 and E8400 record a BE RB pair at byte14 in a LE private type-3
0x0014 block (count2560; observed prefix zero12 + marker 0x0200).
Direct recorded pair 654,376 / 566,404 matches independent ExifTool
13.72 `55518f6`. The two LibRaw versions return RB ratios divided by
256 and implicit unity greens; there is no four-coefficient native
record in this layout. To avoid presenting inferred greens as four
recorded values, the existing four-coefficient getter remains absent
for these two models. Their scalar effective WB is documented only;
full native/effective provenance requires a separate contract.

Five positive and two absent physical WB cases passed both finite
256 MiB and unlimited contexts; all seven exact raster controls
repassed four full CLI paths and 14 guarded C ABI paths each against
the three independent native references. Thirty physical in-memory
metadata mutations (six each of five files: count/type/offset range,
offset into header, invalid denominator/version, mismatched
denominator/zero green) returned absent WB and left all output
canaries unchanged, no trap. Focused Blood rational/order/malformed
test and release ABI 50-symbol checks passed. Native black, calibrated
white, effective linear maximum and crop are still not supplied by
this patch; no metadata-completion or performance claim.

Combined runtime `ef1ba8a9c7360057ffabfa9503e6cc8b8610c8a4`:
Blood check, 122/122 release unit tests, full C/C++ including 50 exports,
160/160 mixed independent contexts pass. On seven SHA-pinned raw inputs,
all four CLI and fourteen guarded ABI paths (126 physical checks) still
match the previously independently compared full native arrays. The five
native WB arrays and two explicit absences match in both budget contexts,
and 30 physical in-memory WB mutations return absence with untouched
canaries and explicit no-trap checks. See
[joint WB](../bench/evidence/nikon-native-wb-joint-linux-2027-01-01.tsv),
[joint raster](../bench/evidence/nikon-seven-native-wb-raster-joint-linux-2027-01-01.tsv),
and [mutations](../bench/evidence/nikon-native-wb-mutations-joint-linux-2027-01-01.tsv)
(reproduce with [mutation consumer](../bench/nikon_native_wb_test.cpp)).
Full camera metadata remains partial; no promotion to fully verified
metadata or performance measurement.

## Compressed native-stage reference disagreement: independent oracle

Four separate public CC0 Nikon compressed files were selected to investigate
the existing disputed manifest. They were unsupported by runtime ef1ba8a
prior to implementing newer native versions. This [independent oracle
evidence](../bench/evidence/nikon-compressed-stage-oracle-linux-2027-01-01.tsv)
is a diagnosis, **not** a candidate decode or consensus promotion.
The [standalone C++ oracle](../bench/nef_scalar_native_oracle.cpp) uses
existing canonical codebook constants, elementary bit-at-a-time code
matching, parity predictors and independently read native curve values.
Its committed source was compiled GCC 14.2 `-std=c++17 -O3 -Wall -Wextra`
and executed for each exact SHA-pinned file. Build and input hashes,
geometry, exact source ranges, complete decoded code/value digests and
consumed bit counts are recorded in the evidence table.

It proves two distinct output stages:
- D3 and D500 12-bit lossless native MakerNote 0x96 version 4630,
  length46/count32, four initial predictors512, compression flag3:
  independently decoded stored predictor values are bit-exact to both
  live LibRaw versions (0.22.3 cf02d66e and 0.23 snapshot 42f89c16).
  The pinned Rawler 0.9.0 1da3b500 applies a dithered identity lookup.
  Reproducing its published dither semantics from the native code values
  and first24 entropy seed yields its complete exact output. The
  difference is entirely that dithering, even for the nominally lossless
  file: LibRaw - Rawler is always 0 or 1, with 9146587/12195072 and
  15663280/20876800 respectively affected.
- D2H 12-bit lossy type1 flag1: native 0x96 4410 length1412/count683
  explicit monotonic lookup from 0 to4095. The native code domain used
  by this file is 3..670. The direct recorded curve yields exact LibRaw
  bytes; interpolated dither semantics yield exact Rawler bytes (delta
  -7..+8).
- 1 J2 12-bit lossy type2 flag4: native 0x96 4420 length624/count257,
  step16, split0, interpolated curve with plateau4095. Native code
  domain used 0..533; all 3904x2606 declared samples are actually
  entropy-coded, including the final two entirely zero rows, not
  fabricated padding. Deterministic integer curve interpolation matches
  both exact LibRaw arrays; informational dither matches full Rawler
  (delta -3..+4).

No dither is proposed for default LamaRaw native decode. The ordinary
disputed rows remain disputed; the stage-specific evidence separately
records all actual reference digests without rewriting manifest consensus.
For independent reproduction, compile `bench/nef_scalar_native_oracle.cpp`
and supply a SHA-verified fixture path outside Git, the table's raw
offset/length, absolute metadata offset/length, width/height, `be` for
D2H/D3 or `le` for 1 J2/D500, and a scratch output prefix. Compare all
complete `.direct.u16le` and `.dither.u16le` bytes to pinned same-stage
reference dumps. Never commit or distribute the fixtures or dumps.

### Implemented and physically verified deterministic compressed native modes

The exact recovered source runtime 49ea07e9feaee391b030a6e92558566fac61d55c
implements the four independently proven compressed native modes above,
without dithering or extrapolating unrecorded curve values. The new
model/maker/outer and MakerNote byte-order, native compression flag,
MakerNote version, 0x96 tag type, length, coded precision and curve
version/count gates are narrow; pre-existing synthetic layouts remain
unchanged. D2H explicit 683-word direct lookup is bounded and monotonic,
1 J2 accepts only the observed no-split regular-grid mode, D3/D500
explicit 4630 use identity output. Unknown variants, invalid predictors,
curve offsets, counts and out-of-precision/nonmonotonic curves reject.
One final output buffer; compressed predictor chain is currently serial.
No new speed claim.

All four exact input files were freshly read and SHA-checked after the
cloud recovery, and the complete direct oracle and two live pinned
LibRaw arrays, plus informational dither oracle and live pinned Rawler
arrays, were matched again. The release runtime's four CLI paths
(Vec/mapped and unlimited/256MiB finite) and 14 guarded C++ ABI paths
(full byte, strided byte, typed, borrowed typed, byte ROI, strided ROI,
typed strided ROI at both budgets) were bit-exact to the direct oracle
for each sample, including D500's full recheck. The reproducible proof
consumer is [nef_native_abi_compare.cpp](../bench/nef_native_abi_compare.cpp).
The [native-stage candidate table](../bench/evidence/nikon-compressed-native-linux-2027-01-01.tsv)
contains exact input and output digests and binary SHA values. Four
supplemental native-exact records do not increment the consensus ledger:
the published manifest's disagreements remain unchanged.

The independent [physical malformed consumer](../bench/nef_native_malformed.cpp)
exercised 35 invalid metadata mutations (no output written), four
truncated streams (clean rejection, discard output), four 1024-byte
finite budgets (Limit and entire output untouched), all with outer
canaries intact and no ABI traps. Blood check/three focused release
tests and ABI50 passed. Joint full-suite/cross-platform verification
is still required. Metadata is partial; no as-shot gain is invented for
unsupported native layouts, nor crop or black calibration inferred from
reference-effective fields. D3 native RGGB gains 432/256/256/376
matched the recorded rational block.

Combined runtime `a0ad9c3f502f2039a8eeed21fdef95021985290d` independently
rechecked all four SHA-pinned compressed inputs, full native array against
both pinned LibRaw and the scalar direct curve oracle, separate Rawler
dither byte agreement, 72 CLI/guarded ABI comparisons, 35 malformed control
mutations with untouched output, four truncated-entropy guarded failures
(discard output as specified), four finite underbudget failures with
untouched output. All exact/rejected as expected; see [native stage proof](../bench/evidence/nikon-compressed-native-joint-linux-2027-01-01.tsv)
and [physical negative controls](../bench/evidence/nikon-compressed-malformed-joint-linux-2027-01-01.tsv).
Blood check, 123/123 release tests, 50 ABI exports and 160 mixed concurrent
cases passed. A ten-second generated Nikon NEF word/packed/lossless/lossy
seed fuzz run at seed 41 yielded 10,347 cases and zero findings; finite
corpus and short run do not establish exhaustive robustness.

The [Nikon native-stage supplement](../cameras/coverage/nikon_native_stage_evidence.tsv)
has four stage-specific native_exact rows. They do **not** enter the
standard consensus ledger because the recorded Rawler/LibRaw difference
in dither behavior remains intentional and reproduced. Standard selected
Nikon evidence remains seven of 242; these four additional native outputs
prove separate stages, not general Nikon coverage or performance.
Both Canon and Nikon stage evidence validators run in CI; the Nikon
checker requires exact input identity, ancestor commit and both output
digests on a linked evidence row, plus eleven rejected negative controls.

## Additional ordinary Nikon native proofs

On the exact previously tested joint runtime
`a0ad9c3f502f2039a8eeed21fdef95021985290d`, six additional pinned
physical Nikon ordinary RAW inputs (D1H, D300S, D3S, D700, D2X, D2Xs)
passed all four CLI and fourteen guarded ABI paths (108 checks).
Both live pinned LibRaw references and Rawler matched the complete
native stored bytes, including D1H where a historical reference was
blank. The actual input SHA, full native output SHA/FNV, exact binary
digests and reference-effective fields are retained in
[six-file evidence](../bench/evidence/nikon-agree-next-linux-2027-01-01.tsv).
The standard selected Nikon ledger is now 13/242; four compressed native
stage records remain separate.

Five inputs have direct recorded WB rational blocks; the current getter
did not yet expose those additional identities. D2X instead contains a
private encrypted ColorBalance layout, and four native values remain
absent until independently validated. Native black, calibrated white
and active crop remain separate unknowns rather than synthesized from
effective reference data. Correctness paths do not establish benchmark
performance or full camera metadata support. Remaining camera/mode files
stay in the backlog.

Two further 14-bit uncompressed D3 and D300 physical controls were
independently SHA-pinned and verified on a freshly rebuilt, byte-identical
joint runtime `a0ad9c3f502f2039a8eeed21fdef95021985290d`. Both pinned
LibRaw versions and live Rawler matched the full u16le native bytes.
All four CLI and fourteen guarded ABI paths each passed with explicit
14-bit coded precision, including both budget contexts. The actual
native WB arrays are 432/256/256/375 and 425/256/256/345 in RGGB order,
not values inherited from another file or mode.
[Physical 14-bit evidence](../bench/evidence/nikon-agree-tail-14bit-linux-2027-01-01.tsv).
This brings the standard selected Nikon count to 15/242, with four
additional compressed native-stage records separately exact.

## Paired performance evidence for three compressed modes

[Native-stage performance](NEF_COMPRESSED_PERFORMANCE.md) records 96 exact fresh-process runs on three SHA-pinned D2H/1 J2/D3 inputs. Equal CPU width and matching deterministic native output; 3.11–3.41× median throughput advantage over the faster pinned LibRaw reference in the unlimited path, 3.36–3.68× in the finite 256 MiB path, similar process peak RSS. No general speed claim, no D500 timing and no standard consensus promotion for these distinct disputed stages.

## Physical flagged packed12 NEF and word-local MSB32 NRW

Source `11d6abd527c4912a809926a2beb9a66990871160` implements three
separately verified native layout exceptions, not generic TIFF or every
Nikon RAW mode. The [independent raw packing proof](../bench/evidence/nikon-diverse-packed-oracle-linux-2027-01-01.tsv)
records explicit source ranges and per-file complete direct oracle
comparisons using [nef_native_packing_oracle.cpp](../bench/nef_native_packing_oracle.cpp).
The [runtime proof table](../bench/evidence/nikon-diverse-packed-native-linux-2027-01-01.tsv)
records every input/output SHA, exact binary identity, per-path hashes and
negative tests, not timing claims.

- D4S reduced12: explicit LE TIFF comp34713 with native Type3 2/17
  compression flag6, no Huffman curve, exact model/geometry 4936x3288,
  one validated tight packed LE strip (stride7404). The former generic
  compressed path rejected this sample. Actual native per-bit extraction
  matches 16229568 values to both independently pinned LibRaw and Rawler.
  Reuse existing ordinary LE band decode, no full-frame scratch.
- COOLPIX P1000 and P950 12-bit NRW: LE TIFF comp1, exact models/geometry
  4624x3470, one tight strip stride6936. Ordinary LE/BE interpretations
  are wrong. Logical MSB12 stream reverses bytes within every physical
  32-bit word; independent bitwise oracle matches all 16045280 samples
  per file. The decoder directly addresses the appropriate physical byte
  indices into caller bands; no temporary row or frame rearrangement.
  The existing generic LE/BE and older Coolpix field packing remain
  unchanged.

Four CLI paths and 14 guarded C++ ABI paths per sample were exact both
budget modes, including direct typed/borrowed and ROI/pitch guards,
after fresh exact input SHA, same-stage both live LibRaw versions and
Rawler comparisons. Blood check, four focused release tests including
new flag/word scope and existing ordinary/D100 controls, and ABI50
passed. [Physical malformed consumer](../bench/nef_native_packing_malformed.cpp)
exercised 19 metadata/geometry/strip mutations and three insufficient
memory contexts, all clean rejection with no writes to the entire output
and no traps. Joint full-suite/cross-platform verification remains
separate. No comparative performance claim is made from single
correctness runs.

Native WB/black/crop remain partial. D4S raw native 0x3D type3 four words
768/768/768/768 differ semantically in scale from both LibRaw effective
black192 in reduced12; no guessed native/effective substitution. D4S
direct 0x0C WB ratio 578/256,321/256,1,1 was observed but not yet
implemented. P1000/P950 direct ratios and distinct NRW 0104 as-shot
blocks are separate recorded scales; no four-value WB or calibrated black
is invented by this packing-only patch. Coded precision and explicit
Bayer geometry are preserved.

Joint runtime `9f9308b323cc1d7a4b89cfcff6eb67076b62ca74`: all three
D4S reduced12, P1000 and P950 SHA-pinned raw inputs independently
rechecked against the retained full matching live reference arrays and
bitwise packing oracle (zero sample differences). All 54 paths (four CLI
and fourteen guarded full/ROI ABI per file) match every stored native
byte. Nineteen malformed strip/metadata controls plus three finite
undersized budget controls fail cleanly with output unchanged. See
[joint native proofs](../bench/evidence/nikon-diverse-packed-native-joint-linux-2027-01-01.tsv)
and [physical negative controls](../bench/evidence/nikon-diverse-packed-malformed-joint-linux-2027-01-01.tsv).
Blood check, 125/125 release tests, full C/C++/50 ABI and 160 mixed
independent context cases pass. Five-second generated NEF fuzz seed42:
5,251 cases, zero findings. Narrow, sample-specific physical evidence;
no claim of global model, complete metadata, performance or platform
runtime. Standard Nikon ledger 18/242, four compressed stages separately
exact.

## Physical NRW unpacked word stages (independent diagnosis)

The two public CC0 COOLPIX P7700 / P7800 NRW files have explicit classic
LE TIFF comp34713 and private Type3 2/0 compression flag7 (no entropy
curve), coded BitsPerSample12 but a single 8064-byte row stride,
two stored bytes per sample, 4032x3024 RGGB. Their actual stored
words are BE. [Independent complete native-word proof](../bench/evidence/nikon-nrw-stored-word-oracle-linux-2027-01-01.tsv)
compared every stored word to both pinned live LibRaw versions:
2471d157862e19c4 / 781db8df9df42a3b. Both match their historical
manifest values. Current live pinned Rawler right-shifts each actual
stored word by four, producing f1e8cdc67f22b8ea / 6d6d503cca03381a;
every shifted value independently matched, and neither shifted
digest equals its actual direct stored digest. P7700 historical Rawler
was absent; P7800 historical four-reference consensus differs from the
live Rawler stage. Neither ordinary consensus row is promoted here.

Importantly, actual stored raw words are **not all exact multiples
of 16**: P7700 1131 and P7800 1242 low-nibble-nonzero samples were
observed. All those low nibbles equal 8, distributed across the
image (940/1020 rows respectively, interior beyond 16 pixels includes
1106/1214 samples). No interpretation of these bits is inferred.
A shift would discard physically recorded information. Preserve
full stored words, distinguish coded precision12 from stored domain16
and record nominal storage-domain ceiling 65535 if exposing this
stage; measured/effective LibRaw white65504 and black3200 are
separate and not assumed native fields. Current candidate remains
unsupported until file-identity/flag-gated native stored output
implementation and complete physical host-path tests. The corrected
independent oracle's explicit word modes and alignment counters are
source-pinned; no photo payloads or dumps are distributed.

### Implemented preserved NRW physical stored words

Source `caf4b36c7539d6413aeff8f6532e007287f317a7` selects only the
exact P7700/P7800 maker/model, LE TIFF comp34713 coded12 geometry,
private Type3 2/0 explicit native flag7 and absent curve, one valid
BE-word strip of stride8064 and disjoint bounded metadata. It writes
the entire recorded words to disjoint output bands directly, without
mask, shift or staging. This retains the real nonzero low nibbles
that the right-shift comparison otherwise discards.

The Blood `NefInfo.sample_domain_bits` explicitly distinguishes
nominal output domain from file coded precision. Both RawMeta and
metadata API/C ABI preserve `bits=12` and report nominal stored-domain
ceiling `white=65535`, not calibrated white. The C header documents
the existing fields; no C symbol or signature changed. Other modes
retain their original ceiling. Native black/crop/WB remain absent
for these two files and are not inferred from effective reference values.

[Complete candidate proof](../bench/evidence/nikon-nrw-stored-word-native-linux-2027-01-01.tsv):
2 files × four CLI and fourteen guarded C++ ABI paths, both finite
256MiB and unlimited, complete direct native physical word arrays
exact to both live LibRaw versions, independent oracle and all stored
bits. Both budget contexts explicitly assert coded precision12,
nominal white65535 and absent native black. The source-pinned
consumer and [malformed tester](../bench/nef_native_packing_malformed.cpp)
were rebuilt and ran 18 physical metadata/strip/flag mutations and
two finite-underbudget contexts, all error and entire output untouched,
no traps. Blood check, four focused release tests and ABI50 passed.
Two separate supplemental native-exact stage rows do not change
ordinary consensus counts, historical manifest or shifted reference
results. Joint full-suite/cross-platform verification and comparative
speed remain separate.

Joint runtime `b2429efba4d6abee29f91456f123c10aee15a915` rechecked both
SHA-pinned inputs (P7700 and P7800): complete stored native bytes agree
with the prior independent BE extraction and both LibRaw reference
arrays; the separate right-shift transform agrees with live Rawler,
including the observed nonzero low alignment bits. All 36 physical CLI
and guarded C ABI paths match, coded bits12, nominal output-domain
white65535, native black absent. The 18 physical metadata/strip/flag
mutations and two finite underbudget failures leave output unchanged.
See [joint native evidence](../bench/evidence/nikon-nrw-stored-word-native-joint-linux-2027-01-01.tsv),
[independent stored/shifted checks](../bench/evidence/nikon-nrw-stored-word-oracle-joint-linux-2027-01-01.tsv),
and [joint negative controls](../bench/evidence/nikon-nrw-stored-word-malformed-joint-linux-2027-01-01.tsv).
Blood check, 126/126 release tests, full C/C++ ABI50, mixed160 concurrent
cases, seed43 five-second generated NEF fuzz 5,627 cases zero findings.
Standard Nikon exact remains 18/242; six supplemental native_exact rows
include four compressed and these two stored-word modes; do not promote
standard rows by ignoring the newly established reference-stage difference.
No complete metadata or speed claim.

## Physical Nikon D6 and Z6 II modern padded LE packed modes

The [independent physical oracle](../bench/evidence/nikon-modern-padded-oracle-linux-2027-01-01.tsv)
verified complete native samples for three SHA-pinned agreed CC0 files:
D6 14-bit 5584x3728, Z6 II reduced12 and packed14 6064x4040.
All are explicit classic LE TIFF comp34713, native Type3 2/17
compression flag10 for packed14 or flag6 for reduced12, no entropy
curve, one bounded raw strip. Bitwise LE extraction independently
matches both live LibRaw versions and live Rawler; BE extraction does
not. Actual row payload/stride/pad were 9772/9776/4 (D6),
9096/9104/8 (Z6 II 12-bit) and 10612/10624/12 (Z6 II 14-bit); all
observed padding bytes were zero.

Exact source `ef9ef23c632670d16d8087185c0277d5e9fae5c4` uses narrow
maker/model/geometry/depth, native flag/version, no-curve,
one-strip exact byte length and bounded disjoint metadata gates.
It reads only the native LE row payload, no row/frame staging.
Decode paths preflight *every* padding byte before any caller-owned
sample writes or mapped output allocation; invalid late pads cannot
leave partially written buffers. Shape/probe remains structural and
does not guarantee valid payload, as documented for existing ABI.
The ordinary LE/BE, D4S flagged tight, older Coolpix and NRW preserved
word paths keep their distinct layouts.

[Exact runtime native proof](../bench/evidence/nikon-modern-padded-native-linux-2027-01-01.tsv):
all three × four CLI and fourteen guarded C++ ABI paths exact to
complete native references, explicit coded depth and nominal
domain white4095 (12) or16383 (14) in both budget modes. The
[physical malformed tester](../bench/nef_native_packing_malformed.cpp)
exercises 24 guards per file: 9 metadata/strip/flag controls,
first/last-pad invalidity borrowed finite, 1 finite-underbudget
control, and first/last row bad padding through every borrowed
typed/file typed/file byte at both unlimited/256MiB (12 additional
checks). Both structural shape APIs remain successful for payload-only
bad pads; every decode returns Corrupt and leaves entire output and
outer canaries untouched. 72/72 physical controls, no traps.
Blood check/four focused release tests and ABI50 passed.
Joint full-suite/cross-platform CI remains separate; no speed claim.

Native calibration still partial: D6 actual 0xC ratio1110/512,807/512,
1,1; Z6 II both 884/512,684/512,1,1. Native 0x3D type3 four recorded
words1008 each in both depths; reduced12 effective-reference black
is a separate domain and is not substituted or inferred. No new
native WB or calibrated black is exposed by this packing-only change.

Joint runtime `627f3d7a6a073e3fc695e168d430e03666f85300` rechecked
all three pinned files against the complete independent packed-row
extraction and identical live LibRaw/Rawler native byte arrays:
[54 full/guarded CLI and ABI checks](../bench/evidence/nikon-modern-padded-native-joint-linux-2027-01-01.tsv)
and [72 malformed/finite-budget guards](../bench/evidence/nikon-modern-padded-malformed-joint-linux-2027-01-01.tsv)
passed. Blood check and 127/127 release tests, full C/C++ consumers,
50 required ABI exports, mixed160 concurrent cases, and 5,957 generated
NEF mutations (seed44, 5 seconds) passed without findings.
The standard Nikon ledger now records 21/242 exact; the six
supplemental native-exact modes remain independently tracked.
No new calibration completeness, platform runtime, comparative speed
or peak-memory claim follows from these correctness checks.

### Five additional modern native Nikon layouts

[Five complete independent packing oracles](../bench/evidence/nikon-modern-next5-oracle-linux-2027-01-01.tsv)
match both pinned LibRaw 0.22.3/0.23 snapshot and current pinned Rawler
0.9.0. All five are SHA-pinned agreed CC0 inputs. D6 reduced12 uses
8376+8 bytes per row. First-generation Z6 reduced12/packed14 use
9096+8 / 10612+12. Their exact LE Type3 2/17 MakerNote lacks 0x0093;
its UNDEFINED24 native 0x0051 block stores compression value at byte10
(6/10, independently observed with ExifTool 13.72). The candidate
requires digit firmware prefix, exact type/count/range, no 0x0093
or 0x0096 curve. Z7 II reduced12 is tight 12432; packed14 is
14504+8, direct flag6/10. Each profile is narrowly gated on model,
full raw geometry, byte order, compression, precision, MakerNote
version and exact one-strip length. All independently extracted
padding bytes were zero; no extra full-frame staging is needed.

Candidate source `a1e4243802d89add4ec8cefcda1618bb6779a4c4`
passed Blood check, two focused tests, ABI50, [90 full CLI/C ABI
checks](../bench/evidence/nikon-modern-next5-native-linux-2027-01-01.tsv)
and [114 guarded malformed/finite checks](../bench/evidence/nikon-modern-next5-malformed-linux-2027-01-01.tsv)
with untouched output and no traps. Both unlimited and 256 MiB modes
are exact, including file/memory, typed/byte and mapped/default owners.
Binary SHA256 CLI 164c750130ad5b58e781ad5803a725303eade3ec9105d333cf782d06c1bb77fa,
ABI 3322bab75095794c40ab52976b0c982db4637c72dd7eac0524d89b5c1473d1e7.
Native 0x3D records 1008 in each channel; pinned effective reference
black is 252 in reduced12 and 1008 in packed14, not interchangeable.
No change here to calibration export or meaning, no performance claim,
no assertion of full metadata parity or device runtime. Joint gates
remain pending.

Joint runtime `e0620c96026a2dbd6944d09ae2832af22ed6153d` reproduces
all eight D6/Z6/Z6 II/Z7 II selected rasters with complete equality to
the independent bitwise extraction and both pinned LibRaw and Rawler
native arrays. [144 CLI/ABI checks](../bench/evidence/nikon-modern8-native-joint-linux-2027-01-01.tsv)
and [186 packing/finite-budget guards](../bench/evidence/nikon-modern8-malformed-joint-linux-2027-01-01.tsv)
passed, including all previous three as regression controls. Nikon
standard consensus is now 26/242; separate native-stage supplement six unchanged.

### Native modern as-shot white balance

Eight actual explicit type3 version2/17 LE MakerNotes contain the
[recorded rational coefficients](../bench/evidence/nikon-modern-native-wb-recorded-linux-2027-01-01.tsv).
The API exposes integer RGGB coefficients in their original shared
denominator domain, not normalized or inferred from camera defaults.

- D6 12 and 14: 1110/512/512/807.
- Z6 12: 609/512/512/1085; Z6 14: 609/512/512/1086.
- Z6 II 12 and 14: 884/512/512/684.
- Z7 II 12: 996/512/512/588; Z7 II 14: 994/512/512/589.

The parser requires the unique selected full CFA geometry and validates
MakerNote disjointness against every CFA payload, including Z6's actual
smaller 1520x1010 CFA proxy. Native tag0xC must be unique rational count4,
with exact common denominator and unity greens; bounded data must not
overlap its IFD tables or, on Z6, the distinct explicit 24-byte flag
record. The observed explicit version and packing flags are required.
No decode hot-path or caller ownership change.

Both memory budgets on all eight originals returned four exact
coefficients (16 checks). [Metadata guards](../bench/evidence/nikon-modern8-native-wb-guards-joint-linux-2027-01-01.tsv):
144 malformed optional WB values returned absent with all output
unchanged; sixteen malformed duplicate structural flags cleanly
rejected open. Native recorded black1008x4 remains distinct from
reference effective reduced12 black252 or full14 black1008; it is not
silently exposed in an output-domain field. Full calibration parity
is still pending. Blood check and all 128 release tests, full C/C++
consumers and 50 ABI symbols, 160 mixed concurrent cases, and 6465
generated NEF mutations (seed45, 5 seconds) passed without findings.
No comparative timing, memory or platform runtime claim.
### B700 NRW and D500 reduced12

[Four physical host proofs](../bench/evidence/nikon-diverse2-first4-linux-2027-01-01.tsv)
compare complete native arrays against pinned LibRaw 0.22.3/0.23
snapshot and Rawler 0.9.0. B700 is LE TIFF comp1, exact maker NIKON,
5200x3902, one tight 7800-byte row strip. Its independent MSB32
word-local byte order extraction matches both references (plain LE
and BE do not); the existing baseline silently produced incorrect
FNV cd450ff1973785f5. The corrected narrow exact geometry uses the
existing direct MSB32 decoder. D500 reduced12 is LE comp34713,
5600x3728, Type3 2/17 flag6, no native curve, one tight8400-byte row
strip. It previously failed unsupported; independent direct LE
bit extraction matches both references exactly, so the existing
explicit tagged tight12 plan is extended only to this proven shape.
D4-12 BE 412 strips (8 rows, last4) and D4S14 LE stored16 right-aligned
one strip remain exact ordinary controls with no parser changes.
All four have 18/18 complete/guarded CLI and C ABI checks under
unlimited and finite256MiB. Both new special paths pass
[16 actual malformed/finite checks](../bench/evidence/nikon-diverse2-first4-malformed-linux-2027-01-01.tsv)
with untouched output and no traps. Blood check and two focused
release tests passed; ABI50. Candidate binary SHA256 CLI
18a09b023e11f88165b41339724cfc4745c5838bb231397f6a8ad2204ea8830b,
ABI ea40a040fb75da282ec7eda86ddd4e7c4959cf1ee65fded31f21217aefc16e24.
No performance or native calibration parity claim; joint gates pending.

[Three additional ordinary controls](../bench/evidence/nikon-diverse2-three-ordinary-linux-2027-01-01.tsv)
A1000 NRW12 (4608x3456 LE right-aligned words, unaligned strip offset),
D4 14-bit (4992x3292 BE 549 strips of six rows, last four), and D5 14-bit
(5584x3728 LE right-aligned words) matched all three pinned live native
references and all 54 full/guarded host paths using the same tested
candidate source. A1000 and D5 complete direct word oracles also exact.
No decoder changes for them; no additional physical mutation controls
run on these three. No metadata parity or performance claim.

### First-generation Z7 and final ten-mode recheck

Both first-generation Z7 8288x5520 (reduced12 and packed14) were
previously unsupported. Actual LE Type3 2/17 compression tag0x0051
UNDEFINED24 holds flags6/10, not 0x0093; no entropy curve. Native
row payload/stride is12432/12432 and14504/14512, respectively.
Complete independent bit oracle versus both live LibRaw versions
and live Rawler is exact, with all eight pad bytes zero in 14-bit.
Extend the existing narrow tight12 and padded14 profiles, requiring
the verified block instead of direct SHORT flag for this model only.
D50014 is already exact ordinary LE right-aligned native word data;
its direct stored word oracle agrees. All ten SHA-pinned agreed CC0
inputs rechecked on final source (see full runtime commit in TSV),
[180 complete/guarded CLI and ABI paths](../bench/evidence/nikon-diverse2-final10-linux-2027-01-01.tsv)
and [58 malformed/finite gates](../bench/evidence/nikon-diverse2-final10-malformed-linux-2027-01-01.tsv),
no trap, malformed output entirely untouched. Blood check and three
focused release tests, ABI50 passed. CLI SHA256
b85020037dc609ec2245bbdab969be54f8905381d97bb6bf0189a43021eb486d,
ABI e68ee7e70824ad444c3ba921861d0c1ef0044948b5a62a4d92cbe0e877a6c401.
Native Z7 black words1008×4 versus effective output black252/1008;
D500 recorded black400×4 versus effective100/400. No metadata parity
claim, no timing improvement claim, joint regression pending.

Joint runtime `d61ddaaff22f5a83fdef6a816f433a38f1852529`:
[180 direct full/guarded CLI and ABI checks](../bench/evidence/nikon-diverse2-final10-joint-linux-2027-01-01.tsv)
on all ten physical inputs agree with complete pinned LibRaw 0.22.3,
LibRaw 0.23 snapshot and Rawler rasters. Eight also match the independent
single-strip packing oracle. D4 12 and 14 multi-strip rows compare all three
complete reference rasters, not a separately implemented scalar oracle.
[58 actual rejection guards](../bench/evidence/nikon-diverse2-final10-malformed-joint-linux-2027-01-01.tsv)
on B700 (6), D500 reduced12 (10), Z7 reduced12 (14) and Z7 packed14 (28)
are untouched/no-trap; other six files have no additional physical
malformed checks here. Blood check and 128/128 release tests, full C/C++
consumers and ABI50, all 160 mixed concurrent cases, and 5,288 generated
NEF mutations (seed46, five seconds) passed. Nikon standard consensus
now 36/242; six separate native stage rows remain exact. No new native
calibration or performance/platform claim.

The replacement [native C++ WB consumer](../bench/nikon_native_wb_test.cpp)
reproduced [all 176 numerical and guard results](../bench/evidence/nikon-modern8-native-wb-cpp-joint-linux-2027-01-01.tsv)
on the eight earlier modern files, exactly equal after sorting to the
historical evidence. Its embedded SHA-256 known-answer checks passed.
The older physical Nikon WB inputs were not present for a fresh native
consumer recheck; their original proof remains in history, unchanged.
### Additional 14-bit ordinary multistrip controls

[Three native physical proofs](../bench/evidence/nikon-final-agreed-first3-linux-2027-01-01.tsv)
D3S, D300S and D700 14-bit match both pinned LibRaw and pinned Rawler
complete buffers, all54 CLI/guarded ABI paths, unlimited and256MiB.
Joint source `d61ddaaff22f5a83fdef6a816f433a38f1852529`, CLI SHA256
223e335ac7e77391496d1a495bb18a2a6603aaa5a5639faca3ecbc952164a966,
ABI e1627fc6692e29741d9369842ee9bb748a6ce55a8b94197ebad7a701f2674fb5.
Actual BE TIFF comp1, strips of7 rows with smaller last strip;
no parser changes. Native WB tag0xC four rationals observed in
Type3 2/16 BE: D3S R436/256 B399/256, D300S R400/256 B335/256,
D700 R463/256 B340/256, both green numerators256 denominator256.
No claim these WB fields are exposed; no physical mutation checks
on these three or performance/regression measurement performed.

### First eight remaining agreed ordinary Nikon modes

Joint runtime `1ea1a80e554952f51e1d7e776b1e179a06217d4b`:
[144 complete/guarded CLI and C ABI checks](../bench/evidence/nikon-final-agreed-first8-joint-linux-2027-01-01.tsv)
on eight SHA-pinned originals compare full stored rasters against
both pinned LibRaw and live Rawler. D810 and D810A reduced12 previously
unsupported, now the explicit narrow 7380x4928 LE Type3 2/17 direct
SHORT flag6, no curve, tight11070-byte row profile is accepted.
Independent complete LE extraction matches each live reference.
Actual D810A Rawler succeeds with equal native words despite the
historical manifest error. Each new packed profile passes ten
[physical malformed/finite gates](../bench/evidence/nikon-final-agreed-first8-malformed-joint-linux-2027-01-01.tsv)
with unchanged output and no traps. The other six ordinary controls
(D3S14/D300S14/D70014/Df12/Df14/D80012) reproduce all three references
on the existing layouts; no extra physical malformed or separately
implemented multi-strip scalar proof is claimed for them.
[Direct layout and native numerical observations](../bench/evidence/nikon-final-agreed-first8-observations-linux-2027-01-01.tsv)
retain the earlier candidate status; the joint TSV establishes the
final complete physical proof. Nikon standard consensus now 44/242;
six separate native-stage rows unchanged. Blood check and 128/128
release tests, full C/C++ consumers, ABI50, 160 mixed concurrent
cases, and 6,230 generated NEF mutations (seed47, five seconds) passed.
No performance or platform runtime claim.

### Eighteen additional native WB profiles

The [independent direct numerical observations](../bench/evidence/nikon-native-wb-18-recorded-linux-2027-01-01.tsv)
cover ten earlier physical originals and the eight new ordinary
inputs. The scopes require actual model/maker, bit depth and geometry,
explicit selected storage tag, unique bounded full-CFA geometry, and
disjointness from every CFA payload. In addition to the earlier
Type3 2/17 LE explicit flagged modes, the observed ordinary
Type3 2/16 BE, Df Type3 2/17 BE, ordinary Type3 2/17 LE, and
Coolpix Type3 2/0 LE layouts are separate guarded profiles.
NIKON CORPORATION A1000 and NIKON B700 have distinct recorded make
strings. The B700 stores unequal green numerator values 256 and 257;
the common-denominator native RGGB array is preserved as 365/256/257/463,
without normalization or inventing a second equal green. All other
new observed rational profiles retain the explicit unity green guard.

The same joint runtime returned four direct native WB words on all
26 physically available originals, in both memory budgets
([52 exact original cases and 520 guard cases](../bench/evidence/nikon-native-wb-26-joint-linux-2027-01-01.tsv)).
494 malformed optional WB cases left output untouched and 26 invalid
structural flag cases cleanly rejected open. The eight earlier original
metadata cases were retested as regression controls. The 18 new
direct native records are not complete calibration parity. Native black
recorded in another code domain is deliberately not substituted for
an output-domain black-level field; no guessed crop, white or color
matrix. Existing raw decode path remains separate from the metadata
query. No performance claim from correctness-only runs.
### Final six agreed D850/D810/D800 variants

[Six actual native proofs](../bench/evidence/nikon-final-agreed-tail6-linux-2027-01-01.tsv)
compare complete arrays to pinned LibRaw 0.22.3/0.23 snapshot and live
Rawler 0.9.0. D850 reduced12 (8288x5520 LE comp34713 v2/17, direct flag6,
no curve, exact one strip, tight12432 bytes/row) previously unsupported.
Independent complete direct bit oracle matches all live references.
Its narrowly scoped model/geometry/depth extends the existing tight12
plan. D85014, D81014 and D810A14 are ordinary LE stored right-aligned
words, independently extracted whole arrays exact. D80014/D800E14
ordinary BE comp1 multistrip (1231 strips, 4 rows) exact to all live
references; no separately executed per-bit oracle for these multistrips.
D810A14 live Rawler succeeds with exact FNV despite historical manifest
Rawler error; historical manifest untouched. All six ×18 full/guarded
CLI + C ABI paths exact rechecked on candidate source (see TSV),
[10 actual malformed/finite guards](../bench/evidence/nikon-final-agreed-d850-malformed-linux-2027-01-01.tsv)
for the new D850 reduced12 model untouched/no trap; no additional
physical mutations on ordinary controls. Blood check, one focused
release synthetic test, ABI50 passed. CLI SHA256
13960978f99b248997e0796c67d6707340cb0e671a68c87e60cee694346505ff,
ABI 81570200b3f34adcb03e6135453f59197cfd6722b2f240307d164226964cc999.
Direct observed native WB/black words listed separately; D850 black400
recorded both modes, effective output100 in reduced12 or400 in14.
No implied calibration parity, no performance claim; joint gates pending.

### Last seven historically consensus-eligible ordinary inputs

Joint runtime `9114314e61ef4faee0ee52e9483918d6f44b57e3`:
[126 exact full/guarded CLI and C ABI paths](../bench/evidence/nikon-final-agreed-tail7-joint-linux-2027-01-01.tsv)
on all seven pinned public files agree with both LibRaw versions
and live Rawler. D850 reduced12 previously unsupported; the narrow
Type3 2/17 direct SHORT flag6, 8288x5520, tight12432-byte LE row
layout is accepted. Complete independent per-bit extraction agrees
with the references. Ten actual malformed/finite gates on that
path return safely with the entire output unchanged.
D81014/D810A14/D85014 ordinary right-aligned LE words have exact
independent word extraction; D80014/D800E14/D20012 ordinary
multi-strip files have three complete live references but no
separate full scalar extraction. D810A14 current pinned Rawler
matches the same native SHA, despite historic manifest error.
D200's successful retry verifies all238 strips, stored 3904x2616
GRBG phase (four CLI and two ABI shape/phase checks,
[separate CFA record](../bench/evidence/nikon-d200-cfa-joint-linux-2027-01-01.tsv)).
Reference effective crop remains separate. Blood128/128 checked
release tests, full C/C++ ABI50, mixed160 concurrent cases and
6257 targeted generated NEF mutations (seed48, five seconds) pass,
zero findings. No comparative timing or peak memory claim.

The [seven additional direct native WB observations](../bench/evidence/nikon-native-wb-tail7-recorded-linux-2027-01-01.tsv)
are explicitly scoped to those supported physical modes. On the
same joint runtime [all 66 original ABI WB results and 660 metadata
negative controls](../bench/evidence/nikon-native-wb-33-joint-linux-2027-01-01.tsv)
pass across 33 pinned files: 632 optional cases return absent with
unchanged output and 28 malformed structural flags reject open
without traps. The prior 26 originals were rerun as regression.
No complete native calibration parity or platform/device readiness
claim.

The selected standard consensus-eligible candidate queue is now
physically accounted for: **51/242 standard exact**, plus the two
historically agreed P7700/P7800 rows with independently proven native
stored-word output and a demonstrated live reference-stage difference.
Those two remain separate and are not promoted to consensus. Four
historically one-reference-only rows and 185 recorded disagreements
remain open; four of those disagreements already have separate native
deterministic stage proofs. Next work expands those explicit native
stage proofs across compressed modes, not a declaration that all
Nikon cameras or metadata/performance gates are complete.

## Six further deterministic compressed native modes (2027-01-02)

The joint runtime at `614ced46ed7d289cfd672256f29ea9c7512f550e`
uses the direct recorded curve without dithering. Newly physical-exact:

| Physical mode | Stored mosaic | Curve |
| --- | --- | --- |
| D2Hs lossy 12 | 2496x1648 | 4410, explicit 683 words |
| D1X lossy 12 | 4028x1324 | 4458, displaced explicit 567 words |
| D70s lossy 12 | 3040x2014 | 4410, explicit recorded words |
| D3 lossy 12 | 4288x2844 | 4420, regular no-split grid |
| 1 V1 lossy 12 | 3904x2606 | 4420, regular no-split grid |
| D500 Small lossless 12 | 4200x2792 | 4630, explicit identity |

D1X uses the physically observed headerless big-endian legacy MakerNote
curve at tag 0x008c, version 4458 and length 3290; predictor words and
567-point count start after the observed 2110-byte displacement. Reject
unknown versions, sizes, predictors and nonmonotonic values rather than
interpreting the earlier bytes as predictors. Its stored dimensions are
not the effective active crop. The direct/legacy profiles require the
selected declaration and curve to be unambiguous. Do not generalize to
other models or MakerNote modes without physical evidence.

All ten actual public CC0 inputs (six new plus D2H, 1 J2, D3 and D500
historical regressions) were fetched with verified SHA-256 and decoded
again on this combined source. Independent [scalar v3](../bench/nef_scalar_native_oracle_v3.cpp)
complete code arrays, deterministic direct curves and separately computed
dither arrays match their pinned expected digests. Both live pinned
LibRaw 0.22.3 and 0.23 snapshot outputs match direct arrays byte-for-byte;
Rawler's different dither output matches the complete informational dither
array, not the native default. The four regressions also match all code,
direct and dither arrays computed by scalar v1/v2. [Ten physical full
proof rows](../bench/evidence/nikon-compressed-v41-native-linux-2027-01-02.tsv):
140/140 guarded ABI and 40/40 complete CLI Vec/mapped finite/unlimited
checks exact. [45 malformed controls](../bench/evidence/nikon-compressed-v41-malformed-linux-2027-01-02.tsv)
on D2Hs, D1X and D70s reject and leave every output sample/canary unchanged.
The optimized scalar synthetic test including the literal displaced
fixture passes; address/undefined sanitizer self-test passes (leak
checking unavailable under the execution environment's tracing).

The standard selected ledger remains **51/242**. The supplemental Nikon
ledger now contains **12 native_exact** rows (ten compressed, two NRW
stored-word); these stages are distinct from the disputed standard
reference consensus. No new speed or cross-platform claim.

### Fail-closed packing declaration checks

The actual D6 reduced-12 and Z 6 reduced-12 files are the direct 0x93 and
first-generation external 0x51 declaration representatives. The frozen
prior V40 runtime (source `567c3b4b7569f0aee4eadf0bf125421a387bbdd0`,
ABI SHA-256 `b11f5a449d4c65614e74708b85ed348acfac997f02be10c5baacabf709ecb502`)
accepted twelve of 24 intentionally ambiguous mutations: valid-first
conflicting and identical duplicates, competing direct/block declarations
on D6, and a Z 6 block aliased to IFD records, at both budgets. The joint
V41 runtime requires the selected flag to be unique, curve absent,
competing block excluded, and block bytes bounded and disjoint from
MakerNote directory tables. All 24 actual malformed controls reject
shape/open/decode without a trap and without changing any output word
or outer canary. Both originals remain exact against independent per-bit
packing extraction and all three live references, plus 28 guarded ABI
and eight full CLI results. [Valid inputs](../bench/evidence/nikon-v41-packing-ambiguity-valid-linux-2027-01-02.tsv)
· [Frozen prior and new mutation results](../bench/evidence/nikon-v41-packing-ambiguity-malformed-linux-2027-01-02.tsv)
· [Reproduction harness](../bench/nef_native_flag_ambiguity.cpp).

Full release Blood suite 129/129, C/C++ ABI 50 symbols and 160 mixed
concurrent-context cases passed on the joint source. Targeted generated
NEF fuzz (seed49, 10 seconds) ran 11,322 cases with zero findings. No
blanket malformed-input or device support guarantee; this is the tested
scope. Historical native-stage timing claims remain unchanged; no timing
conclusion is drawn from correctness-only runs.

## Four actual 14-bit compressed native stages and fail-closed declarations

Four SHA-pinned 14-bit physical samples were independently compared at the
stored deterministic native mosaic stage: D3 and D500 lossless identity
(4630/34, 46-byte recorded curve structure) and D3 and D300 lossy (4420/257,
624-byte regular-grid curve, both actual split row zero). Both pinned
LibRaw direct native arrays match the independent strict scalar oracle
byte-for-byte. Rawler's distinct dithered output separately matches the
complete independently computed dither array. No physical nonzero-split
or other unobserved model claim. [Scalar/reference observations](../bench/evidence/nikon-compressed14-scalar-reference-linux-2027-01-02.tsv).

The original identity14 candidate `ebf2bd5e867a608777937f7a96ae6b87bbfdeaea`
was tested but needed stronger mode declaration guards. Actual mutated
D3 identity14 alternate 4630→4600 and D3/D300 lossy14 flag and model edits
could enter the generic synthetic path. Restrict the selected compressed
14-bit native declaration to the four proven physical profiles (known
model cohort or explicit MakerNote native mode declaration), and require
unique selected flag/curve, correct types, sizes, ranges and nonoverlap.
Generic TEST synthetic cases without a native declaration and ordinary
packed14 are distinct, regression-tested paths; unknown explicit 14-bit
models remain unsupported pending proof. [Six actual altered-declaration
observations](../bench/evidence/nikon-compressed14-alternate-declarations-linux-2027-01-02.tsv).

### Runtime identity and actual evidence after cloud resets

The original corrected historical source/runtime test `043a513e536683da8d832d8c43d34893db154ee2`
passed four actual14 and ten actual12 full native comparisons (196 guarded
ABI, 56 CLI, 133 targeted malformed/finite checks), release129/129 and
full C/C++ suite. The cloud reset interrupted preservation of that exact
source commit before archive. The reconstructed source
`f1ec571b05ba97e97ab8b852ea1aba2f5984091c` rebuilt with the same Blood0.0.28,
LLVM19, native release configuration to **byte-identical** runtime and CLI:

- ABI SHA-256: `b5ab6106309fdaa0d4d99c242583002b1d4bc34f3176884c771dafed1e3fbdbd`
- CLI SHA-256: `21399ff9035fee640a55a74487f9c1b3f89ea092677babc58286263e0878562f`

Actual rebuilt release129/129, full C/C++ suite and 50 required ABI exports
again passed; C suite rebuilt the same library SHA; scalar v3 synthetic
selftest passed. Two newly re-fetched inputs, D3 and D500 identity14, also
repeated their full byte comparisons with independent scalar direct and
dither arrays, both pinned LibRaw direct native arrays and Rawler dither,
28 guarded ABI/8 CLI/42 malformed and two alternate-declaration controls,
all exact or rejected as specified. No fresh physical run of the remaining
D3/D300 lossy14 or ten prior12 is claimed after the second cloud reset.
They retain the **actual historical test** on the byte-identical runtime,
not an inferred or fabricated new execution.

[Historical four native checks](../bench/evidence/nikon-compressed14-native-pre-reset-linux-2027-01-02.tsv)
· [Fresh two replays](../bench/evidence/nikon-compressed14-fresh-two-linux-2027-01-02.tsv)
· [Joined artifact-equivalence provenance](../bench/evidence/nikon-compressed14-native-linux-2027-01-02.tsv).
Physical evidence records exact input SHA, output FNV and SHA, measured
stage and runtime hash. The reconstructed tested commit is in the current
history; no absent historical commit is substituted as current ancestry.
Some original console logs were lost in reset; the numerical observation
records distinguish recovered historical results and the two fresh results.
No new timing/peak-memory comparison, 14-bit nonzero-split proof or full
model/metadata/platform readiness claim. Standard Nikon consensus remains
51/242; the supplemental ledger now has sixteen exact stages (fourteen
compressed deterministic and two NRW stored-word), not added to standard.

### Combined Canon/Nikon review-source rebuild

The combined first-review source `b47e707ea8aee63b46fe3a5669cb9f758381ba09`
merges the reconstructed tested runtime with Canon supplemental evidence
without changing the decoder, public headers, workspace/build scripts or
native tests relative to `f1ec571`. A fresh actual build on the merged
source reproduced both exact ABI and CLI SHA-256 values above. Full release
129/129 (four generated DNG and 35 TIFF fixtures), full C/C++ suite and
50/50 ABI symbols passed; targeted generated NEF fuzz seed50, five seconds,
5,553 cases and zero findings. [Combined review gates](../bench/evidence/canon-nikon-first-review-gates-linux-2027-01-02.tsv).
The physical replay provenance above remains unchanged; this rebuild did
not re-fetch or make a new run of all physical inputs. Remote CI and
platform-specific validation remain required.

## Nikon Scan nonmosaic native RGB

In the next independent Nikon milestone, Coolscan IV ED and V ED exact
physical outputs are exposed as stored output-referred, interleaved RGB
(native 8- or 16-bit codes, three stored components), not sensor CFA,
demosaiced pixels, scaled color4 or infrared. Only the two demonstrated
physical profiles are accepted. See [scanner reference and implementation
proof](NIKON_SCAN_REFERENCE.md) for independent full-raster comparisons,
actual metadata-absence guards, finite memory, 132/132 release tests and
ABI50. The Nikon supplemental ledger is now eighteen separate native
exact stages; the standard ledger remains 51/242. No ICC transform,
broad scan-size, comparative speed or platform/device claim.

### Three further physical Nikon 12-bit type-1 direct entropy profiles

The exact SHA-pinned D70, D40 and D50 inputs were independently observed
as stored 3040×2014×1, 12-bit big-endian TIFF/MakerNote 2/16 with unique
SHORT native flag1, selected type7 0x96 curve `4410` count683, length1412B.
The alternate 0x8c metadata is distinct and not silently selected.
Candidate `ce8eb2a13cde2c79f481e8fddc2f4d2c26b52ed6` accepts only the
three observed model/geometry/declaration profiles and rejects conflicting
verified direct-model or explicit type1 declarations in the selected
compressed12 entropy path; ordinary packed paths are unaffected.

All three actual full native direct arrays match the independent strict
scalar v3 and both live pinned LibRaw 0.22.3 and snapshot202611 references
byte-for-byte. Independent dither FNV matches the recorded Rawler FNV
for each; Rawler was **not freshly run**. No standard consensus promotion.
[Scalar observations](../bench/evidence/nikon-direct-first3-scalar-reference-linux-2027-01-02.tsv)
· [Candidate physical proof](../bench/evidence/nikon-direct-first3-native-linux-2027-01-02.tsv).
42 guarded ABI and 12 CLI exact; 69 focused malformed guards, including
metadata shape/open/decode rejection without trap or writes; shortened
entropy error discards output and preserves outer canaries. Full Blood
release132/132, full C/C++ and 50 required ABI exports pass; rebuilt shared
library SHA unchanged (`046facf1444c4e5ca2fffc401a9040da338a3b5f51e6e5b9a3dda6108fd55295`),
CLI SHA `47d1ef77f42fd20af420e8b72789b3b0f90147b55296370ee9f1e74c8a0acdb9`.
Prior generic/synthetic 12/14, packed and scanner controls were included;
no fresh physical test of earlier modes in this particular run, no speed
or broad model coverage claim. Supplemental Nikon stages now 21 (17
compressed, two NRW stored-word, two scanner RGB); standard remains51/242.

### D40X and D3000 stored-height physical native stages

The two SHA-pinned 12-bit type-1 profiles use the observed 3904×2616
stored mosaic and 3900×2613 active reference dimensions. A strict scalar
oracle retains all stored rows. Both pinned live LibRaw default decodes
agree through the first 2613 rows and leave the remaining 11712 samples
zero, whereas the stored scalar samples are all nonzero. An independent
diagnostic explicitly sets only LibRaw's public height to raw_height
before unpack; both versions then match every stored sample exactly.
The scalar dither FNV matches recorded Rawler only; no fresh Rawler run.
No implicit crop, padding or ordinary consensus promotion.

[Actual proof](../bench/evidence/nikon-direct-next-two-native-linux-2027-01-02.tsv)
· [Full release gates](../bench/evidence/nikon-direct-next-two-gates-linux-2027-01-02.tsv).
Source 98017050f642f5a47e86f8543c5e3899ca7e330d; 28/28 guarded ABI,
8/8 CLI, 46/46 malformed, 132/132 Blood release, full C/C++ consumers
and 50/50 required exports. No comparative speed or wider model claim.
Supplemental Nikon stages: 23 (19 compressed, two NRW, two scanner);
standard consensus remains 51/242.

### D60 and D2Xs direct native profiles

The two physical SHA-pinned inputs match the independently decoded
full deterministic native CFA and both live pinned LibRaw direct
arrays. D60 has the same 3904×2616 stored-versus-3900×2613 active
difference as D40X/D3000; its explicit stored-height diagnostic
matches every sample, while default LibRaw leaves the last
11712 samples zero. D2Xs is 4320×2868 stored, 4312×2868 active;
both default LibRaw outputs match the full stored scalar. Separate
scalar dither FNVs match recorded Rawler only (not a fresh run).
No standard-consensus promotion.

[Physical evidence](../bench/evidence/nikon-direct-final-two-native-linux-2027-01-02.tsv)
· [Full gates](../bench/evidence/nikon-direct-final-two-gates-linux-2027-01-02.tsv).
Source dfb2d3dd0729fe694ed03fa5115f8d9e45758b3c: 28/28 physical ABI,
8/8 CLI, 46/46 guards, 132/132 release, complete C/C++ and 50 required
ABI symbols passed. No timing claim. Supplemental Nikon stages: 25
(21 compressed, two NRW, two scanner); standard consensus 51/242.

### D80 direct native profile and type-1 queue closure

The SHA-pinned D80 3904×2616 stored mosaic is independently scalar-exact
and byte-identical to both pinned live LibRaw versions with the explicit
stored-height diagnostic. The ordinary LibRaw 3900×2613 active-height
output agrees through 2613 rows but leaves the final 11712 native
nonzero samples zero. The separate scalar dither matches recorded Rawler
FNV only, not a fresh Rawler run. All 12 manifest-listed Nikon type-1
lossy profiles now have separately verified native-stage pixel proof.
This does not imply full camera/model, calibration or performance coverage.

[Physical evidence](../bench/evidence/nikon-direct-d80-native-linux-2027-01-02.tsv)
· [Full gates](../bench/evidence/nikon-direct-d80-gates-linux-2027-01-02.tsv).
Source 024de2f80b0ea46f554ae2dc2ee02585d300ce9e, 14/14 ABI,
4/4 CLI, 23/23 malformed checks, 132/132 release, full C/C++ and
50 ABI exports. Supplemental Nikon stages: 26 (22 compressed,
two NRW, two scanner), 51/242 ordinary standard consensus.

### First three 12-bit type-2 interpolated native profiles

Nikon 1 S1 physical LE MakerNote 2/17, flag4, interpolated table
4420/257/624 and split0, stored3948×2604. Both live pinned LibRaw
versions match the independent strict scalar full stored-height
diagnostic; default active height2602 matches the prefix but leaves
7896 native nonzero words zero. Scalar dither matches recorded
RawSpeed only (recorded Rawler error, not run live).
D300 and D300S physical BE 2/16, flag4, same table and split0,
4352×2868; both pinned default LibRaw full arrays equal scalar;
separate dither matches recorded Rawler/RawSpeed only.
The old generic path already decoded D300/S native pixels exactly;
S1 previously rejected its MakerNote version. Narrow declared
profile validation prevents contradictory declarations/fallbacks.
Audit of prior 51 ordinary and 26 supplemental rows found no
previously proven 4352×2868 flag4 12-bit conflicting mode; D5000
and D90 are unverified, intentionally fail closed in this scope
pending actual evidence. Prior comp1 and 14-bit profiles unchanged;
no fresh physical replay of those earlier rows is claimed.

[Physical evidence](../bench/evidence/nikon-interp-first-three-native-linux-2027-01-02.tsv)
· [Complete gates](../bench/evidence/nikon-interp-first-three-gates-linux-2027-01-02.tsv).
Source f1f3f081161e95a4e0a7059a7addcbfb12dc7b68: 42/42 ABI, 12/12 CLI,
69/69 guarded malformed, 132/132 release, full C/C++ and 50 ABI
exports. S1 white balance not present in this API observation; no
metadata promotion or speed claim. Nikon standard 51/242 with
29 separate native exact stages (25 compressed, two NRW, two scanner).

### D5000 physical nonzero split and D90 no-split stage

D5000 and D90 SHA-pinned physical BE MakerNote 2/16, unique flag4 and
4420 interpolated curve count257/624 bytes, stored4352×2868. D5000
switches Huffman table at row1037; D90 split0. Both full stored native
references were reproduced twice with the independent strict scalar
and both live pinned LibRaw versions. Earlier reference-only triage is
retained. The candidate enforces the observed physical declarations
and a bounded per-image D5000 split row, separately tested with
24 synthetic split/precision/endian combinations and literal
strict-domain boundary tests. D90 rejects unexpected nonzero split.
No other physical split-row or all-model coverage is inferred.

Actual [one-shot GitHub proof run](https://github.com/0xSevenF/LamaRaw/actions/runs/53306105585)
at tested source 8d14bb594c0fdc99780fea03d7e8a1df12e47f60:
133/133 release tests, full C/C++ and 50 ABI exports, both SHA-pinned
CC0 inputs fetched in ephemeral runner temp only, 8/8 full native CLI
rasters exact SHA/FNV (Vec/mapped; finite/unlimited), 28/28 guarded
ABI and 48/48 malformed/finite controls (25 D5000, 23 D90).
The current full digests match the earlier independent references,
not a new live LibRaw timing or metadata claim. WB was absent in the
API observation; no metadata promotion. The local scalar passed
optimized and ASan/UBSan testing; LeakSanitizer unsupported.
[Numeric evidence](../bench/evidence/nikon-split-d5000-d90-physical-ci-2027-01-02.tsv).
The opt-in bench/verify_nef_split_physical.sh repeats these two physical
checks; it downloads public pinned inputs once each to temp with
45-second gaps and no retries or artifacts. It is not automatic CI on
main. 31 supplemental native exact stages (27 compressed, two NRW, two
scanner); standard consensus remains 51/242.

### D3100, D700 and D3S generic interpolated-mode structure hardening

Three actual input SHA pins, BE MakerNote 2/16 flag4, interpolated
4420/257/624 split0; D3100 stored4672×3084, D700/D3S stored4288×2844.
The independent strict scalar and both pinned live LibRaw default
full-raster native arrays agree byte-for-byte. Baseline generic
decoder already produced exact native pixels, but all three
accepted two malformed duplicate-selected-record cases (valid-first
duplicate curve and conflicting mode flag). Six actual false accepts
were observed. Extend existing unique selected curve, optional
native mode uniqueness, and curve/IFD disjointness guards to generic
recognized original entropy layouts; a required flag remains only
for the already scoped physical modes. No extra model allowlist,
valid-split restriction or comp1/precision change. Prior D3 generic
and packed paths are retained by source audit, not a claim of fresh
physical cohort replay.

[Physical evidence](../bench/evidence/nikon-interp-generic-three-native-linux-2027-01-02.tsv)
· [Full gates](../bench/evidence/nikon-interp-generic-three-gates-linux-2027-01-02.tsv).
Original tested source 995a58ec67e496da5a5e41fa42a9306dd336889d,
content-identical transported test ancestor
9aaa23d9f0d69d4e62cd26c686379964f2e7079c validated by the provenance map.
42/42 guarded ABI, 12/12 CLI, 45/45 structural/finite rejects,
all six formerly accepted cases rejected without writes/traps.
133/133 release, full C/C++ and 50 ABI exports; C rebuild exact
same ABI artifact. Recorded-only dither matches separate references,
not a live Rawler or timing/metadata claim. Standard 51/242, 34
supplemental native exact (30 compressed, two NRW, two scanner).

### Nikon 1 V2, 1 AW1 and Df shared modern 12-bit declarations

V2/AW1 exact physical inputs use LE MakerNote 2/17, selected flag4,
4420/257/624, split0, stored4620×3084 with rows_per_strip3086. Both
pinned live LibRaw explicit stored-height diagnostics match the strict
independent scalar full bytes; default active4620×3082 matches the
first 3082 rows but leaves the final two rows zero. Df uses BE 2/17,
same selected table/flag/split, stored4992×3292: both pinned default
LibRaw and scalar full stored arrays exact. Separately computed dither
matches recorded reference only. Baseline rejected 2/17 declarations.

Support the two verified endian/geometry declarations with existing
structural bounds, uniquely selected type7 curve and flag, valid curve
length/version and split0; no per-model allowlist, no incompatible
original-note fallback. Reject malformed note/strip geometry and tag
ambiguity. Existing S1/J2/14-bit profiles, ordinary uncompressed,
and prior mode guards remain distinct; no previous physical replay
claimed. Untested J3/D4 same-size cases not promoted.

[Physical evidence](../bench/evidence/nikon-interp-modern-three-native-linux-2027-01-02.tsv)
· [Full gates](../bench/evidence/nikon-interp-modern-three-gates-linux-2027-01-02.tsv).
Original tested source b64c74bee29a8dc39eb9cf77d8239bdd8391e8c2,
content-identical transported test ancestor aa789252eb0896c5810ddec9f40fdc9a5dada685.
42/42 guarded ABI, 12/12 CLI, 72/72 malformed/finite, 133/133 release,
full C/C++ and 50 ABI exports. No metadata or timing promotion.
Standard 51/242, 37 supplemental native exact (33 compressed, two
NRW, two scanner).

### Nikon 1 J3, D4 and D7000 native stage and BE note compatibility

J3 actual LE2/17 flag4, 4420/257/624 split0 stored4620×3084,
rows_per_strip3086, scalar and both pinned live LibRaw explicit
stored-height arrays exact. Default active rows3082 exact prefix,
last two rows 9195/9240 nonzero versus zero. D7000 BE2/16 flag4
same curve/split0 stored4992×3280, both pinned default references
and scalar full exact. Both J3 and D7000 were already exact on the
baseline. D4 BE2/16 same table/split0 stored4992×3292; both
pinned default full reference arrays match scalar. Baseline
rejected this original note version in the verified BE geometry.
Recognize both observed BE2/16 and BE2/17 declarations for that
geometry, retaining exact required type7, flag/table/split/bounds.
A malformed type1 changed the initial candidate into generic
fallback; the final geometry-scoped guard now rejects it before
writing. LE4620 original-note fallback remains rejected.
Dedicated compatible BE note-switch positives (not new physical
samples) verify full bytes and canaries in both directions; the
retained prior Df physical file was also SHA-verified and replayed
exactly. No model whitelist, no other old physical replay claimed.

[Actual three](../bench/evidence/nikon-interp-j3-d4-d7000-native-linux-2027-01-02.tsv)
· [Full gates](../bench/evidence/nikon-interp-j3-d4-d7000-gates-linux-2027-01-02.tsv)
· [Retained Df regression](../bench/evidence/nikon-interp-df-retained-regression-linux-2027-01-02.tsv).
Original tested source 500c5a43c86c80f38f363529415b15723b509b2f,
content-identical transported ancestor bc4e2ec099333b6d0fb18446df2fe721dd4b67f6.
New three: 42/42 physical ABI, 12/12 full byte CLI, 63/63 negative
controls plus one compatible BE note positive. Prior Df:
14/14 ABI, 4/4 CLI, 24/24 negatives, reverse BE note compatible
positive. 133/133 release, full C/C++ and 50 required exports.
Standard 51/242, 40 supplemental native exact (36 compressed, two
NRW, two scanner). No speed/metadata/all-mode claim.

### Generic bounded modern 4420 and D6 nominal12/coded10 physical proof

D4S and D500 exact physical inputs: LE MakerNote2/17, selected
flag4 4420/257/624 split0, single bounded strip, stored4936×3288 and
5600×3728. Both pinned live LibRaw default full stored references
agree with strict scalar. The earlier decoder rejected the modern
declarations. Implement the common 4420 path by validated Nikon
structure, nominal12, even bounded geometry, typed Note7 and unique
flag/table, same-endian bounded disjoint IFD/curve and supported
split0 rather than adding per-model geometry allowlists. Six varied
unknown-model synthetic geometries/endian with independent literal
codes and 30 bad structures test this mechanism; no claim every
untested modern RAW is supported.

D6 actual LE2/17 same flag4, 4440/257/624 split0, stored5584×3728.
Nominal TIFF/API/output is 12-bit; the entropy decoder's quarter
domain is 1024 (10 coded bits), with tree0, verified strict boundary
1023→4092 and predictor/out-of-domain/truncated rejection. Keep the
4440 path narrowly scoped to the observed LE declaration/geometry;
unsupported original-note 4440 remains distinct. Do not report
D6 as a nominal 10-bit RAW. Actual full stored outputs match both
previous independently run pinned LibRaw references.

[Actual GitHub physical proof](https://github.com/0xSevenF/LamaRaw/actions/runs/53310877554)
tested cfa3c973873d7a27147dbdae1d9322f7cdada81f: 135/135 release,
full C/C++ and all50 ABI symbols. All three exact SHA-pinned CC0
inputs were downloaded once in runner temp, fresh strict scalar
full stored SHA/FNV matched earlier independently observed both
pinned live LibRaw digests, 12/12 full CLI comparisons (Vec/mapped,
unlimited/finite), 42/42 guarded ABI (nominal12), 74/74 negative
guards (24 D4S,26 D6,24 D500). Fresh scalar dither hashes separately
match recorded-only references; no new live Rawler/RawSpeed or
performance claim. [Numeric evidence](../bench/evidence/nikon-modern-d4s-d6-d500-physical-ci-2027-01-02.tsv).
Opt-in proof driver bench/verify_nef_modern_physical.sh does not
run automatically on main, does not upload samples, and checks
actual coded-domain logs. Standard 51/242, 43 additional native
exact stages (39 compressed, two NRW, two scanner).

### V3, D750 and D7500: unchanged generic modern decoder evidence

Three additional physical SHA-pinned LE2/17 4420/257/624 flag4 split0
inputs are already exact and guarded on the existing verified generic
modern path, with no decoder/source changes. V3 stored5248×3504
rows_per_strip3506, strict scalar and both pinned live LibRaw explicit
stored height exact; default active3502 rows exact prefix, final
10496 native nonzero words vs default zero. D750 stored6032×4032
and D7500 stored5600×3728 match both pinned live default full stored
references and independent strict scalar. Separate dither matches
recorded reference only, no live Rawler or RawSpeed claim.

[Physical evidence](../bench/evidence/nikon-interp-v3-d750-d7500-native-linux-2027-01-02.tsv)
· [Full gates](../bench/evidence/nikon-interp-v3-d750-d7500-gates-linux-2027-01-02.tsv).
Existing source 19eb61497d4c82fec79b6c8c4c8ac010b2737aa8, no source
change. 42/42 guarded ABI, 12/12 full-byte CLI, 72/72 modern malformed
and finite controls passed. 135/135 release, full C/C++ and 50 exports;
runtime identical to prior verified source tree and local build.
No prior cohort physical replay, broad support, metadata or speed
claim. Standard 51/242, 46 native exact (42 compressed, two NRW,
two scanner).

### D3300, 1 J4 and D7100: unchanged modern structure

Three further actual SHA-pinned LE2/17 flag4 4420/257/624 split0
physical inputs on the existing decoder. D3300 stored6016×4016,
D7100 stored6036×4020: both pinned live default LibRaw and strict
scalar full native bytes exact. 1 J4 stored5248×3504 with rows3506:
strict full all 18,388,992 words exact both pinned explicit
stored-height LibRaw. Default active3502 rows prefix exact,
final10496 native nonzero samples vs reference zero; no J1-like
incomplete entropy. Do not infer another Nikon 1 model's crop.
Separate dither recorded-only; J4 matches recorded RawSpeed
(Rawler recorded error), not live dither reference.

[Observed physical numeric summary](../bench/evidence/nikon-interp-d3300-j4-d7100-native-linux-2027-01-02.tsv)
· [Observed gates](../bench/evidence/nikon-interp-d3300-j4-d7100-gates-linux-2027-01-02.tsv).
Actual unchanged source 6504553b95d54ba00585ce93d963d021ffac0ac4,
42/42 ABI, 12/12 CLI, 72/72 malformed/finite, 135/135 release,
full C/C++ and 50 ABI exports. The transient local files and raw
test logs were lost in a subsequent cloud reset; the numerical
summary records contemporaneously reported actual measurements,
not a new replay. No source change, broader metadata or timing claim.
Standard 51/242, 49 separate native exact (45 compressed, two NRW,
two scanner).

### Z 6: distinct modern settings declaration, nominal12/coded10

The selected SHA-pinned LE2/17 Z 6 6064×4040 nominal12 file uses a
24-byte MakerNote settings entry 0x0051, magic 01000400, native
compression flag4 at offset+10 and nominal bits12 at +16. An
unrelated nested 0x0093 is not the compression selector. Require
the unique typed settings declaration with validated length/version,
no conflicting selected SHORT, bounded disjoint note/IFD and
4440/257/624 split0 curve. Preserve distinct existing ordinary
packed/lossless and prior modern paths. Native output remains u16
nominal12; entropy domain is 1024 (10 coded bits). No generalized
other-model 0x0051/4440 claim.

[Actual one-shot GitHub physical proof](https://github.com/0xSevenF/LamaRaw/actions/runs/53313936754)
tested a18bab4e7f336f9123cb5057b2f59b9b0c504fcd: 136/136 release,
full C/C++ plus 50 ABI symbols. Fresh scalar actual domain1024,
24,498,560 samples, entropy used132538863/132538864 bits, code
min249/max1023, no below/above-domain values. Native full SHA/FNV
exact previously independently measured both live pinned LibRaw
default full stored-stage; four CLI bounded/unlimited and mapped/Vec,
14 guarded ABI nominal12 and 33 malformed/finite tests all pass.
Separate dither matches recorded-only FNV and prior scalar SHA;
no fresh live Rawler/RawSpeed or performance claim.
[Numeric evidence](../bench/evidence/nikon-z6-settings-physical-ci-2027-01-02.tsv).
Opt-in physical script bench/verify_nef_z6_physical.sh downloads
one exact public CC0 input to runner temp, no artifacts or pixels
published; one-shot workflow retained in test ancestry, not
automatic main CI. 51/242 standard +50 separate native exact
(46 compressed, two NRW, two scanner).
