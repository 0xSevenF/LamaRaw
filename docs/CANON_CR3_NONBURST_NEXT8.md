# Eight further ordinary non-burst CR3 physical raster checks

Eight previously unverified manifest-consensus, public CC0 inputs were
retrieved at their exact recorded sizes and SHA-256. This cohort covers six
CRAW cropped non-dual variants and two full native RAW variants with
different capture/aspect mode labels. The R5 C MS_BURST-named file is
manifested as an ordinary single RAW image; the filename alone is not a
multi-frame burst-roll claim. The actual strict indexed API reports
count=1 on all eight samples.

Joint candidate tested `e6ee2d80d6975c4b4053a6262e337d9d466b8258`,
Linux x86_64, Blood 0.0.28, Clang/Lld 19.1.7, release
BLOOD_CPU=native, BLOOD_THREADS=8. The root release shared library
was copied into an isolated proof directory before further rebuilds;
SHA-256 `0bd387883115efd28b7dc391de38111c7f53e9e0caed993d24ef01a4c3a343f2`.
Both C ABI consumers were verified through ldd to bind that exact copy.
Their executable hashes:
ordinary `9845cc5ed6156b90fd94ec239d707924cdc458be6c9e0becb71749e7bb4a9e5c`;
indexed `855efffef8887a58737787acc5fe10cb6f44901ba044e65c6b6acd0c7b29b054`.
The previously built direct native pinned LibRaw 0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` and official 0.23 snapshot
`42f89c165763272a5482a254c446337f8048e0df` consumers independently
used shot_select=0 and full raw_image storage, respecting row pitch.

For every file, ordinary byte, typed and borrowed caller-owned output
matched every serialized native u16 LE byte internally; guard checks and
shape query matched. Complete comparison against both live reference
arrays was exact, and FNV matched the existing independent manifest
consensus. Separately, indexed track 0 shape, bit precision, count,
invalid index, short output and trailing guard were checked; the entire
output matched ordinary primary and both live references.

| Camera and mode | Native raster | Native FNV | Indexed tracks |
| --- | --- | --- | ---: |
| EOS R6 CRAW cropped | 3584x2386 | `b1c4a2eef4788db3` | 1 |
| EOS R5 CRAW cropped | 5248x3510 | `95e4f17561fdf027` | 1 |
| EOS RP CRAW cropped | 4032x2656 | `39a60c4efed4e1f4` | 1 |
| EOS R6 Mark II CRAW cropped | 3936x2612 | `f491c769d297ec65` | 1 |
| EOS R CRAW cropped | 4352x2850 | `1c10e786bc9963b6` | 1 |
| EOS R3 CRAW cropped | 3904x2638 | `aa24267013e7e4b6` | 1 |
| EOS R5 C RAW MS_BURST single | 8352x5586 | `3886f02dbd2a3e57` | 1 |
| EOS R5 RAW 1x1 aspect | 8352x5586 | `c651b1d11ca72aa2` | 1 |

The [primary proof TSV](../bench/evidence/canon-cr3-nonburst-next8-primary-linux-2027-01-01.tsv)
records the exact manifest path, sample size/SHA, native geometry,
complete native serialized FNV and SHA plus the two live reference and
manifest FNVs, full byte comparison and exact test source.
The [indexed proof TSV](../bench/evidence/canon-cr3-nonburst-next8-indexed-linux-2027-01-01.tsv)
records separate explicit index-0 same-stage geometry and hashes.

Reproduce with the existing ordinary
[`canon_legacy_tif_compare.c`](../bench/canon_legacy_tif_compare.c)
and indexed [`canon_cr3_index_compare.c`](../bench/canon_cr3_index_compare.c)
C ABI consumers, both linked to the exact tested LamaRaw library and
under pinned Blood runtime; compare their native outputs fully using
`cmp` to the two pinned builds of
[`canon_cr3_index_reference.cpp`](../bench/canon_cr3_index_reference.cpp)
with index zero. Verify the complete input size and SHA, reference
geometry, FNV and native serialized SHA. No raw photos or pixel dumps
are included here. Calibration metadata and performance are not
independently verified in this cohort; no generic support for every
capture/firmware/platform, color conversion or burst-roll claim follows.
