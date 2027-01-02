# Canon CR3 burst-roll container scope and physical R8 audit

The public corpus labels exactly three remaining Canon physical inputs
`burst-roll`: EOS R8 (161,309,192 bytes), R10 (196,768,520 bytes), and R7
(1,158,930,168 bytes). The R5 C filename `MS_BURST` is not itself a
burst-roll label; its representation must be inspected, not inferred from
filename. No burst frame support is established by this table audit.

The existing indexed CR3 API exposes explicit equally sized separate RAW
tracks. The current public source reads a single-sample size and offset
per track; it does not select multiple samples within one track. The
separate public LibRaw 0.22.3 and 0.23 snapshot implementations document
shot selection as track selection with multiple largest RAW tracks, or
frame selection with a single largest multi-sample RAW track; combined
multi-track/multi-frame selection is not supported there. Do not silently
change the existing separate-track contract to frame selection.

## Physical R8 container observation

The public CC0 R8 sample was independently input-size and SHA-256 verified:
`4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d`,
161,309,192 bytes. A separate bounded read-only ISO-BMFF sample-table
observer parsed `stsd`, `stsz`, `stsc`, and `stco/co64`; it validated the
one descriptor index, ordered chunk runs, exact total sample count, every
range's containment in an mdat payload, and sample-range nonoverlap.
Only dimensions, sizes and offsets were emitted; no image bytes or
personal metadata. All **44** sample ranges in the four tracks are
pairwise nonoverlapping.

| Track | Sample-entry dimensions | CMP1 coded dimensions | Samples | Chunks | Sample size |
| --- | --- | --- | ---: | ---: | --- |
| 0, CRAW entry without CMP1 (preview) | 1620×1080 | — | 11 | 11 | 362823–515510 variable |
| 1, CRAW smaller coded preview | 1620×1080 | 1624×1080 | 11 | 11 | 561984–706640 variable |
| 2, full-resolution CRAW | 6000×4000 | 6188×4120 | 11 | 11 | 12908888–13500072 variable |
| 3, CTMD | — | — | 11 | 11 | 120466 fixed |

Every track has a single `stsc` run, one sample per chunk, description 1.
The full RAW track has one 6188×4120 tile, 14 coded bits, four CFA planes,
three wavelet levels. Its actual selected sample ranges are:

| Frame index | Byte offset | Byte length |
| ---: | ---: | ---: |
| 0 | 2104456 | 13160792 |
| 5 | 75115544 | 13429656 |
| 10 | 147758176 | 13430544 |

The CTMD track has matching 11 frame positions, including indices 0, 5,
10, but its calibration has not been decoded/verified here. Native frame
metadata must be independently associated with a matching selected index
or reported absent; do not copy frame-zero calibration to later frames.
The smaller preview tracks must not be exposed as full native RAW frames.

## Next implementation contract (not claimed complete)

- Preserve existing separate-track ABI. Add an explicit frame-count/shape
  and frame-decode path for a single physically validated multi-sample
  full-resolution track. Legacy primary frame-zero behavior requires its
  own manifest and reference byte proof. No guessed default frame.
- Validate `stsz` fixed size or complete per-sample length table;
  `stco/co64` exactly one offset table; `stsc` first chunk 1, strictly
  increasing run starts, positive samples-per-chunk, descriptor index 1,
  exact cumulative sample accounting; finite frame/chunk counts and
  checked arithmetic before pointer arithmetic/allocation.
- Ensure each selected sample and every relevant chunk range is inside
  mdat and does not overlap another sample. No multi-description or
  mixed multi-track/multi-frame selection without physical proof.
- Use caller-owned selected native plane output, not frame-array copies;
  separate input length/context memory limits from actual selected decode
  scratch. The larger R7 sample needs explicit disk and memory budgeting.
- Prove native selected frame geometry and full u16le bytes against live
  both pinned reference shot selections. Test invalid/out-of-range index,
  malformed table sizes/run counts/offsets/order, overlapping sample ranges,
  and short output. Record only actual successful physical stages.

This is architecture and observed table evidence, **not an implementation
or pixel, capture metadata, preview, performance, or production-ready
claim**. Full-frame-reference tests remain separate.

```sh
c++ -O3 -std=c++17 -Wall -Wextra -Werror \
  bench/canon_cr3_sample_tables_probe.cpp -o build/cr3_sample_tables_probe
build/cr3_sample_tables_probe public.CR3
```

[Physical R8 sample-table audit](../bench/evidence/canon-cr3-r8-burst-container-audit-2027-01-01.tsv).

## Independent all-frame native reference and baseline query result

The exact same physical R8 file was then selected frame-by-frame (0–10)
with both live public LibRaw references. Each native `open_file + unpack`
output is 6188×4120 with `raw_count=11`. The two independent native
raw-pitch-aware little-endian u16 buffers compare byte-for-byte on every
frame. All 11 full output SHA-256 values differ from one another. Frame
zero matches the pinned corpus native consensus FNV `6ef41f198c66e485`.
Frame selection occurs before opening in each reference and index is
bounded by actual raw_count. The table retains full FNV and native SHA
for every selected frame. Actual source pins and restored archive SHA
values are those in the earlier CR3 paired benchmark evidence.

