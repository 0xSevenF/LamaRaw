# PowerShot Pro70 packed native CIFF (provisional reference)

Scope: actual Canon PowerShot Pro70 little-endian HEAPCCDR CIFF revision
2/1, not differential CRW, CHDK, or other packed Canon modes. The bounded
root contains a unique raw record 0x2005 at file offset 26 and a single
contiguous 0x300a metadata heap, then the root directory. The payload is
exactly 1,986,560 bytes, with recorded image dimensions 1536 x 1024 in
CIFF 0x1810 and model/make in 0x080a. Those dimensions describe the
recorded display, not the encoded native raster or an active crop.
There is no 0x1031 SensorInfo or 0x1835 differential table in the
verified structure. A matching payload establishes a 1552 x 1024
native raster with 1,589,248 unsigned 10-bit values. Five little-endian
16-bit words contain eight native 10-bit codes, read MSB-first across
word boundaries. No alignment padding, differential entropy, clipping,
black subtraction, chroma interpolation or demosaic is applied.

The geometry and packing agree with LibRaw 0.22.3
`src/metadata/identify.cpp` (PowerShot Pro70, flags 40) and
`src/decoders/generic.cpp` (packed_load_raw; LGPL-2.1/CDDL, LibRaw LLC,
dcraw by Dave Coffin). The implementation uses direct, bounded
8-sample groups with independent synthetic bit-stream packers. It
accepts only the tested native model/format contract. It does not use
the model name alone: header revision, recorded make/model, unique
display tags, native directory bounds, record identity, exact payload
size and separation of raw/metadata ranges must also agree.

Blood-only `lamaraw.formats.crw.inspect_pro70_packed` reports encoded
raster dimensions, explicit recorded display dimensions/orientation,
payload offset/length and code precision. The existing generic CFA ABI
is RGB-only, and does not represent this manufacturer's complementary
mosaic. For this mode it returns zero CFA dimensions and no CFA colors;
no Bayer layout or camera matrix is fabricated. Native black,
WB, crop and optical-black are absent. Public white=1023 is the coded
ceiling, not measured saturation. LibRaw's model-derived complementary
CFA (filter bits 0x1e4b4e1b and color descriptor GMCY) describes an
8x2 repeating pattern YC/MG/CY/GM/YC/GM/CY/MG; this is independent
model knowledge, not a directly recorded file tag. Native complementary
CFA representation, calibration/render support, additional physical
modes and performance parity remain outstanding.

## Evidence and provenance

The physical CC0 1.0 sample, manifest row 455, was available in the
prior cloud environment:

- SHA-256: `3e583286dd5e63b03aca3de6671b7921fc9fd814a7f4cbed50a20c028728c802`
- Size: 1,987,400 bytes; root offset 26, payload 1,986,560 bytes, metadata
  heap offset 1,986,586 length 788, root directory offset 1,987,374.
- Reference LibRaw 0.22.3 commit
  `cf02d66eb5c19d4e46df7aee0582e47a4918509a` and 0.23 snapshot commit
  `42f89c165763272a5482a254c446337f8048e0df`.
- Prior candidate, both reference builds: native 1552x1024x1, 10 bits,
  FNV-1a `c7be7fecfd68339f`, all 3,178,496 decoded little-endian bytes
  equal (actual cmp), SHA-256
  `a9f3705510744ae73db28b5db1a821b1218df6ebc5ecc970de86bf7687bcc2c6`.
- This physical result was captured before a cloud reset erased the
  original uncommitted checkout, sample and binaries. It is provisional
  evidence of the prior candidate, not proof of the recovered source.
  Only LibRaw succeeded among the manifest reference engines; two
  versions of one engine do not constitute independent consensus.
  No change to the manifest exact-camera count is implied.

Reconstructed source `72224934589a91a343622d530d40eee501d474e4` was
rerun with SHA-verified Blood 0.0.28 and Debian clang/lld 19.1.7:
3/3 targeted release tests passed, including the generated full raster
exact samples, native/display distinction, absent metadata, caller guards,
256 invalid raw length/offset mutations, additional malformed header/tag
bounds, and existing differential CRW regression. The source range and
whitespace privacy gates passed after fetching full public history.
The actual Linux C shared-library consumer independently generated
the same geometry with per-bit packing, verified all byte/typed/borrowed
pixels (FNV `bc5743a437694301`), extra/short guards, explicit absent
crop/RGB CFA/black/WB/matrix and finite memory boundary. The 40 required
exports of the recovered public base passed; no new ABI symbols.
The generated consumer is wired to Linux/macOS and Windows C CI scripts.
No physical timing or cross-platform success is asserted by these tests.

### Physical re-verification after cloud recovery

