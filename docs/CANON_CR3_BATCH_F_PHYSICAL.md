# Canon CR3 Batch F native physical proof

Tested source: combined public-code snapshot
`d9fd44cba279a64be294392ef3bb6a1ec564149b` (not any unpublished local
application or recent local capture/preview implementation). Blood 0.0.28
(`#de7e0ab5`, store `#b6a0044a`), Linux x64 generic release cdylib; release
CLI `--opt 3 --lto thin`. `blood check`, 47 required ABI exports, and the
synthetic indexed CR3 bounds, invalid index, short buffer and overlap tests
passed. These are non-timing checks.

Each public licensed corpus input was independently verified by its exact
manifest size and SHA-256. Full primary native geometry, packed byte ABI,
typed u16 ABI, disjoint caller-owned borrowed ABI, and both live independent
LibRaw native unpacked rasters match bytes and manifest consensus for all
12 inputs: three ordinary RAW, seven specifically labeled crop/aspect
modes, and two cropped dual-pixel inputs **for primary only**. Native WB
matches both reference camera multipliers after RGBG-to-RGGB reorder in
12/12. Exposed black equals both effective reference channel comparisons
in 8/12. The C50's d9 exposed zero black is absent, not a proven native zero.
Its separately proven v66 candidate records the actual native calibration.
Effective active-area geometry and reference effective maximum are not
equated with native recorded crop or specular/coded white.

The native-observation table follows the field schema described in
[historical native observations](CANON_CR3_E8_NATIVE_OBSERVATION_FIELDS.md),
but source is the exact d9 code above. Independent capture EXIF results use
ExifTool 13.72 public commit `55518f66959d6331402f8b70cd357eb556872eb0`.
The tested code does not have the later local capture ABI, so these rows
are independent reference-only. Literal pipes and percent characters in
field strings are escaped as `%7C` and `%25` respectively. No private tags,
photo payloads or image output are retained in the evidence.

## Cropped dual tracks: base indexed proof remains unverified

Both cropped dual files have two separate native raw planes in both live
LibRaw pins. The primary bytewise and manifest checks passed, but d9's
strict indexed query returned corruption status 4 for **both** indices on
both files. No secondary support claim is made at this baseline.

| Physical file SHA prefix | CRAW sample-entry dimensions (both RAW tracks) | CMP1 coded RAW dimensions (both tracks) | LibRaw primary FNV | LibRaw secondary FNV |
| --- | --- | --- | --- | --- |
| R5 `88497fe7` | 5088×3392 | 5248×3510 | `b66770b8d28d8b02` | `6039bde3e7e371ed` |
| R6 Mark II `deed19ea` | 3744×2496 | 3936×2612 | `be43d848a46f60f5` | `6a910ae0f8747f29` |

The RAW tracks are independent single-sample, nonoverlapping ranges inside
mdat. The differing sample-entry versus encoded dimensions are actual
container/header fields, not guessed crops. The strict equality guard
between these two distinct dimensions explains the base indexed query
failure; the historical primary path has no such equality condition.
The reference table records each index's output SHA-256 and exact raw_count,
and confirms reference secondary outputs differ from their own primary.

## Reference builds and reproducer

Exact public LibRaw 0.22.3 commit
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` and 0.23.0-Snapshot202611
commit `42f89c165763272a5482a254c446337f8048e0df`, GCC 14.2.0,
`-O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB`, no OpenMP. `make -f Makefile.dist
-j4 lib/libraw.a`; archive SHA-256 respectively
`3b7db6368c1147441a66a45e912c7d68350623a5408be9f86c8762c6aeca88ef` and
`5012b3bf43997c333795ee6a32da0f74db72c79f22da80ec5c435ef6f0241b82`.

See the [earlier primary harness reproducer](CANON_LEGACY_TIF_PHYSICAL.md).
The indexed reference sets shot selection before opening, bounds index
against the actual raw_count, calls native unpack (never demosaic), and
writes full raw-pitch-aware little-endian u16 rows. The LamaRaw harness
checks shape, invalid index and short-buffer rejection, tail canary, and
writes exactly the selected native output bytes. Compile independently
against each reference and compare any successful indexed outputs:

```sh
c++ -O3 -std=c++17 -I "$LR" bench/canon_cr3_index_reference.cpp \
  "$LR/lib/libraw.a" -lz -lm -pthread -o build/cr3_index_ref
