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
