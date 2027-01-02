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
