# Historical public e8 CR3 native observations schema

Scope: `e8c6f3f5ea05fea9d74b18598150551c449e7958`, Blood 0.0.28 generic
release Linux x64. These are historical observed fields, not validation of
a later local capture/preview ABI. Source-only comparison harnesses are
`canon_cr3_native_preview.c` and `canon_cr3_native_preview_reference.cpp`.
They emit only field values, bounded preview offsets/sizes and FNV hashes;
no photo payload, private tag or rendered preview is exported.

Each table row has input SHA-256, engine, row kind, pipe-separated ordered
observed fields, and source scope. For LamaRaw `metadata`, the order is:

1. coded bits, TIFF orientation, exposed white, cpp
2. recorded-crop return status, x/y/w/h
3. CFA return status, rows/cols, the four pattern bytes (0 R, 1 G, 2 B)
4. four black words (sensor RGGB order for these Bayer samples)
5. native WB count, four native RGGB gain words (0 count means absent)
6. optical-black rectangle count, four x/y/w/h words (0 means absent)
7. historical preview count.

`preview_bounds=pass` means invalid index extraction and, when previews
exist, short buffer rejection without modifying canaries. `preview` rows
contain index, width, height, compression, size, FNV-1a, JPEG SOI presence.
The tested e8 preview recognizer did not enumerate CR3 BMFF previews; no
latest-preview failure is inferred.

LibRaw `thumbcount` is the count in its public native thumbnail descriptor
list. `thumb` fields are index, internal format enum, descriptor width,
descriptor height, raw byte offset, raw byte length, stored range FNV-1a
and JPEG SOI presence. Width/height zero means the reference descriptor
did not record those dimensions, not a decoded zero-sized image. No image
was decompressed. All stored ranges were independently bounds checked
and hashed directly from the raw input by two exact public LibRaw builds.

LibRaw `effective` fields are active x/y/w/h, flip, maximum, base black,
four cblack words, four camera-multiplier floats, filters word, color
description. These are **effective reference metadata**, not necessarily
the file's recorded calibration. For Bayer RGBG camera order, reorder the
four entries to RGGB (indices 0,1,3,2) before comparing. For these cases,
the base black plus channel offsets and reordered WB can be compared;
recorded native sensor crop and specular/coded white must not be equated
with a reference active rectangle or normalized/effective maximum.

For batch A, EOS R6 and EOS 850D both passed native full geometry and
packed/typed/borrowed pixel equality with both live references and manifest
consensus. Native RGGB WB matches both references after the documented
reorder for both cases. R6 native black [512,512,512,512] also equals
reference base plus reordered channel offsets. 850D native black
[511,511,511,510] differs from the reference effective comparison
[511,511,510,511]; these are not claimed equivalent. Crop and white
also differ in meaning and are explicitly distinguished. Metadata remains
partial, not complete. Capture EXIF and latest preview descriptors
must be tested against the latest local source independently.

Batch B independently verifies EOS M50, EOS M200, and EOS R8 with the
same proof harness and pinned public source. All three native full mosaic
buffers and all three LamaRaw C ABI output paths matched exact bytes
against both live references and manifest consensus. RGGB WB matches
both references after the documented reorder for all three cases. R8
and M200 native black equals the reference base plus reordered channel
offsets. M50 native black [510,511,511,511] differs from the reference
effective comparison [510,510,511,511]; these are not claimed equivalent.
Crop and white also differ in meaning. Metadata remains partial. R8's two reference thumbnail descriptor ranges do not start
with the JPEG SOI marker even though the internal descriptor type is 4;
the range hashes prove only stored range bytes, not JPEG payload
extraction. No claim is made about the later local preview API.

- [Batch A full physical proof](../bench/evidence/canon-cr3-full-batchA-physical-linux-2027-01-01.tsv)
- [Batch A historical native observations](../bench/evidence/canon-cr3-full-batchA-e8-native-observations-2027-01-01.tsv)
- [Batch B full physical proof](../bench/evidence/canon-cr3-full-batchB-physical-linux-2027-01-01.tsv)
- [Batch B historical native observations](../bench/evidence/canon-cr3-full-batchB-e8-native-observations-2027-01-01.tsv)

## Batch C: eight additional ordinary full C-RAW samples

All eight licensed, input-size/SHA verified samples below matched the full
native pixel geometry and bytes for packed, typed and borrowed ABI
outputs from public e8, both live pinned LibRaw references, and manifest
consensus. The physical table now has separate historical comparison
flags for black versus effective reference values and exact WB.
Native WB matches both references in all eight cases; only three
native black arrays match the reference effective comparison.
Differences are preserved, not reclassified or guessed.

