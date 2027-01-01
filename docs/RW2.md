# Panasonic RW2 / Leica RWL — strict V4 and experimental V5-V7 subsets

The physically exercised Panasonic 12-bit V4 delta packet layout (compression 34316,
raw-format tag 0x2d = 4) with little-endian IIU magic, explicit 2x2 Bayer CFA,
width divisible by 14, tag 0x118 raw offset and complete stored 16 KiB chunks
through EOF is accepted. The final group may contain fewer valid packets.
This is not full Panasonic or Leica support. No physical Leica RWL has been
tested. V5-V7 single-mosaic synthetic-tested subsets are described below; V2/V3/V8 and legacy containers remain unsupported.

The bounded shared classic-IFD reader verifies scalar types/counts, duplicate
mandatory tags, dimensions, raw range and exact stored length before allocating.
The packet kernel reads each rotated 16-byte packet directly; logical words
are individually mapped across the 0x2008 split, including the straddling
packet. There is no derotation copy or second frame. Parallel workers write
disjoint groups of eight chunks into the caller, Vec or demand-zero mapped
buffer; finite-memory calls use one worker. Decoded values above nominal
12-bit white are preserved, not clamped, and zero samples are not interpolated.
The native port retains the original LibRaw/RawSpeed notices.

## Physical sample and reference disagreement

CC0 RawDB `rw2/Panasonic/DMC-GX85/DMC-GX85_ISO_200_4fmt_16x9.RW2`,
SHA-256 `b60c6cf96efba1b21ed21a5517ddbcab2364e7ae1c349b4873226c16050b3c30`,
19,742,720 bytes. The full mosaic is 4816x3464, 16,682,624 samples.
Candidate CLI and mapped output, byte and typed C ABI, LibRaw 0.22.3 and
RAWmakase 0.1.0 all produce FNV-1a `5997db9de817b63f`.
RawSpeed pinned f04002f's normal baseline produces `bc243f56c19a46d2`;
rawler 0.8.0 produces `1de9afcbda318594`. The manifest remains disputed,
and the agreed-evidence ledger is not promoted. Neither disputed hash is
silently treated as an exact pass.

Compared full candidate and default RawSpeed buffers on this actual sample:
385 candidate zeros, 335 changed by RawSpeed, 50 unchanged zero pixels,
zero nonzero-pixel differences. No changes in the last 16 columns.
Candidate maximum 6175; 2,091 samples exceed nominal white 4095. Do not clip.
A local RawSpeed build of the same baseline and pinned source, changing only
`decoder->interpolateBadPixels = false;` immediately after
`decoder->failOnUnknown = false;`, produces `5997db9de817b63f` exactly.
This independently confirms the policy difference on this file; the rawler
disagreement has not been localized in this run. Physical evidence applies
only to the exact named sample and decode policy.

Native IFD black tags 0x1c/0x1d/0x1e are all 128; the V4 convention adds
15, giving 143, as in all four references. Only uniform black is exposed.
Linearity-limit tags 0x0e/0x0f/0x10 are all 4095 on this file; these are not necessarily calibrated saturation. The white accessor exposes the nominal precision ceiling. As-shot RGB 0x24/0x25/0x26
are 607/256/416, consistent with live LibRaw cam_mul. The four-slot ABI
repeats a single recorded green. The native aspect crop 0x2f..0x32
(top/left/bottom/right) is [440,8,3024,4600], so [left,top,width,height]
is [8,440,4592,2584], matching LibRaw raw_inset_crops[0], distinct from
the LibRaw adjusted 4608x3464 active size. BGGR matches each reference.
Invalid or missing calibration tags result in omission; nominal white is a coded
ceiling rather than inferred saturation; channels or crop are not guessed. `bench/rw2_metadata_check.c` checks
the physical file via ABI. No complete calibration, black-level or
camera-mode parity claim.

The Windows independent C test generates four Bayer phases, full and short
final groups, zero/late seed, shift-0/4 and predictor overflow-above-white
cases. Both byte/typed paths, finite/unlimited budgets, and malformed
container and calibration tags pass. Native rotation, 1,200 mutations
and canaries are tested separately. Only public sample hash and synthetic
fixture generator are tracked, no sample pixels in Git.

## Fixed-position predictor optimization and regression

