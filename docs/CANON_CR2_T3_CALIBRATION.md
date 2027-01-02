# Canon EOS Rebel T3 native ColorData calibration proof

The historical public source `e8c6f3f5ea05fea9d74b18598150551c449e7958`
correctly decodes this full-resolution mosaic but did not recognize its
recorded ColorData layout. See [the full physical CR2 proof](CANON_CR2_ORDINARY_BATCH.md).
The exact tested source candidate is
`de1a6f622fdb6610f0bca4145132e7a25700cce2` on that public base; this is not a
claim about a newer private/combined checkout.

The CC0 fixture SHA-256 is
`8106f288e22ca0510b2ebe36e58833afbf847db92e9e1ec6f651605bac0beb24`
(15,816,830 bytes), manifest line 291. Its independent classic TIFF/CR2
MakerNote inspection finds ColorData tag 0x4001 type 3, 1346 16-bit words,
subversion 9. The pinned live LibRaw 0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` and 0.23 snapshot
`42f89c165763272a5482a254c446337f8048e0df` native MakerNote outputs agree.
The independently observed file words are:

| field | zero-based word offsets | exact recorded values |
|---|---|---|
| as-shot WB RGGB | 63–66 | 2024 / 1024 / 1024 / 1780 |
| black RGGB | 719–722 | 2047 / 2047 / 2047 / 2048 |
| normal white | 723 | 14582 |
| specular white | 724 | 15094 |

The new branch selects only this exact count/subversion pair in the
existing type-3 ColorData parser, uses the observed native black and white
word positions, and retains the existing WB position, range, size, gain
and white-above-black guards. No new camera model, file-size heuristic,
effective defaults, crop policy, ABI or decode kernel were added. It does
not substitute LibRaw's effective maximum (13584) or effective black
estimate (2047) for the recorded four native black values and specular
white. The source now gives callers the native values it previously left
absent or filled with the coded-white fallback.

## Correctness

Full raw shape 4352×2874×1, 14-bit RGGB, FNV-1a `b51e0a5b73ce9ac3`, and
packed u16 LE SHA-256
`f74a82b3957e7e741d6844fb5e89530c68bd58c8caf4886784a8c2386a4f0f17`
are unchanged. Both CLI Vec/finite and seven C ABI output modes were
checked against the actual independent full reference bytes for the T3
and six other classic CR2 control files. All repeated raster hashes and
bytes were exact, with output canaries preserved and zero Blood runtime
traps. Only T3's native WB, black and white fields changed; every other
queried metadata field for the T3 and complete queried metadata dictionaries
for the six controls were unchanged. Native crop remains 72/23/4272/2848,
with no optical mask. The source-specific row-by-row evidence is in
[`canon-cr2-t3-calibration-linux-2027-01-01.tsv`](../bench/evidence/canon-cr2-t3-calibration-linux-2027-01-01.tsv).

The existing independent C consumer now tests 14 explicit ColorData
layouts, including this pair. It appends synthetic metadata independently
of the valid mosaic payload and writes intentionally distinct synthetic
WB, black and white values (not the physical file values), asserting
exact decoded metadata. Wrong version, length, type, out-of-bounds offset,
one-byte-truncated record, zero gain, and contradictory white below black
all abstain from native WB and report no runtime trap. This preserves the
strict layout gate.

Linux x86-64, Blood 0.0.28 `BLOOD_CPU=native --release --opt 3 --lto thin`,
Clang/Lld 19.1.7. `blood check` and `sh scripts/test_all.sh 5` with restored
libtiff 4.7.0 development/tool packages passed: 101/101 release, importer
golden fixture and generated TIFF/DNG fixtures, all C consumers, all 40
ABI symbols, and 18,246 mutation cases across general plus eight format
fuzz suites, zero findings. No Windows, macOS, Android or iOS runtime
claim from this isolated Linux proof. No source RAW, original filename,
raw dump or private application files are committed.
