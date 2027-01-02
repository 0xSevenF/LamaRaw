# Three additional physically verified Canon CR2 ColorData layouts

Tested source candidate `8a2369ea31149b19c36ca946816bdc57df0847cd` on the
public historical base `e8c6f3f5ea05fea9d74b18598150551c449e7958`.
The [eight physical CR2 proofs](CANON_CR2_ORDINARY_NEXT.md) established
full native raster equality before adding metadata. This change corrects
three exact, independently inspected file-native calibration layouts; it
is not an assertion that later local source lacked them. No raw image
entropy, tile or output algorithm changes, no model/file-size heuristic,
no metadata ABI or broad new mode, no normalization or rendering.

## Exact source words

The three CC0 physical files were matched by full source SHA-256, with
explicit count/type/version in ColorData tag 0x4001, and direct 16-bit word
inspection. Both freshly built pinned live LibRaw versions (0.22.3 and 0.23
snapshot) expose the same native MakerNote fields. Independent direct
file-word extraction checked that WB, black, normal white and specular
white are precisely these source values, and are not borrowed from the
reference's effective output maximum, black estimate, or active margins.

| Camera | ColorData type/count/subversion | WB words 63–66 RGGB | black words RGGB | normal white | specular white |
|---|---|---|---|---|---|
| Rebel T1i | 3 / 1251 / 7 | 2180/1024/1024/1389 | 715–718: 1023/1023/1024/1024 | word719: 14000 | word720: 14512 |
| Rebel T5 | 3 / 1275 / 10 | 2060/1024/1024/1531 | 479–482: 2046/2046/2049/2049 | word483: 14582 | word484: 15094 |
| Rebel T2i | 3 / 1338 / 7 | 1886/1024/1024/2162 | 715–718: 2046/2046/2050/2050 | word719: 14582 | word720: 15094 |

The existing parser now recognizes only these three exact count/version
pairs, using independently confirmed existing word positions and unchanged
size, type, range and validity guards. The existing public white accessor
represents native **specular white** when present. The normal-white word is
recorded separately in the evidence; it is not substituted or conflated
with the specular field. Invalid/unrecognized native records continue to
abstain; the preexisting code-precision fallback is not invented recorded
white. The historical public base had absent black/WB and fallback 16383
for these three, despite already exact raw pixels. The rest of the fields
were unchanged, including CFA and crop.

## Physical and synthetic proof

All eight real CR2 rasters from the previous proof were re-decoded on this
candidate: both CLI Vec and finite output, seven actual C ABI paths each,
including packed bytes, path/typed, borrowed, full strided, finite borrowed,
cropped typed/byte, exact independent full reference bytes, output canaries
and zero Blood traps. The only queried field differences are the three
proven native black, WB and specular white corrections on each of T1i,
T5 and T2i. Entire queried metadata dictionaries are identical for the
five physical controls. No reference hash has changed. See
[`canon-cr2-three-calibration-linux-2027-01-01.tsv`](../bench/evidence/canon-cr2-three-calibration-linux-2027-01-01.tsv)
for exact input/output hashes, before/after fields and source provenance.
All five control files already expose their respective native layouts.

The existing independent C consumer now exercises 16 verified ColorData
layout pairs including all three new count/version pairs, with distinct
synthetic coefficients and exact native-field checks. A separate Blood test
creates each of the three exact record layouts, checks that normal and
specular white are deliberately distinct, and confirms that wrong version,
wrong count, wrong type, bad offset, byte-truncated record, zero WB and
white below black safely abstain. No physical values are hardcoded in the
new decoder branch or synthetic test. `blood check`, release102/102 (no
skips), independent synthetic C consumer and 40 ABI exports passed on the
isolated candidate. Full `sh scripts/test_all.sh 5` passed with the restored
checksum-verified libtiff4.7.0 development/tools: importer golden fixture,
35 generated TIFF/BigTIFF cases and four synthetic DNGs, complete release
102/102, all C consumers, 40 ABI symbols, 13,859 mutations across general and
eight format fuzz runs, zero findings. No Windows, macOS, Android or iOS runtime claim; no full
camera-mode or complete metadata parity claim. Raw files and raster dumps
remain outside Git.