The joint public code snapshot `426e33fbc8ce325af6e8c3566c70100ecf64640a`
was also queried against the actual input using a read-only borrowed
mapping. Probe returned status 0, identifiable 1, decodable 0. Ordinary
memory shape query and existing separate-track indexed shape query
(index zero) each returned corruption status 4, trap 0. This verifies the
current baseline limitation of that source snapshot, not any unpublished
local implementation or a newly supported pixel stage. No LamaRaw
burst frame output is asserted by these reference-only records.

[Eleven independent native R8 frame reference measurements](../bench/evidence/canon-cr3-r8-burst-reference-frames-2027-01-01.tsv).

## Independent per-frame CTMD calibration observations

All eleven actual matching CTMD spans are independently bounded and
read from the physical R8 SHA-pinned file. Each contains one native
ColorData SHORT array, count 3778, subversion 48. Recorded WB is
2005/1024/1024/1496, primary black words 0x27c..0x27f all zero,
fallback black words 0x16b..0x16e 2048/2048/2048/2048, recorded normal
white 12735 and specular white 14008. Both pinned live LibRaw versions
opened with each actual frame selection and exposed identical native
white, WB and fallback black fields for all eleven. Reference-open
maximum 16383, scalar effective black zero and crop 154/96/6022/4024
are recorded separately; they are not native calibration assertions.
Reference-open numeric ISO/shutter/aperture/focal fields are retained
as reference observations only. See [per-frame calibration
observations](../bench/evidence/canon-cr3-r8-burst-frame-calibration-observations-2027-01-01.tsv).

The values happen to be equal across this file's eleven frames; that
must not justify reusing frame zero's CTMD for a different frame.
This observation proves the native metadata source, not a per-frame
LamaRaw metadata API or inherited metadata. The independent physical
probes read bounded offsets and emit only whitelisted numeric values.
No photograph, raster, private MakerNote text, or preview payload is
retained in Git.
## Bounded frame API and physical encoding-3 proof

Frame table/API commit `a8492858d3626dbc1aa7baa199cfb25f6a9f7ce5` and
codec commit `79ed427ba46d416105e355f78fc2e29484233937` implement distinct
native frame selection and validated legacy frame-zero fallback. The
physically observed R8 full RAW CMP1 payload is version 512, one full-width
and full-height tile, 14-bit CFA layout 0, four planes, encoding 3, wavelet
levels 3, no extended median-bit header. This encoding-3 branch is gated
to that exact arithmetic/layout family. No multi-tile, alternative CFA,
extended median, or other camera support is implied by this one file.

The actual component flags show partial predictive LL on planes 0, 1, 3
and nonpartial LL on plane 2. The latter uses the existing nonpartial
Rice row decoder rather than assuming every LL is predictive. Version-2
subband headers supply signed QP base (actual words include `0xfffffffb`,
meaning -5), 16-bit gain and declared padding; the encoding-3 path bounds
and validates these fields. The QP unary escape reads 23 zero bits then a
one and an eight-bit literal (actual first bytes `0000012a`), the adaptive
parameter is capped at 7, and actual QP values carry the +4 offset. For the
single-tile three-level transform, coarse/mid/fine QP rows average 4/2/1
base rows and column indices are x, x/2, x/4. The signed QP base plus
scaled gain is bounded to the reference's [1,1474560] quantization scale.

The four wavelet-decoded coefficient planes are stored in the disjoint
caller-owned interleaved CFA slots as explicit low-16-bit intermediate
representations; the joined transform interprets each signed 16-bit
coefficient without implementation-defined signed conversion or overflow.
With P0..P3 signed and median M=8192×1024, define
`base=M+1024*P0`, `g=base-168*P1-585*P3`, and round `g/512` to an even
integer with sign preserved: `q=sign(g)*(floor((abs(g)+512)/512) & ~1)`.
The native CFA samples are:

- R = floor((base + 1510×P3 + 512)/1024)
- G1 = floor((P2 + q + 1)/2)
- G2 = floor((q - P2 + 1)/2)
- B = floor((base + 1927×P1 + 512)/1024)

Each is bounded to 0..16383 as the native reference representation. This
is the inverse compression-plane transform for Bayer CFA samples, **not
demosaicing or RGB image generation**. Integer coefficients and rounding
are corroborated by the LGPL-compatible pinned public LibRaw `crxConvertPlaneLine`
implementation. The native output buffer is reused in-place only after all
disjoint plane tasks join, so the transform does not allocate another
full-frame coefficient array. No general memory/speed improvement is
claimed without paired benchmarks.

