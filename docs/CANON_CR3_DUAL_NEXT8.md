# Eight further physical non-burst dual CR3 files

Joint source `e6ee2d80d6975c4b4053a6262e337d9d466b8258`,
isolated exact Linux release library SHA-256
`0bd387883115efd28b7dc391de38111c7f53e9e0caed993d24ef01a4c3a343f2`,
same native consumers and pinned independent LibRaw 0.22.3 and official
0.23 snapshot as the [ordinary eight](CANON_CR3_NONBURST_NEXT8.md).
Blood 0.0.28, Clang/Lld19.1.7, Linux x86_64, BLOOD_CPU=native,
BLOOD_THREADS=8. All eight public CC0 raw files verified against exact
manifest input size and SHA-256 before native unpack.

Every ordinary full primary mosaic byte, typed and caller-owned borrowed
output was identical to both live pinned LibRaw native raw_image arrays
and matched the independent manifest-consensus FNV. Every explicitly
indexed plane 0 and 1 matched every native byte against both pinned
LibRaw shot_select=0 and shot_select=1 output respectively. Plane shape
and count=2, precision14, invalid index, short-output and trailing
guard checks passed. All 16 planes are exact; all eight secondaries differ
from primary. This does not identify a left/right physical role or
attribute primary calibration to the secondary. No raw images or
decoded buffers are included in Git.

| Model / mode | Native raster | Primary FNV | Secondary FNV |
| --- | --- | --- | --- |
| EOS R CRAW cropped | 4352x2850 | `d9bfbdf4be0dc4e3` | `f49970fba666a7bc` |
| EOS R8 CRAW full | 6188x4120 | `71d22f6fda67a8ae` | `2392b66277d70f19` |
| EOS R6 Mark II RAW cropped | 3936x2612 | `616e40818e82b341` | `8a20fe7fff3b3038` |
| EOS R RAW cropped | 4352x2850 | `ea529916bb314cc7` | `289b7fc2963973e3` |
| EOS R6 Mark II CRAW full | 6188x4120 | `2958f186577dc1d1` | `febdb3893307e70e` |
| EOS R5 CRAW 16x9 | 8352x5586 | `c5fe0de6695a8d2c` | `2d2d495ce1f80a1e` |
| EOS R5 C CRAW full | 8352x5586 | `e6d29e46b17c88aa` | `a253ef6660dd27f8` |
| PowerShot V1 CRAW full | 5928x3944 | `40eb6b79db787548` | `14c39cdc58850fc5` |

[Ordinary proof TSV](../bench/evidence/canon-cr3-dual-next8-primary-linux-2027-01-01.tsv)
and [separate indexed plane proof TSV](../bench/evidence/canon-cr3-dual-next8-indexed-linux-2027-01-01.tsv)
record sample SHA, full native FNV and SHA, reference shapes, coded
precision, image count, exact source and status as literal separate
tab cells. Reproduce with the same ordinary and indexed C ABI consumers,
both direct pinned LibRaw shot_select reference builds and complete
byte comparison. The ordinary manifest may enroll only the primary;
the secondary belongs in the native-stage supplement, not another
ordinary sample.

## Partial primary metadata observations, not parity

The independent [numeric observation TSV](../bench/evidence/canon-cr3-dual-next8-metadata-linux-2027-01-01.tsv)
keeps native LamaRaw observations separate from LibRaw effective calibration
and stored-preview reference ranges. All eight native RGGB WB values match
both LibRaw effective WB values after reordering RGBG to RGGB. Orientation
observed (1, or 8 for the V1) agrees with the corresponding LibRaw flip
(0, or 5). Five of eight native black RGGB quads numerically match both
LibRaw effective black+cblack after reordering; the R6 II cropped RAW
matches 0.22.3 (512 each) but 0.23 reports 511 each, while the EOS R
cropped RAW differs by one in R (native 510 vs effective 509). These
are different stages, not evidence of a native parser error. Native
recorded crop and reference effective margins are kept separate, e.g.
R5 and R5 C native 144/112/8192/5464 vs effective
144/112/8191/5463. No crop normalization is applied. The bounded
direct CTMD v65/v66 ColorData probe did not establish a native word
layout for seven of these files; its nonzero exit is explicitly retained.

**Actual PowerShot V1 CRAW dual calibration gap on this e6 source:**
both independent bounded CTMD public probes find ColorData count=3778,
version 65, WB RGGB 1780/1024/1024/1654, black
512/512/512/512, normal saturation 12535, specular saturation 13036.
LamaRaw e6 reported black 0/0/0/0 and white 16383, while WB matched.
LibRaw 0.23 effective black is 512 each, 0.22.3 effective black plane
offsets differ; neither effective white value is the native specular value.
The exact native raw raster/planes above remain proven. Metadata parity
is **not** established for this file. A later source change must rerun
this exact input against the bounded native words; do not silently
promote earlier e6 evidence.

Stored preview count on this historical C ABI snapshot was zero for all
eight while LibRaw exposed stored ranges. That is a preview API gap/
semantic distinction, not an assertion about the latest unpublished
local project, and no preview equality claim follows. The metadata probe
checks invalid-index guards but no secondary calibration or JPEG
rendering is inferred. No timing is claimed for this cohort.
