# Panasonic RW2 / Leica RWL — strict V4 subset

Only the Panasonic 12-bit V4 delta packet layout (compression 34316,
raw-format tag 0x2d = 4) with little-endian IIU magic, explicit 2x2 Bayer CFA,
width divisible by 14, tag 0x118 raw offset and complete stored 16 KiB chunks
through EOF is accepted. The final group may contain fewer valid packets.
This is not full Panasonic or Leica support. No physical Leica RWL has been
tested. V2/V3/V5/V6/V7/V8 and legacy containers are not decoded by this path.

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
White tags 0x0e/0x0f/0x10 are all 4095. As-shot RGB 0x24/0x25/0x26
are 607/256/416, consistent with live LibRaw cam_mul. The four-slot ABI
repeats a single recorded green. The native aspect crop 0x2f..0x32
(top/left/bottom/right) is [440,8,3024,4600], so [left,top,width,height]
is [8,440,4592,2584], matching LibRaw raw_inset_crops[0], distinct from
the LibRaw adjusted 4608x3464 active size. BGGR matches each reference.
Invalid or missing calibration tags result in omission or a coded white
ceiling, not guessed channels or crop. `bench/rw2_metadata_check.c` checks
the physical file via ABI. No complete calibration, black-level or
camera-mode parity claim.

The Windows independent C test generates four Bayer phases, full and short
final groups, zero/late seed, shift-0/4 and predictor overflow-above-white
cases. Both byte/typed paths, finite/unlimited budgets, and malformed
container and calibration tags pass. Native rotation, 1,200 mutations
and canaries are tested separately. Only public sample hash and synthetic
fixture generator are tracked, no sample pixels in Git.