On the exact code commit above, Blood 0.0.28 `check`, generic Linux release
build, 49 required C ABI exports, full release 116/116 (zero skips), native
C synthetic tests (variable/fixed sample size, one/two chunks, malformed
count/run/descriptor/offset, overlap, distinct track contract, short and
invalid output) passed. Encoding-3 synthetic tests cover wrong header/CFA/
tile, malformed QP escape, each level's QP indexing, signed intermediate
narrowing extrema and checked fixed-point transform geometry/clipping.

The physical R8 candidate decodes **all eleven** selected native frames
6188×4120 exactly byte-for-byte against both untouched live pinned LibRaw
reference shot selections. All eleven output SHA-256 values are distinct.
Explicit frames 0, 5 and 10 also matched single-worker versus four-worker
runtime settings. Frame zero matches the manifest FNV `6ef41f198c66e485`
and native u16le SHA-256
`fc4e900316a653580056323fb2637bf6b1bb61c783c802281a56c573953548c3`.
The generic legacy byte, typed and caller-owned borrowed native outputs
agree exactly with that explicit frame. The existing separate-track indexed
query still rejects the burst input; its semantics are not redefined.

The legacy frame-zero fallback and explicit frame API deliberately do not
inherit CTMD/capture/preview calibration. Actual generic frame-zero scalar
white was the coded 16383 ceiling; WB count was zero. The global recorded
crop was 168/108/6000/4000, not equated to an effective reference crop.
The first frame establishes one standard native primary consensus file;
the eleven selected frame stage rows are supplemental and must not
inflate standard consensus totals. Metadata remains not_run.

All twelve previous F ordinary native SHA-256 values and six cropped/
uncropped indexed encoding-0 stage SHA-256 values were independently
rechecked after the codec change and match their prior exact proofs.
These are physical regression checks, not a general all-camera claim.

```sh
export BLOOD_THREADS=4
sh scripts/build_lib.sh
cc -O3 -std=c11 -I include bench/canon_cr3_frame_compare.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw \
  -Wl,-rpath,"$PWD/build" -o build/cr3_frame_lama
build/cr3_frame_lama public.CR3 /tmp/lama.u16le 5
# Build bench/canon_cr3_index_reference.cpp independently against each pinned
# LibRaw, select index 5 before open/unpack and compare full native bytes.
cmp /tmp/lama.u16le /tmp/ref.u16le
```

- [All eleven exact physical native frame measurements](../bench/evidence/canon-cr3-r8-burst-native-frames-2027-01-01.tsv)
- [Eighteen prior encoding-0 physical regression measurements](../bench/evidence/canon-cr3-burst-encoding0-regression-linux-2027-01-01.tsv)

### Actual bounded-memory checks

On joint runtime `7b63d016d2d56ae019e67f0eae1ec8de3072d7b7`, the actual
161,309,192-byte burst input returned `LAMARAW_ERR_LIMIT` for frames
0/5/10 with a 256 MiB budget and every caller output word unchanged.
The same three frames at 512 MiB returned full exact native FNVs with
unchanged tail canaries and no trap. This accounts for the complete
borrowed input and output and the currently conservative CRX scratch
reservation; it is not a measured physical RSS minimum or a memory-win
claim. See [actual finite-budget proof](../bench/evidence/canon-cr3-r8-burst-budget-linux-2027-01-01.tsv)
and the SHA-pinned C harness `bench/canon_cr3_burst_budget_probe.c`.

The [independent encoding-3 stage diagnostic](CANON_CR3_ENCODING3_STAGE_DIAGNOSTIC.md)
compared all eleven actual QP maps and 44 canonical signed coefficient
planes against a separately instrumented pinned reference. All 55
intermediate rasters matched complete canonical i32le bytes. No actual
coefficient exceeded the signed-16-bit intermediate range; the earlier
observed overflow resulted from erroneous unsigned QP-scale handling,
not an observed valid-stream wrap. The final unmodified-output native
SHA-256 proofs remain the authoritative output checks. Diagnostic
intermediate digests are not coverage rows.

The same strictly SHA-pinned, bounded CTMD observer was extended to the
actual 26-frame R10 and 66-frame R7 burst files. All 92 corresponding
native ColorData arrays contain count 3778/subversion 48. In each frame
the primary black words are zero and the recorded fallback black is
2048/2048/2048/2048. R10 native WB 1928/1024/1024/1680, normal white
11435, specular white 11606; R7 WB 1713/1024/1024/1722, normal white
12535, specular white 13036. Every direct observation matches both
pinned LibRaw selected-frame open native fields exactly. Reference
capture numeric/effective fields are separately labeled, not claimed
as direct native capture proof. See [R10/R7 per-frame calibration
observations](../bench/evidence/canon-cr3-r10-r7-frame-calibration-observations-2027-01-01.tsv).
Combined with the R8 evidence, 103 actual frame-specific CTMD calibration
observations are now available for future bounded frame metadata access
verification. Equal calibration across frames does not justify inheriting
frame0 metadata. No extra sample/plane coverage is counted from this
reference-only metadata audit.
