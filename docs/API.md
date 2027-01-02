# LamaRaw public API

LamaRaw is a decode-only library for a large public audience. Callers open a
file, read metadata, and unpack raw CFA samples. There is no demosaic and no
render path.

The Blood API lives in `lamaraw.api`. The stable foreign-language surface is
the C ABI in `include/lamaraw.h`. Other languages bind that C ABI themselves.

## Design constraints

- One context per caller. No global mutable decode state.
- Safe-mode limits are on by default (`max_width`/`max_height` 100000,
  `max_samples` 1.6e9).
- Errors are values. Blood returns `DecodeError`. C returns integer codes.
- Output is bit-exact with `lamaraw.decode_bytes` for the same input.
- Unknown-but-standard DNG and generic TIFF/LJ92 CFA layouts decode from file
  metadata even when the camera is missing from the table.

## Blood entry points

```blood
let ctx = lamaraw.api.Context.open_default()
ctx.load_baked_file("cameras/cameras.rbcd")?
let probe = lamaraw.api.probe_path(path)?
let file = lamaraw.api.open_path(ctx, path)?
let meta = file.meta
let img = lamaraw.api.decode_file(ctx, file)?
```

| Call | Purpose |
| --- | --- |
| `probe_bytes` / `probe_path` | Identify the container without unpacking pixels |
| `open_bytes` / `open_path` / `open_reader` | Parse metadata and keep the bytes |
| `metadata_bytes` / `metadata_path` | Make, model, dims, CFA, levels, crop, matrices, bits, orientation |
| `decode_file` | Full raw image |
| `decode_into` | Full image or a region into a caller `u16` buffer |
| `decode_into_strided` | Same, with a caller row stride in `u16` samples |
| `preview_list` / `preview_extract` | Embedded preview bytes, no demosaic |
| `Context.load_overlay` | Runtime camera table |
| `Context.camera_info` | DB format, schema, build, camera count, SHA-256 |

`open_reader` takes bytes the host already gathered. C callers use
`lamaraw_open_io` with size/read callbacks.

Caller-provided output: `decode_into(..., mut out: [u16])`.

Options (`lamaraw.api.Options`):

- `threads` — stored for the caller; Blood 0.0.28 pool width is process-wide
  (`BLOOD_THREADS`)
- `max_memory`, `max_width`, `max_height`, `max_samples`
- `flags` — `FLAG_SAFE_MODE` (default on), `FLAG_REQUIRE_CAMERA_SIGNATURE`

### Demand-zero owned DNG output (Blood API)

The additive standalone lamaraw.decode_mapped_bytes(bytes, DecodeOptions)
returns a linear MappedRaw owner for supported DNG layouts. It does not
replace the existing RawImage/Vec API or the C ABI. The owner includes
RawMeta and native uint16 samples in an anonymous OS mapping; the input
remains caller-owned. For example, under PoolTasks and alloc.Mem:

~~~blood
let image = lamaraw.decode_mapped_bytes(bytes, lamaraw.memory.DecodeOptions.unlimited())?
let meta = image.meta_of()
let hash = image.hash()
let samples = image.take_samples()
samples.close()
~~~

Close MappedRaw directly if not transferring its Samples owner. The
transfer is a move, not a full-frame copy. Samples can be consumed through
the existing bounded native slice trampoline with a named synchronous
read callback; never retain a borrowed view beyond its owner lifetime.
to_vec and to_le_bytes are explicit copying conversions.
bench-mapped --runs 7 includes parse, output allocation and decode; the
optional --dump writes the actual decoded bytes outside the decode timer.

The initial scope is uncompressed DNG without linearization curves, and
independent compressed DNG tile rows, with at most 4096 offsets and bounded
compressed row scratch. A finite max_memory is checked before output
allocation and uses direct bands; unlimited mode may schedule independent
tiles using checked non-overlapping rectangle rows, or bounded tile scratch
for unsupported rectangle geometry. Dense single-stream LJ92 uses the
existing RawImage path. Unsupported mapped layouts return Unsupported;
callers may use the existing decode_bytes_with API. No C ABI or GPU
write-combined compatibility claim follows from these standalone tests.