cc -O3 -std=c11 -I include bench/canon_cr3_index_compare.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw \
  -Wl,-rpath,"$PWD/build" -o build/cr3_index_lama
build/cr3_index_ref public.CR3 /tmp/ref.u16le 1
build/cr3_index_lama public.CR3 /tmp/lama.u16le 1
cmp /tmp/lama.u16le /tmp/ref.u16le
```

- [Full native primary physical proof](../bench/evidence/canon-cr3-batchF-physical-linux-2027-01-01.tsv)
- [Native observations and independent capture references](../bench/evidence/canon-cr3-batchF-d9-native-observations-2027-01-01.tsv)
- [Base indexed physical observations](../bench/evidence/canon-cr3-batchF-indexed-physical-linux-2027-01-01.tsv)

## Indexed geometry correction and separate native-plane proof

Code commit `460bb36dca59de9ab20107a641364994491533d7` keeps the historical
largest-entry primary selection and independent sample range/mdat/overlap
checks. Explicit indexed queries now distinguish a positive CRAW entry
rectangle bounded by CMP1 from the full CMP1 coded RAW dimensions, which
must agree for every full-resolution candidate. A full-size coded
alternative with a different entry rectangle is rejected rather than
silently dropped from the indexed count. Smaller coded previews remain
outside the candidate set. The box budget and 16 full-resolution track
limit still apply. Multi-sample burst rolls are not exposed by this API.

The expanded deterministic C ABI test accepts two equal coded 4×4 RAWs
with 2×2 entry dimensions, rejects oversized and zero entry dimensions,
differing active entry dimensions, differing coded dimensions, invalid
index, short output, overlap and limits, and confirms the legacy primary
still decodes exactly. Blood 0.0.28 `check`, Linux generic release library,
47 required ABI exports, and full release suite 113/113 (zero skips) pass.

For both cropped dual physical files and a separately restored historical
uncropped EOS R control, the candidate now decodes **both** indices to
full native u16 little-endian bytes exactly matching each live pinned
LibRaw shot selection (all three byte buffers compared with `cmp`). The
index zero outputs also match the historical primary packed, typed and
borrowed paths. Index one is distinct from its own primary in all three
files; no calibration or demosaic of the secondary was inferred.

| Physical mode | Native coded dimensions | Primary FNV | Secondary FNV | Status |
| --- | --- | --- | --- | --- |
| EOS R5 cropped CRAW dual | 5248×3510 | `b66770b8d28d8b02` | `6039bde3e7e371ed` | both exact |
| EOS R6 II cropped CRAW dual | 3936×2612 | `be43d848a46f60f5` | `6a910ae0f8747f29` | both exact |
| EOS R uncropped CRAW dual (historical control) | 6888×4546 | `7316f2cf5ea315d1` | `996498456540c8e8` | both exact |

The historical EOS R control was retrieved from the independent CC0
[public distribution](https://github.com/tellodaniel/revelraw-sample-raw-files/releases/tag/v1)
and verified exact original 29,045,112 bytes and manifest SHA
`cfd118af4477ef37538eb953421572a7a5c80694e59764049223107cc0c9ae83`.
It is not a new primary consensus row. Every one of the twelve batch F
legacy primary full mosaic SHA-256 digests also matched the earlier d9
baseline after this change; no primary regression was observed on those
physical inputs. No performance claim is made from these non-timing checks.
The distinct secondary-plane proofs belong in a supplemental native-stage
ledger, not in the primary consensus total.

- [Exact indexed physical stage evidence](../bench/evidence/canon-cr3-indexed-coded-geometry-physical-linux-2027-01-01.tsv)
- [Twelve exact primary regression rechecks](../bench/evidence/canon-cr3-indexed-primary-regression-linux-2027-01-01.tsv)
