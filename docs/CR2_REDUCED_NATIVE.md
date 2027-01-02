# Explicit native Canon reduced RAW groups (candidate)

This opt-in API decodes the original coded Y/chroma groups of
supported reduced CR2 lossless JPEG, without RGB conversion,
chroma interpolation, white-balance or demosaicing. It does not
reinterpret the samples as a Bayer mosaic or a fictional integer
components-per-pixel raster. The ordinary CR2 implementation
and ordinary C ABI are unchanged: the entire original CR2 source
file is preserved as a byte-identical prefix and new code is
appended. All four tested reduced physical files remain rejected
by the ordinary mosaic query.

Blood: inspect_reduced_native, decode_reduced_native_into.
C ABI-1 additive versioned: lamaraw_cr2_reduced_memory_info_v1 and
lamaraw_decode_cr2_reduced_memory_u16_v1. The shape output is
fourteen uint64_t words:

| Word | Meaning |
| ---: | --- |
| 0 | Native raster width (luma columns) |
| 1 | Native raster height (luma rows) |
| 2 | Lossless JPEG SOF scan width |
| 3 | Lossless JPEG SOF scan height |
| 4 | Coded precision (15) |
| 5 | Group width (2) |
| 6 | Group height (1 or 2) |
| 7 | Words per group (4 or 6) |
| 8 | Exact total packed uint16_t sample count |
| 9 | Recorded raw IFD width, 0 absent |
| 10 | Recorded raw IFD height, 0 absent |
| 11 | Independently observed LibRaw-normalized diagnostic width, 0 unknown |
| 12 | Independently observed LibRaw-normalized diagnostic height, 0 unknown |
| 13 | Layout code 1 = 4:2:2, 2 = 4:2:0 |

The packed output is row-major groups of native-endian u16 words:
4:2:2 = [Y0,Y1,Cb,Cr], 4:2:0 = [Y00,Y01,Y10,Y11,Cb,Cr]
(row-major 2x2 luma). Chroma is one original coded unsigned
pair per block, not a replicated or interpolated value. The
coded values are range checked, 0..32767. No CFA, black, WB,
color matrix or developed RGB metadata is inferred. Diagnostic
reference width/height are not camera-recorded active crop:
no implicit crop is applied, and no compatibility crop API is
implemented. The host must allocate word8 samples to get the
full native raster, even where LibRaw's default reference
normalizes width.

The decoder accepts a bounded explicit little-endian CR2 raw
IFD from the CR2 header, in the bounded main IFD chain, with
one positive strip ending at EOF and checked slice metadata.
Three 15-bit SOF3 components with Y sampling2:1 or2:2, Cb/Cr1:1,
canonical component/scan order and predictor1/Pt0, explicit
Huffman tables, no restart. Validate independent scan geometry
and positive slice group widths, exact total groups, any recorded
raw IFD geometry, strip range and exact terminal EOI. No guess
from full-resolution SensorInfo. The scan's predictor rows are
distinct from destination slice placement: in particular the
7D Mark II mRAW SOF is 2736x4104 but the recorded native raster
is 4104x2736. Single-pass serial stuffed-bitreader and prediction
write directly to the packed caller output; no full frame staging
or unstuffed full-input copy. Invalid residuals, stuffing,
truncation, trailing bits and malformed geometry fail closed.
Only the independently exercised physical scope is established;
other Canon reduced modes remain unverified.

Caller must provide valid accessible immutable input and
naturally aligned disjoint output. The explicit raw C pointer
boundary checks null, size multiplication and address overflow,
alignment and disjointness **before** constructing Blood
borrowed slices; invalid ranges return LAMARAW_ERR_INVALID_ARG.
No retained pointer/ownership transfer. Extra shape words and
samples are untouched. Shape is not proof of valid entropy.
On decode failure discard output. Finite context max_memory
counts supplied encoded input, packed output and conservative
16 MiB scratch reservation. Safe-mode native raster dimensions
and actual packed sample count limits apply. Internally serial;
separate contexts may be used concurrently.

## Actual proof (isolated source)

Tested source 1adab351a6537c8d4d164d7044c0fb1869728d84,
public base e8c6f3f5ea05fea9d74b18598150551c449e7958.
Linux x86_64, Blood 0.0.28, Clang/Lld 19.1.7,
BLOOD_CPU=native, BLOOD_THREADS=8, release. Four CC0 source
files were size/SHA-checked before physical tests. Full native
reference arrays independently matched official Rawler0.9.0
direct entropy/slice placement and both pinned LibRaw direct
NO_INTERPOLATE (diagnostic full-width override for 50D/5DII).
No rendered color4_image manifest dispute changes. See
[machine-readable evidence](../bench/evidence/cr2-reduced-native-linux-2027-01-01.tsv)
for exact input/output SHA and physical FNV values.

All four LamaRaw Blood and C ABI consumers matched every word
in the full native output, as well as exact scan/raster shape,
recorded-geometry presence and diagnostic reference geometry.
Finite context budget, short output, extra word guards, safe-mode
max_samples and two independent host-thread contexts passed.
Ordinary mosaic queries rejected these reduced files. For
50D/5DII the full raster is wider than default LibRaw output;
the independent references proved that extra encoded region
with explicit full-width diagnostic before unpack, not by
extrapolation. No support claim for another source tree/platform.

Eight independently encoded small C++ synthetic variants:
4:2:2/4:2:0, equal/unequal slices, recorded/absent IFD shape,
scan/raster geometry difference, distinct Y/chroma Huffman
tables, extrema 0 and32767, exact every word and concurrent
contexts. Explicit malformed tests include hostile counts,
slice divisibility, recorded width, SOF and SOS, raw strip,
unstuffed marker, residual outside range, truncation or
extra entropy. 1024 deterministic mutations returned without
trap and left outer output guards untouched. C raw-pointer
null/overlap/partial overlap/shape overlap/misalignment/range
arithmetic overflow rejected with unchanged storage and no
trap; adjacent disjoint regions in the same allocation decoded
exactly. Blood independent bit-pattern stuffing, truncated code,
invalid residual category and signed predictor extrema tests passed.

Final full Blood release **103/103**, actual physical gate
included; guard allocator targeted tests **2/2** including all
four actual physical rasters; no failure, skip or refusal.
Full Linux scripts/test_c.sh passed and physical separate C++
consumers for all four actual references passed. ABI required
symbol check42, generated C header signatures match manual header.
PowerShell script syntax parsed; no Windows, macOS, mobile
runtime claim. Privacy checks passed. Performance measured
separately; stable target PC and latest integrated source must
still be tested.

To reproduce physical Blood test, set LAMARAW_REDUCED_FIXTURES to
the four independently verified public inputs, named eos50d-mraw,
eos7d2-sraw, eos7d2-mraw and eos5d2-mraw with .cr2 suffix, and
LAMARAW_REDUCED_REFERENCES to independently obtained packed native
full word files (same naming, -rawler-full.u16le for EOS50D/5DII,
-rawler.u16le for 7DII). Verify exact SHA of inputs and references
first. The optional test only runs these actual comparisons when
explicitly supplied; otherwise no actual proof is implied.
The C++ consumer test_cr2_reduced without args runs independent
synthetics and mutation/alias guards; physical args: input,
full reference, native_w, native_h, SOF_w, SOF_h, group_height,
recorded_w, recorded_h, diagnostic_reference_w. No photo or
native pixel file is stored in Git.