## Metadata precedence

1. Values stated in the file (DNG tags, TIFF CFA/levels/crop/orientation)
2. Runtime overlay camera table
3. Built-in camera table
4. Decoder fallbacks (`white = 2^bits - 1`, black 0)

## Error codes

| Code | Name | Meaning |
| ---: | --- | --- |
| 0 | OK | Success |
| 1 | INVALID_ARG | Bad handle, buffer, region, or argument |
| 2 | IO | Path or callback read failed |
| 3 | UNSUPPORTED | Recognized but not decoded yet |
| 4 | CORRUPT | Truncated or inconsistent container |
| 5 | LIMIT | Safe-mode or caller limit exceeded |
| 6 | NOMEM | Allocation failed |
| 7 | CAMERA_DB | Camera table rejected |
| 8 | BUSY | Handle already in use |
| 9 | TRAP | Blood runtime trap; treat as a failed call |
| 10 | NOT_FOUND | Optional field absent |
| 11 | VERSION | ABI or table version mismatch |
| 12 | SIGNATURE | Camera table signature missing or invalid |

## C ABI

`include/lamaraw.h` is the hand-maintained public header. Blood also writes
`build/lamaraw_gen.h` from `@export` signatures. `scripts/check_abi.sh`
(Linux/macOS) and `scripts/check_abi.ps1` (Windows) verify the shared library
exports every required `lamaraw_*` symbol.

Handles are opaque `uint64_t` values. Destroy them with
`lamaraw_context_destroy` / `lamaraw_file_destroy`.

`lamaraw_options` and `lamaraw_io` start with `size` so a newer library can
ignore trailing fields a older caller did not set.

### Explicit native floating DNG samples

`lamaraw.dng_float.inspect(bytes, options)` returns `[width, height, cpp,
source_bits]`; `lamaraw.dng_float.decode_into(bytes, options, out)` fills a
caller-owned `[u32]` of IEEE binary32 bit patterns. The C equivalents are
`lamaraw_dng_float_info_v1` and `lamaraw_decode_dng_float_bits_v1`, additive
ABI-1 functions taking a context and borrowed input/output. A successful
shape query checks geometry and tile bounds, not entropy correctness. Only
classic tiled CFA DNG with one component, SampleFormat 3, 16/24/32-bit native
samples, no linearization curve, and either uncompressed Predictor 1 or
zlib Deflate Predictor 34894 is accepted. Other floating layouts remain
unsupported. The old u16 probe reports identifiable but not decodable for
SampleFormat 3; old u16 decode returns UNSUPPORTED, never an implicit cast.

Output is full raw raster, including the native margins. 16- and 24-bit
floating samples expand exactly to 32-bit, without integer scaling,
clamping, dark subtraction, crop, white balance or demosaic. The sign of
zero and nonfinite exponent/mantissa payload remain unchanged in the
expanded IEEE representation. Read a `uint32_t` as a float via `memcpy`
when needed; never cast the output pointer to an incompatible type. The
caller supplies naturally aligned, disjoint input and output buffers; no
pointer is retained. Extra words/samples remain untouched. On any decode
error discard the output, even if earlier tiles succeeded. The finite
context budget includes encoded bytes, one u32 output and bounded parser
and scratch, and uses serial tile bands. Unlimited mode parallelizes
independent tile rows with the existing task pool. Limits reject malformed
geometry, excessive tile counts and oversized tiles before decode.

See the [native-float evidence document](CANON_DNG_NATIVE_FLOAT.md) for exact reference stage and
physical sample scope; native floating parity does not establish parity
with normalized u16 or rendered output.

### DNG as-shot white balance

