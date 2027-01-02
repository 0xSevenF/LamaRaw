# Native selected-frame CTMD calibration and burst-roll proof

Candidate `c101761dc982b52d7b5276b1aac259e3755a6f5c`, Linux x86-64,
Blood 0.0.28 + LLVM 19.1.7, generic CPU, release cdylib. The public additive
ABI `lamaraw_cr3_memory_frame_calibration_v1` writes exactly twelve u32
words (mask, four native black values, four native WB, native normal white,
native specular white, frame count), no inherited or effective fields.
Mask values 1, 2, 4, 8 independently mark presence. Existing ABI unchanged.

The unique CTMD sample table has validated sample description, flags,
counts, chunk runs and all ranges; it must have exactly the selected RAW
track's frame count and be monotone nonoverlapping, each span within mdat
and at most 1 MiB. A linear two-range scan rejects every CTMD/RAW overlap,
including a metadata span touching a different frame. Optional invalid or
ambiguous metadata is absent, never borrowed from frame zero. The generic
frame-zero fallback uses only that selected frame's own CTMD.

Physical exact proof:

| Model | Input SHA-256 | RAW frames | Full coded size | Native black RGGB | WB RGGB | Normal / specular |
| --- | --- | ---: | --- | --- | --- | --- |
| EOS R8 | `4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d` | 11 | 6188x4120 | 2048x4 | 2005/1024/1024/1496 | 12735 / 14008 |
| EOS R10 | `6478f75c206e4e731ad3ace58d07f1f84bb57b42f82ae20af039bbfe96d4a0ee` | 26 | 4688x3068 | 2048x4 | 1928/1024/1024/1680 | 11435 / 11606 |
| EOS R7 | `ad3c93b86aebf13f7debc41dfa73e9c7578a1830d3a23dcb2852ed09db11fbe4` | 66 | 7128x4732 | 2048x4 | 1713/1024/1024/1722 | 12535 / 13036 |

All 103 ABI calibration rows exactly match independent bounded direct
physical CTMD and both live selected LibRaw 0.22.3 and 0.23 snapshot native
reference open fields. `bench/evidence/canon-cr3-frame-calibration-api-2027-01-01.tsv`
records each result separately. Values happen to be equal within each of
these three rolls; synthetic CTMD samples deliberately differ frame to
frame and prove actual index selection rather than frame-zero inheritance.
Generic packed, typed and caller-borrowed primary frame-zero decodes on
all three full native arrays are exact, and generic metadata black/WB/
specular are exactly the selected CTMD, not effective values. Strict
image-track APIs reject these rolls (the fifth word of frame info is frame
count, not track count). Native capture, preview and effective calibration
are not established by this proof.

The additional licensed R10 and R7 source files are SHA-verified at
196,768,520 and 1,158,930,168 bytes. Independent `canon_cr3_sample_tables_probe.cpp`
audit found four tracks (visual preview, small CRX, native RAW, CTMD), 26
and 66 matching sample/chunk counts, each one run one sample per chunk,
104/264 nonoverlapping ranges respectively. R10 native entry4512x3008,
R7 native entry6960x4640; both single full-size tile, 14-bit, four planes,
three levels. Explicit native frames tested on frozen source
`c4cf45aca8953bd1154d3adc18d49df38555946f` against independent pinned live
LibRaw 0.22.3 `cf02d66eb5c19d4e46df7aee0582e47a4918509a` and 0.23 snapshot
`42f89c165763272a5482a254c446337f8048e0df` selected via shot_select. All 26
and all 66 entire canonical u16le native arrays byte-identical across the
three implementations; each digest distinct per roll. The full digest
evidence table is `bench/evidence/canon-cr3-r10-r7-native-frames-2027-01-01.tsv`.
Temporary raster files compared then removed frame by frame. No source
photographs or raster arrays are committed. Two standard primary consensus
rows and 92 stage-specific frame rows are separate; calibration scope does
not imply full metadata completeness.

Regression: 117/117 Blood tests, 50 required ABI exports, C consumer tests
validate distinct CTMD fields, mask and canaries, malformed sample count,
wrong chunk description, overlapping own and other RAW samples, duplicate
metadata span, out-of-range span, corrupt selected metadata payload,
duplicate track (metadata absent but pixels remain decodable), invalid
index/short output/null/alias/misalignment/address and count overflow.
Linux dynamic export audit found zero internal gateway/borrow names.
Both shell and PowerShell filters passed deterministic tests and real
compiler-generated header diff: remove precisely three private function
declarations and nothing else. Unfiltered SHA
`5a52a872db4dbaa07bc3afc701b82671b7213b56c4c731603610a86358588aa9`, both
filtered SHA `7eb3c0d3337f0f33aaf416cc685bbe72e058536659b43ceeb5923af5879cc913`.
Cross-platform link/runtime remains pending actual CI; no speed claim.

All 103 native frame outputs were independently re-decoded by the exact
calibration candidate at `BLOOD_THREADS=4` and verified against the earlier
three-way exact native SHA-256 rows. No changes in native data were observed.
See `bench/evidence/canon-cr3-frame-calibration-native-recheck-2027-01-01.tsv`.