When both seed prefixes are nonzero, the 128-bit packet has fixed symbol
positions. Unrolled interleaved predictor chains decode directly from the
two words; the general path handles zero prefixes. The native optimization
is differential-tested against generic source 462fa879: 1,200 complete
mutated chunks, bit-exact with ASan and UBSan enabled, no canary failures.
For the optional differential test, extract the generic source from this
commit, rename its function to `lamaraw_rw2_decode_chunks_generic`, and
compile both sources with `tests/c/test_rw2_synth.c`,
`-DRW2_NATIVE_ONLY -DRW2_COMPARE_GENERIC`.

The exact optimized source 2ac62cf66 passed 97/97 Blood release tests,
36 required ABI exports, all C/C++ consumers, 2,376 full mutation cases
(without findings), 62 edge cases, 12 serial/parallel properties and
302 further edge mutations on Windows. Android API 28 arm64 cross-build
passed 41 ABI exports, 16 KiB ELF alignment and DNG/CR2 consumer linkage;
shared object SHA-256
`62f3c6b91fb5840900a415950af341edb917ab267a5aadea8b0b3897cb8b74de`.
Android runtime has not been verified. See
[paired benchmark](../bench/BASELINE.md#native-dmc-gx85-v4-rw2-fixed-position-predictors-2027-01-01):
mapped 1.91x exact-output RawSpeed and 29.41x LibRaw on this sample.

## Additional V5/V6/V7 single-mosaic prototypes

Mode 5: 12/14-bit, respectively 10/9 little-endian packed samples per
16-byte packet, complete 16 KiB rotated chunks, one final partial valid
group allowed. Each word maps through the same split independently; no
derotation copy or padding samples. Mode 7: unrotated 14-bit, 9 samples per
16-byte packet, exact packed length. Mode 6: 12/14-bit unrotated reverse
packet fields respectively 14/11 samples per packet, two seed fields,
four/three groups of 2-bit scale and three 8/10-bit residuals. The V6
zero-residual rule is not V4's predictor-preservation rule. Verified
against pinned LibRaw and RawSpeed source semantics, subtracting 15,
lower-clamping and applying their wider predictor-range saturation
convention. Width must be a multiple of samples per packet, V6/V7 height must be a
multiple of 16, compression must be 34316, no trailing payload.
These are conservative synthetic-tested limits, not proven camera support.

Uniform black tags are direct for V5+ (V4 requires +15); WB and crop are
explicit recorded values only. Nominal white is a coded precision ceiling,
not an interpretation of the three linearity-limit tags.
No other format, pixel-shift/multiframe assembly, physical Leica, or
other physical Panasonic mode is verified.

Independent C fixtures cover all five mode/precision combinations, two
geometries (larger fixtures exceed one worker group), full and partial
logical groups within complete stored blocks, nonzero padding bits, zero and late seeds, scales 0/1/2/4,
zero residual, high and low predictors, malformed ranges and finite/unlimited
byte/typed ABI. 1,500 direct mutations pass optimized and ASan/UBSan,
with canaries and bounds. The optional live RawSpeed f04002f direct packet
oracle `bench/rw2_extended_reference.cpp` uses its public decompressor
interfaces on the exact generated fixtures, not its camera database.
All five short synthetic hashes agree:

| V / bits | Geometry | LamaRaw and RawSpeed FNV |
| --- | --- | --- |
| V5 / 12 | 180x16 | dc4a1a0048c59f5f |
| V5 / 14 | 162x16 | a248760823548724 |
| V6 / 12 | 252x16 | bc92607f12c686a7 |
| V6 / 14 | 198x16 | 7363ef188185a5ec |
| V7 / 14 | 162x16 | a248760823548724 |

Compile the reference with the existing pinned external RawSpeed static
library and its include paths; run it on the generated `build/rw2-v*.rw2`
files. Physical coverage remains unverified for all five layouts; these are
synthetic-reference equivalence only.

Regression on exact source 1826ea97ee678bf089f21c7235ad2489a68e991a:
97/97 Blood release tests; 36 required ABI exports; all C/C++ tests and
both V4 and V5-V7 native cases; 2,379 full-suite mutation cases without
findings; 62 edge cases, 12 serial/parallel properties, 300 edge mutations.
The SHA-pinned physical GX85 V4 pixel hash remained exact on CLI mapped,
byte and typed paths; the native metadata oracle passed. All five short
extended synthetic CLI mapped hashes also agreed with the reference.
Android API 28 arm64 cross-build passed 41 ABI exports, 16 KiB ELF alignment
and DNG/CR2 consumer linkage; shared object SHA-256
`a376562e15cd4ffb66276c3f13750fa6a596785ad06daf667bf5ef62e1bd8708`.
Device execution remains unverified.