`Metadata.as_shot_neutral` and the additive ABI-1 accessor
`lamaraw_file_as_shot_neutral_v1` expose DNG tag 50728 (AsShotNeutral)
as exact positive unsigned rational pairs in the file's camera color-plane
order. IFD0 is preferred; the selected RAW IFD is checked only if IFD0 lacks
the tag. SHORT values have denominator 1. The C accessor writes consecutive
little-endian numerator/denominator u32 pairs, returning the number of
pairs (1–8), or zero if absent, malformed, unsupported or out of bounds.
Supply a 64-byte buffer. Invalid handle or short buffer returns -1 with no
output written. No existing ABI signature or version changes.

These are camera-space neutral values, not LibRaw-style normalized channel
gains: reciprocal values are a starting point for caller-side white balance.
AsShotWhiteXY, maker notes, camera-specific gains and normalization are not
implemented here. The library does not apply white balance during decoding.

C example: `examples/c/decode.c`. C tests: `tests/c/test_abi.c`.

```sh
scripts/test_c.sh
```

## Blood 0.0.28 gaps that affect the ABI

- `@export` functions inside the `lamaraw` library package cannot `provide`
  filesystem or task layers. The C ABI therefore lives in the `lamaraw-cabi`
  workspace package, which can provide `std.sys.SystemFs` and
  `std.tasks.PoolTasks`.
- Blood does not emit ELF symbol versions. `src/cabi/support/lamaraw.ver` is the
  `LAMARAW_0.2` version script for a later relink.
- A Blood cdylib returns 0 on a trap. Callers must read
  `blood_last_trap_code()`.
- `threads` is recorded on the context. The native pool width is still
  controlled by `BLOOD_THREADS` for the process.

## Caller-owned memory and stride

Photo editors decode into a buffer the host already owns, including a GPU
staging buffer whose row pitch is larger than `width * cpp`. `decode_into`
writes tightly packed samples. `decode_into_strided` writes the same samples
at a caller-chosen stride in `u16` units and leaves the padding untouched.

C: lamaraw_decode_strided preserves the byte ABI. lamaraw_decode_u16_v1 is an additive ABI-1 entry point accepting a naturally aligned caller-owned uint16_t buffer and a length in samples, removing the temporary u16 staging vector and byte serialization for full packed output. Row pitch is in samples (0 = tight). Cropped/padded output preserves the existing region path and unused samples. The caller owns and retains the buffer; do not pass misaligned storage. Use the byte ABI for arbitrary byte alignment or serialized output.

## Embedded previews

`preview_list` / `lamaraw_preview_*` find JPEGInterchangeFormat thumbnails
and reduced-resolution IFDs (`NewSubFileType` bit 0) and copy the stored
bytes. This is extraction, not decode or demosaic.

## Planned for photo-editor hosts

These are required by real applications and are not in 0.2.0 yet:

- **Tile/strip-ready callback.** The host should be able to start processing
  a finished tile or strip before the full decode ends. Today decode returns
  only after the whole frame is written.
- **Per-context thread count or a host-supplied thread pool.** `Options.threads`
  is stored, but Blood 0.0.28 still sizes the process-wide pool from
  `BLOOD_THREADS`. A later ABI will take a host pool or honor the context
  thread count without a process global.

## Formats on `main` today

Decode: DNG (uncompressed and LJ92, including tiled) and generic TIFF CFA /
LinearRaw with the same compressions.

Probe only: RAF, CR3, JPEG (identify, do not unpack). Format branches
`fmt/arw`, `fmt/rw2`, `fmt/cr3` and the TIFF/JPEG PRs plug into the same
`open` / `decode` surface when they land.

### Canon mosaic metadata