| Camera | LamaRaw native black RGGB | Both LibRaw effective base+channel reordered RGGB | Native WB RGGB (exact against both refs) |
| --- | --- | --- | --- |
| EOS R100 | 2048/2048/2048/2048 | 2047/2048/2047/2048 | 1840/1024/1024/1780 |
| EOS M50m2 | 512/510/510/512 | 510/511/511/510 | 1646/1024/1024/1273 |
| EOS R | 511/510/511/510 | 511/510/511/510 | 1993/1024/1024/1586 |
| EOS R6 Mark II | 512/512/512/512 | 512/512/512/512 | 2189/1024/1024/1332 |
| EOS R10 | 2048/2048/2048/2048 | 2047/2047/2047/2047 | 1953/1024/1024/1649 |
| EOS Rebel SL3 | 511/511/511/511 | 511/511/511/511 | 1886/1024/1024/1641 |
| EOS Ra | 2048/2049/2048/2049 | 2048/2048/2048/2048 | 1245/1024/1024/1765 |
| PowerShot G7 X Mark III | 2048/2048/2048/2048 | 2049/2048/2048/2048 | 1967/1024/1024/2231 |

These are separate semantics, not an assessment of which reference
calibration is preferable; native crop/white are similarly distinguished
from effective reference values in the observations. They demonstrate
partial metadata only and do not claim latest local capture or preview
ABI behavior. No benchmark was recorded for this batch.

- [Batch C full physical proof](../bench/evidence/canon-cr3-full-batchC-physical-linux-2027-01-01.tsv)
- [Batch C historical native observations](../bench/evidence/canon-cr3-full-batchC-e8-native-observations-2027-01-01.tsv)

## Batch D: ten additional ordinary full RAW / C-RAW samples

All ten independently downloaded and input SHA/size verified licensed
public samples match full native geometry, packed byte output, typed
u16 output, borrowed ABI output, actual stored native bytes from both
pinned live LibRaw versions, and the manifest consensus.
Historical RGGB WB matches both references in 10/10 cases. Exposed
native black words match the corresponding reference effective channel
comparison in 4/10; the two R50 V records' zero words do not establish
recorded black calibration. The other differences are preserved.

| Camera / mode | LamaRaw exposed black RGGB | Both LibRaw effective base+channel reordered RGGB | Native WB RGGB (exact against both refs) |
| --- | --- | --- | --- |
| PowerShot G5 X Mark II CRAW | 2048/2048/2048/2048 | 2048/2048/2048/2048 | 2265/1024/1024/1975 |
| EOS R5 C CRAW | 2048/2048/2048/2048 | 2048/2048/2048/2048 | 2461/1024/1024/1756 |
| EOS R50 CRAW | 2048/2048/2048/2048 | 2047/2047/2047/2047 | 1768/1024/1024/1736 |
| EOS M6 Mark II CRAW | 512/512/512/512 | 512/512/512/512 | 1759/1024/1024/1708 |
| EOS R50 V RAW | 0/0/0/0 (not proven native) | 511/511/511/511 | 1869/1024/1024/1633 |
| PowerShot G7 X Mark III RAW | 2048/2048/2048/2048 | 2049/2048/2048/2048 | 1975/1024/1024/2203 |
| EOS 850D RAW | 510/510/511/512 | 510/510/511/511 | 1827/1024/1024/1805 |
| EOS R6 RAW | 512/512/512/512 | 512/512/512/512 | 1849/1024/1024/1678 |
| EOS R50 V CRAW | 0/0/0/0 (not proven native) | 512/512/512/512 | 1742/1024/1024/1774 |
| EOS R3 CRAW | 2044/2039/2041/2040 | 2040/2036/2041/2037 | 1903/1024/1024/1893 |

Batch D also records independent **reference-only** capture observations
using official ExifTool 13.72, commit
`55518f66959d6331402f8b70cd357eb556872eb0`. Reproduce with
`PERL5LIB=/path/to/exiftool/lib perl bench/canon_cr3_capture_reference.pl public.CR3`.
Only standard EXIF tags are read; no GPS, serial, artist or private
identifiers are emitted. The `capture_reference` observation row fields
are raw PhotographicSensitivity, exact ExposureTime, FNumber,
FocalLength, ExposureBiasValue, LensMake, LensModel, SensitivityType,
StandardOutputSensitivity, RecommendedExposureIndex, ISOSpeed,
and resolved sensitivity from the declared available fields. This is
not an older or newer LamaRaw capture-ABI comparison.

