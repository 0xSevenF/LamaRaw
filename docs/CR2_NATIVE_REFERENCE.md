# Physical native CR2 contracts: reduced RAW and Dual Pixel

This documents an independent **reference-only** experiment with
two CC0 public corpus files. No latest LamaRaw candidate run or
new support claim is made. The existing mosaic primary, ordinary
C ABI and rendered color4 disagreement ledger are unchanged.
See [source-only probes](../bench/baselines/cr2-native-reference/README.md)
and [machine-readable observations](../bench/evidence/cr2-native-reference-linux-2027-01-01.tsv).

## EOS 50D mRAW: encoded raster versus effective reference width

Input 13,124,350 bytes SHA-256
278f80205ffadb850d2538bd3544f70365b59eed59e8233f9f9667c33b03a729.
The CR2 header raw IFD offset is 44338. The raw IFD contains no
width or height tags; its single strip begins at 3,838,268 and
is 9,286,082 bytes long. Canon slice tag C640 = [7,1254,1254]
corresponds to eight 418-pixel-wide vertical slices at this
subsampling. SOF3: 3344 x 2178, 15-bit, three components,
Y sampling 2:2 and Cb/Cr 1:1; SOS predictor 1, point transform 0.

A native packed group of six unsigned coded samples represents a
2x2 block: Y(top-left), Y(top-right), Y(bottom-left),
Y(bottom-right), Cb, Cr. Chroma is the single sampled pair for
that block, with coded midpoint 8192 in the LibRaw diagnostic
representation. These are not RGB pixels, Bayer CFA, or newly
interpolated chroma. Native storage emits row-major blocks, u16
little-endian. Validate even raster dimensions and slice widths,
exact total groups and strip bounds before writes.

The full encoded raster is 3344x2178, 1,820,808 groups,
10,924,848 words, 21,849,696 bytes, FNV f55c56a5deb86c24 and
SHA-256 66271b1b28da67f5e811300ff16dd08a28c826ce1d57d3311dc2535cd9844978.
Rawler 0.9.0 through its public native entropy stage and both
pinned LibRaw versions (NO_INTERPOLATE and explicit diagnostic
width override before unpack) agree byte-for-byte.

Normal LibRaw declares raw width3344 and effective width3272 at
open, then exposes effective native 3272x2178 at unpack. This
matches its explicit Canon 15-bit width3344->3272 policy in
src/metadata/identify.cpp (not a recorded crop tag). Taking an
explicit right-72-column crop of the independently decoded native
full raster matches normal LibRaw NO_INTERPOLATE output for all
21,379,248 bytes, FNV b421378bfca378f2 and SHA-256
2c8a89f721ebc3c678515dd4459f7895431a662c838b0f5b347d9dbb04d36025.
The native full geometry and the reference-normalized geometry
must remain separate. No calibrated/camera-recorded crop is
inferred. Neither native comparison changes the four conflicting
rendered color4_image manifest hashes.

## EOS 5D Mark IV Dual Pixel: two nonoverlapping mosaics

Input 61,940,429 bytes SHA-256
85bfec149261ffbae90797e45caae5e204e1e61ac62b92783925b5ee0f267d76.
The CR2 header explicitly points to IFD45830 (primary); the next
IFD45950 is a separate secondary. Each records raster 6880x4544.
The primary raw strip offset 2,899,056 length 30,199,466 ends
exactly at the secondary raw strip offset 33,098,522 length
28,841,907 which ends at EOF. Both SOF3 have 3440x2272,
four 1:1 components, 14-bit precision; SOS predictor1, Pt0;
C640 [1,3440,3440] represents two equal 3440-pixel slices.
No overlap, shared mutable buffer or fallback is implied.

LibRaw 0.22.3 and 0.23 snapshot report raw_count2; explicit
shot_select0 and shot_select1 each return full 6880x4544 mosaic,
effective active margins 136,42 and 6744x4502. Independently
selecting each exact strip and running Rawler's public entropy
decoder with explicit slice placement gives byte-identical full
native output for each of 31,262,720 words (62,525,440 bytes).
Primary FNV f62ee9b96976b2cf agrees with the existing manifest.
Secondary FNV 01cd172c138c0a11 independently confirms the
previously observed distinct secondary. The full SHA values are
in the evidence table. This does not justify treating the
secondary as primary, assuming a left/right calibration, or
claiming reconstructed phase data.

An eventual indexed native API should separately validate exact
IFD role, positive dimensions/length, bounded nonoverlapping
strip ranges, slice counts/geometry, output memory and invalid
index behavior. Preserve the ordinary primary API. The actual
latest LamaRaw indexed candidate must still be built and tested
against both full reference rasters, including guard cases,
before a physical support claim.

## Three further independent physical reduced modes

All use the same explicit packed native Y/chroma stage and
the same pinned independent Rawler 0.9.0 plus both live LibRaw
versions. No LamaRaw candidate run or rendered RGB parity is
claimed by this reference-only follow-up. The 31 rendered
reduced-mode manifest disputes remain unchanged.

* EOS 7D Mark II sRAW: 9,857,862 bytes, SHA-256
  2d86d7af6168af36ac666e462c0bac325884f88c1cb78eebfd4c9c11dcacc116.
  Raw IFD29218 records 2736x1824; single strip offset
  1,684,816 length 8,173,046. SOF3 2736x1824, p15,
  Y2:1/CbCr1:1, predictor1 Pt0. C640 [3,1368,1368]
  means four equal 684-pixel vertical slices. Native groups
  [Y0,Y1,Cb,Cr], 9,980,928 words, 19,961,856 bytes,
  FNV 53503825a9a8cdc6. Both LibRaw native NO_INTERPOLATE
  and direct Rawler agree all bytes, no effective-width crop.
* EOS 7D Mark II mRAW: 14,774,007 bytes SHA-256
  fca673cdec6a65c8fbafc5fd6416e2c9adbc214b86ea2a0db2daea958b70ffd6.
  Raw IFD29218 records 4104x2736 while SOF3 records
  2736x4104, p15, Y2:2/CbCr1:1, predictor1 Pt0. This
  is the source scan geometry versus raster slice placement,
  not an EXIF or output image rotation. Single strip offset
  1,684,128 length 13,089,879. C640 [5,2052,2052] means
  six 684-pixel vertical slices. The full 4104x2736 raster
  packed 2x2 groups yields 16,842,816 words, 33,685,632 bytes,
  FNV 32ab45c29019b527; both LibRaw NO_INTERPOLATE and
  direct Rawler explicit slice reassembly agree all bytes.
* EOS 5D Mark II mRAW: 15,445,115 bytes SHA-256
  acadf73d760b1f311f18f473b859e262ef3ba1513b3360f02675c38dcadba80b.
  Raw IFD44362 has no width/height, single strip offset
  2,957,572 length 12,487,543. SOF3 3872x2574, p15,
  Y2:2/CbCr1:1, predictor1 Pt0. C640 [10,1056,1056]
  means eleven 352-pixel slices. Native full 3872x2574
  has 14,949,792 packed words, 29,899,584 bytes,
  FNV c99688df085c12e6. Both pinned LibRaw NO_INTERPOLATE
  variants with explicit diagnostic width override 3866->3872
  match direct Rawler native full output all bytes. Default
  LibRaw effective width3866 matches an explicit right-six-
  column crop of the full native raster, 14,926,626 words,
  29,853,252 bytes, FNV ccbcb058ba0b4464. The effective width
  is the reference's Canon 15-bit normalization in identify.cpp,
  not a recorded crop. Keep it separate from native encoded geometry.

Full SHA-256 and exact comparisons are in the evidence TSV.