The CR2 mosaic decoder exposes file-native SensorInfo crop, recorded
per-site RGGB black levels, specular white level, orientation and recognized
ColorData or recognized older PowerShot as-shot coefficients. `lamaraw_file_camera_wb_v1` returns four
little-endian u32 gains in RGGB order (not normalized); a return count of zero
means the file's WB record was not recognized. Insufficient buffer or invalid
handle returns -1. This is distinct from DNG `lamaraw_file_as_shot_neutral_v1`.
An absent black vector can fall back to a baked camera entry; absent white uses
the coded precision range. File-native levels and crop need not equal LibRaw's
derived visible area and effective maximum. See [CR2.md](CR2.md) for evidence
and remaining gaps.

The G9's native black level is absent (LibRaw similarly reports zero before
unpack); do not promote a measured value to a recorded file tag.
Metadata.optical_black holds the validated recorded sensor rectangle, or
zero extents when absent. The additive ABI-1 functions
lamaraw_file_optical_black_v1 and lamaraw_measure_optical_black_v1
respectively return four u32 LE rectangle words (left/top/width/height) and
four rounded integer means (raw TL/TR/BL/BR sites), or 0 if unavailable,
-1 on invalid handle/size/measurement arguments. Both preserve unused
output bytes. Measurement accepts exactly the packed full u16 LE frame
already decoded by the caller and refuses an oversized/malformed mask.
It never allocates another frame, changes the pixels, or implicitly
changes lamaraw_file_black. Canon G9 and G11 reference samples both
measure four means of 128; this is derived optical-black evidence, not a
claim of full LibRaw effective metadata or all camera-mode parity.

### Fujifilm RAF native metadata (bounded subset)

Uniform explicit black grid, native G/R/B as-shot gain tag and recorded inset
crop are exposed where fully validated. The four-slot camera WB ABI repeats
a single recorded green coefficient in both green slots for RAF; it does not
invent a second independently measured green gain. The crop is the recorded
file-native inset, which may differ from a reference library's adjusted active
area. Nonuniform grid ordering or missing tags are not guessed. See
[RAF.md](RAF.md) for the exact public X-T50 metadata and pixel proof.
### Panasonic RW2 native metadata (bounded subset)

Uniform recorded black tags (plus the offset for V4 only), coded white
ceiling without interpreting linearity limits, explicit RGB as-shot gains with one repeated green,
and the recorded aspect crop are exposed if validated. The RAW buffer
preserves zero and above-white predictor values; it is not an interpolated
or clipped image. See [RW2.md](RW2.md) for the disputed GX85 reference evidence.

### Pentax compressed PEF (experimental subset)

Strict single-strip legacy/modern Huffman, actual-bit-count serial output
and explicit 2x2 CFA/uniform native black only when available. Nominal
white is a coded precision ceiling. No guessed camera CFA, WB or crop
parity. See [PEF.md](PEF.md) for synthetic-reference evidence and limits.

### Olympus ORF (experimental subset)

Explicit 12-bit single-strip adaptive mosaic with known ORF magic and
header, 2x2 CFA if present, coded precision ceiling as white and no guessed
native black, white balance or crop. See [ORF.md](ORF.md) for synthetic
reference evidence. Physical metadata and camera parity remain unverified.

### Borrowed encoded input to packed native u16 (ABI 1)

When a host already holds or memory-maps immutable RAW bytes, the additive
lamaraw_memory_info_v1 shape query writes four native-endian uint32_t words
(width, height, components, bits). It does not guarantee entropy decode
will succeed. Then lamaraw_decode_memory_u16_v1 accepts the same valid
encoded byte span and a naturally aligned, disjoint caller-owned packed
uint16_t output span (length in samples). The host keeps both spans alive
and input immutable until the call returns. No file handle, full input
copy at the API boundary, retained pointer or output staging frame is
needed; format-specific decoding may still allocate scratch. Extra
output samples and shape words are not touched. Invalid lengths or
limits are rejected before pixel writes; discard the output on any
entropy/decode error.