The R3 high-sensitivity input independently records PhotographicSensitivity
65535, SensitivityType 2 and RecommendedExposureIndex 204800, proving
reference ISO 204800 from the actual EXIF fields, not file naming.
The exact rational fields are shutter 1/8000, aperture 18/1, focal length
50/1 and bias -2/3. No LamaRaw capture accessor was present in the
tested e8 source; retain that independent expectation for a future
latest-source test.

- [Batch D full physical proof](../bench/evidence/canon-cr3-full-batchD-physical-linux-2027-01-01.tsv)
- [Batch D historical native and independent EXIF observations](../bench/evidence/canon-cr3-full-batchD-e8-native-observations-2027-01-01.tsv)


## Batch E: twelve additional ordinary RAW or CRAW samples

All twelve licensed public fixtures were SHA-256 and size verified. The
full native dimensions and each of packed byte output, typed u16 output,
and borrowed ABI output matched native decoded mosaic bytes from both
live pinned LibRaw references and the manifest consensus. Historical
native white balance matched both references in 12/12 cases; exposed black
matched both effective channel arrays in 2/12 (M200 and G5 X Mark II).
The other calibration differences remain explicit.

| Camera | LamaRaw exposed black RGGB | LibRaw 0.22.3 effective black RGGB | LibRaw 0.23 snapshot effective black RGGB | Native WB RGGB (exact against both refs) |
| --- | --- | --- | --- | --- |
| EOS R10 | 2048/2048/2048/2048 | 2047/2047/2047/2047 | 2047/2047/2047/2047 | 1949/1024/1024/1659 |
| EOS M50 | 510/511/511/511 | 510/511/511/510 | 510/511/511/510 | 1103/1024/1024/1945 |
| EOS C50 | 0/0/0/0 (not proven native) | 0/36/56/73 | 2048/2048/2048/2048 | 2175/1024/1024/1579 |
| EOS M50m2 | 512/511/510/511 | 511/511/510/510 | 511/511/510/510 | 1649/1024/1024/1274 |
| EOS M200 | 511/511/511/511 | 511/511/511/511 | 511/511/511/511 | 1440/1024/1024/1526 |
| EOS R100 | 2048/2048/2048/2048 | 2047/2047/2048/2047 | 2047/2047/2048/2047 | 1836/1024/1024/1786 |
| PowerShot G5 X Mark II | 2048/2048/2048/2048 | 2048/2048/2048/2048 | 2048/2048/2048/2048 | 2260/1024/1024/1986 |
| EOS R8 | 512/512/512/512 | 511/511/512/512 | 511/511/512/512 | 1896/1024/1024/1626 |
| EOS R | 511/510/511/510 | 510/510/510/510 | 510/510/510/510 | 2001/1024/1024/1582 |
| EOS R50 | 2048/2048/2048/2048 | 2047/2047/2047/2047 | 2047/2047/2047/2047 | 1768/1024/1024/1736 |
| EOS Ra | 2048/2049/2048/2049 | 2048/2048/2047/2048 | 2048/2048/2047/2048 | 1244/1024/1024/1765 |
| EOS RP | 513/513/513/513 | 512/512/512/512 | 512/512/512/512 | 1789/1024/1024/2097 |

C50 is a notable reference-version difference: 0.22.3's effective black
channels are 0/36/56/73 versus 2048/2048/2048/2048 in the snapshot. The
public e8 zero words do not establish recorded native black. The snapshot
also expands effective active-area dimensions on the R10, R50 and C50
files relative to 0.22.3. All raw geometry and raw mosaics still match;
these effective calibration/active-area differences are retained in the
observations. No claim is made about a later local calibration, capture,
or preview ABI. Capture tags remain independent reference-only evidence.
The tests were non-timing checks, not a performance benchmark.

For capture rows, literal pipe characters in observed lens strings are
escaped as `%7C` (after percent characters as `%25` if present), allowing
unambiguous field separation without altering the recorded lens name.
The one prior batch D lens row containing a literal pipe is likewise
escaped; this is a serialization correction only, not a changed observed
tag. Parse the field separators first, then reverse the escape.

- [Batch E full physical proof](../bench/evidence/canon-cr3-full-batchE-physical-linux-2027-01-01.tsv)
- [Batch E historical native observations](../bench/evidence/canon-cr3-full-batchE-e8-native-observations-2027-01-01.tsv)
