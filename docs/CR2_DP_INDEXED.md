# Explicit CR2 Dual Pixel native mosaic selection

This additive candidate exposes the strictly checked full-resolution
secondary raw IFD for the observed Canon EOS 5D Mark IV Dual Pixel
storage layout. It does not infer a physical left/right phase role,
or return secondary black, white balance, CFA/calibration from
primary metadata. The existing ordinary CR2 primary, its metadata
and other existing ABI exports are unchanged.

Blood APIs: inspect_mosaic_indexed and decode_mosaic_indexed_into.
The versioned C ABI uses lamaraw_cr2_memory_image_info_v1 and
lamaraw_decode_cr2_memory_image_u16_v1. Five shape words are width,
height, cpp=1, coded bits, and image_count. A single supported
ordinary CR2 mosaic reports image_count=1; a strictly validated
two-plane file reports 2. Index0 preserves primary pixel output.
Index1 is available only for the checked 5D Mark IV storage
structure. A malformed secondary fails the explicit indexed
query, not the ordinary primary API. Shape is not proof of valid
entropy. The caller provides valid immutable input and naturally
aligned disjoint output, with no retained pointers. Extra shape
words/output samples remain untouched. Discard output on decode
error. Finite context limits include borrowed buffers and decoder
scratch; finite scratch selects the existing serial path. Different
contexts can be used on separate host threads as for existing ABI.

The secondary validator requires the nonzero primary IFD designated
by the CR2 header within the bounded main chain; a separate next
IFD, exact same full geometry and raw marker records, unique
required tags and bounded metadata payloads. The observed secondary-
only C6DD short-array record is checked for type, count and bounds
but not interpreted. Two positive adjacent disjoint raw strips
ending at EOF, equal-width two-slice geometry, and matching
14-bit four-component 1:1 predictor-1 point-transform-zero JPEG
frames are required. Arbitrary extra IFDs, alternative layouts,
rendered previews and mRAW/sRAW are not exposed by this candidate.

## Physical and regression evidence

Source tested: 6c59598562898f3679ac16b7954768ffd4e5a77f
on public base e8c6f3f5ea05fea9d74b18598150551c449e7958.
Linux x86_64, Blood 0.0.28, Clang/Lld 19.1.7,
BLOOD_CPU=native, BLOOD_THREADS=8, release builds. This is
proof of that isolated source, not a claim about any later
combined/unavailable source tree or other platforms.
[Machine-readable proof](../bench/evidence/cr2-dp-indexed-linux-2027-01-01.tsv).

Public CC0 physical input 61,940,429 bytes SHA-256
85bfec149261ffbae90797e45caae5e204e1e61ac62b92783925b5ee0f267d76.
The CR2 header explicitly points to primary IFD45830, strip
offset 2,899,056 length 30,199,466. Next IFD45950 secondary
strip offset 33,098,522 length 28,841,907, ending exactly at
EOF. Both native rasters 6880x4544, coded precision14; each
31,262,720 words (62,525,440 little-endian bytes).

Both live pinned LibRaw 0.22.3 and 0.23 snapshot explicitly
selected shot0 and shot1 and agreed with an independent
Rawler 0.9.0 selected-strip native entropy/slice reference.
LamaRaw Blood and C ABI consumers then compared every word to
the independently agreed references. Primary FNV f62ee9b96976b2cf,
secondary FNV 01cd172c138c0a11; exact reference SHA values
in the proof TSV. The ordinary borrowed primary also matched
all words. Parallel, finite-budget serial, two independent
concurrent contexts and caller guard words passed. Synthetic
two-plane 8x2 fixture tested distinct constant decoded values,
invalid index, undersized output, malformed IFDs, overlapping
storage/metadata, truncation, finite memory, safe-mode geometry
and concurrent jobs. Existing ordinary single-mosaic count and
ordinary primary preservation despite a corrupt secondary also
passed C ABI consumer checks.

Full Blood release suite: **104/104 passed** (including the
explicit physical optional test with fixture/ref env variables
set; no skips, refusals or failures). Targeted release guard
allocator synthetic tests: **2/2 passed**. Full Linux
scripts/test_c.sh passed; physical separate C++ consumer
passed; ABI symbol check verified all 42 required symbols.
PowerShell script syntax parsed; Windows/macOS/device execution
not claimed. No performance or full Canon-mode coverage claim.

The optional physical Blood test only exercises camera data when
LAMARAW_CR2_DP_FIXTURE, LAMARAW_CR2_DP_PRIMARY and
LAMARAW_CR2_DP_SECONDARY specify the exact verified input and
independent little-endian word files; validate their SHA values
first. It does not silently substitute a synthetic image.
For C++, run the built test_cr2_indexed with these three file
arguments. Without arguments it runs the independent synthetic
fixture. No RAW or reference pixel file is stored in Git.

The initial isolated candidate factored ordinary CR2 preparation into
a shared helper. Its ordinary primary timing control was noisy and
did not justify a no-regression claim. The revised source identified
above restores the exact original ordinary prepare_mosaic function
text (compared byte-for-byte against the public base) and independently
validates and builds the secondary plan from the already checked
primary geometry and a separate matching JPEG header/scan-table check.
Added synthetic malformed secondary JPEG geometry and missing table
guards; all revised release, guard, C and physical checks described
above passed again. A stable-PC timing control is still required;
the cloud process timing alone does not establish no regression.