The finite max_memory budget counts encoded input, packed output and
decoder scratch. Existing owned-file, byte, crop/stride, complete
metadata and preview APIs remain unchanged. Do not call one context
concurrently. Use the owned-file API for detailed metadata and region or
preview operations; the borrowed path is one-shot full-frame only.

### Explicit CR3 full-resolution image selection (ABI 1)

For CR3 files containing separate equal-geometry full-resolution RAW tracks,
use the additive borrowed-input functions
`lamaraw_cr3_memory_image_info_v1` and
`lamaraw_decode_cr3_memory_image_u16_v1`. The former fills five u32 words:
width, height, cpp, bits and validated image count. Index zero is the same
primary mosaic as the ordinary API; larger indices follow physical RAW track
order. Smaller previews, overlapping/malformed tracks and multi-sample burst
rolls are not selected as alternate images. An unsupported file/index returns
an error; it never substitutes the primary image.

Allocate width × height × cpp native-endian u16 samples after a successful
query, with checked arithmetic. Both encoded input and naturally aligned
disjoint output remain caller-owned. The finite context budget accounts for
the encoded input, output and bounded decoder scratch. Extra words/samples
are untouched. Discard the output after any failure. The indexed API provides
geometry/pixels only; native calibration for a secondary track is not inferred
from primary CTMD/Camera DB values.

The ordinary byte/typed and borrowed APIs retain index-zero behavior and ABI
version 1. See [reference test](CR3.md#explicit-full-resolution-raw-image-tracks-2027-01-01).

### Explicit CR3 burst frame selection (ABI 1)

For one full-resolution RAW track containing multiple sample-table frames,
use `lamaraw_cr3_memory_frame_info_v1` and
`lamaraw_decode_cr3_memory_frame_u16_v1`. Their shape words are coded
width, coded height, cpp, bits, **frame count**. This is separate from the
image-track APIs above, whose fifth word remains track count. Smaller
preview tracks are never exposed as native RAW frames. The frame parser
validates complete size/offset/chunk-run tables, descriptor index, frame
count, monotone nonoverlapping sample ranges and mdat containment before
selecting one frame. It rejects mixed full-resolution multi-track rolls,
unknown table layout/version, out-of-range index, short output and limit
violations. No calibration, capture or preview metadata is inherited from
frame zero for indexed frame selection. `lamaraw_cr3_memory_frame_calibration_v1`
returns twelve u32 words: presence mask, four native black values (R/G1/G2/B),
four native WB values (R/G1/G2/B), normal white, specular white, frame count.
Presence mask values are 1 (black), 2 (WB), 4 (normal white), 8 (specular white).
Absent values are zero, never effective/default values. Optional CTMD must
be one unique matching track, with complete validated counts/chunk ranges,
exact RAW frame count, at most 1 MiB per sample, and no byte intersections
with any RAW frame. Malformed/ambiguous CTMD leaves metadata absent, without
relabeling pixels. The legacy primary API selects frame zero only for a
structurally validated burst fallback, with that frame's own CTMD if valid.
Capture and preview metadata are not inherited. Borrowed
input/output contracts and existing ABI version remain unchanged. Null, zero-length,
misaligned output, overflowing ranges and input/output overlap are rejected before
creating slices; disjoint adjacent ranges are allowed. Callers must still supply
valid allocated storage for the full input and output extents. The internal C
borrow roots are not public API; build helpers filter their compiler-generated
declarations. Use the supported `include/lamaraw.h`. See
[physical burst scope](CANON_CR3_BURST_TABLE_AUDIT.md).


## Explicit headerless sensor data

For known CHDK 10/12-bit word packing, use the explicit caller-owned
`lamaraw.api.decode_headerless_into` or additive ABI
`lamaraw_decode_headerless_u16_v1`. The caller supplies packing ID,
full width/height, input byte pitch and output sample pitch. No automatic
camera detection or inferred metadata is performed. See
[CHDK explicit profiles and evidence](CHDK.md).