The exact same CC0 input was recovered and SHA/size checked. On recovered
source `c932311b32ab95a8104e4704aab0c88fab969968`, live independently
rebuilt LibRaw 0.22.3 confirmed 1552x1024, pitch 3104, 10-bit, four
complementary colors, filter 0x1e4b4e1b, FNV `c7be7fecfd68339f`.
LamaRaw native CLI output and reference were compared byte for byte:
all 3,178,496 bytes equal, both SHA-256
`a9f3705510744ae73db28b5db1a821b1218df6ebc5ecc970de86bf7687bcc2c6`.
Actual C ABI byte/typed/borrowed output, finite-memory boundary and
absent crop/RGB CFA/black/WB/matrix also verified against the recovered
physical input. This supersedes the pre-reset-only evidence limitation
for 0.22.3. The separately restored official 0.23.0-Snapshot202611
commit 42f89c165763272a5482a254c446337f8048e0df likewise reported
identical geometry, filter, precision, FNV and full little-endian bytes.
The C ABI consumer also passed against that version. The claim remains
provisional single-engine reference proof.
[Physical evidence TSV](../bench/evidence/pro70-packed-native-linux-2027-01-01.tsv).

Same-file Linux x64 timings: Blood 0.0.28, `BLOOD_CPU=native`,
`--release --opt 3 --lto thin`, `BLOOD_THREADS=8` (Pro70 packed path
itself is serial). Five alternating independent process pairs with
seven warm-cache runs each; exact output FNV checked every process.
LamaRaw decoded from an encoded mapping (file-map time excluded; parsing,
allocation, unpack included). Live LibRaw 0.22.3 release -O3 with
LIBRAW_NOTHREADS timed unpack after opening its encoded memory buffer.
Median of five process medians: **0.68 ms** LamaRaw versus **3.605 ms**
LibRaw, approximately **5.30x** for this file. Linux wait4 process peak
RSS ranges overlapped neither: LamaRaw 6,776–6,828 KiB versus LibRaw
7,960–8,196 KiB. These are observed full process peaks, not isolated
library scratch or Windows memory. No RawSpeed/rawler/RAWmakase
comparison or generalized speed claim is established.
[Raw paired timing and peak RSS TSV](../bench/evidence/pro70-packed-benchmark-linux-2027-01-01.tsv).

Supplemental full release regression after restoring the independent
libtiff-generated TIFF and DNG synthetic corpora: **103/103 passed**,
no skipped/refused/failed tests, on recovered source
`f4c7bc9a63d537148c83d828636eb9cbb6a4a7cb` (decoder code unchanged from
7222493). Blood 0.0.28, Clang/Lld 19.1.7, native release,
`BLOOD_THREADS=8`, with `LAMARAW_TIFF_CORPUS` and `LAMARAW_SYNTH`
pointed at generated independent fixture directories. This supersedes
the earlier targeted-only test scope; no cross-platform claim.

## Independent current-reference follow-up

Actual native sensor comparison against official FlashRaw 0.7.3 at
af1b02729e56823e36b496992b598f2aad2c8833 now supplies an independent
second engine in addition to the two pinned live LibRaw versions. The
public CC0 fixture identity and native raster bytes are unchanged.
The native CPU RawU16 request asserted sensor source and 1552x1024x1
geometry; every sample fits ten bits. All 3,178,496 little-endian bytes
were equal against both LamaRaw and pinned LibRaw, FNV
c7be7fecfd68339f and SHA-256
a9f3705510744ae73db28b5db1a821b1218df6ebc5ecc970de86bf7687bcc2c6.
This supersedes the single-independent-engine limitation for this specific
raster, not the separate metadata/calibration gap. YCMG complementary CFA
is not RGB Bayer; the ordinary RGB-CFA metadata remains absent and no
demosaicing, rendering, or app-ready calibration is claimed. Historical
manifest baseline results remain intact pending version-aware gate review.
See [consumer probes](../bench/baselines/pro70-independent/README.md)
and [native comparison proof](../bench/evidence/pro70-independent-native-linux-2027-01-01.tsv).

Official Rawler 0.9.0 commit
1da3b50034e37aa57b6d15a16d9567ae15234d50 additionally decoded the same
exact input through its public raw integer API. Its reported bps=16
describes the storage representation; every sample was within 10-bit
range. Geometry and all 3,178,496 little-endian bytes, FNV and SHA
were identical to LamaRaw, LibRaw and FlashRaw. Thus three independent
decoder engines agree on this physical native raster. The LamaRaw
comparison uses the verified source c932311b32ab95a8104e4704aab0c88fab969968
and the unchanged decoded bytes from its C ABI/CLI. The gate need not
be weakened: a version-documented update only to this row's existing
Rawler status/hash can represent the fresh reference, preserving
historical results and provenance for all other rows. No ledger change
is implied by this standalone proof.
