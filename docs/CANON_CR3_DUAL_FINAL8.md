# Final eight remaining non-burst dual CR3 manifest inputs

Same isolated tested release `e6ee2d80d6975c4b4053a6262e337d9d466b8258`
library SHA-256
`0bd387883115efd28b7dc391de38111c7f53e9e0caed993d24ef01a4c3a343f2`,
same pinned independent LibRaw 0.22.3 and official 0.23 snapshot,
same Linux x86_64 and runtime and native C consumers as
[dual next8](CANON_CR3_DUAL_NEXT8.md) and
[ordinary next8](CANON_CR3_NONBURST_NEXT8.md).
All eight public CC0 inputs verified their exact manifest sizes and
SHA-256. The complete ordinary native mosaic matched both live
reference shot_select=0 arrays byte for byte and the independent
manifest-consensus FNV. All byte, typed and borrowed native paths
matched with shape and caller guards. Explicit indexed plane 0 and 1
each independently matched every native byte against both pinned live
LibRaw shot_select references, with exact shape, coded precision14,
count2, invalid-index and short-output/guard checks. All 16 planes are
exact; all eight secondaries differ from primary. As before, no left/right
physical role or secondary calibration is inferred.

| Camera and mode | Native raster | Primary native FNV | Secondary native FNV |
| --- | --- | --- | --- |
| EOS R5 RAW cropped | 5248x3510 | `391559946f35879a` | `e35f194d5ae19c2e` |
| EOS R8 RAW full | 6188x4120 | `0c478869ee21455d` | `bacf9789ffdcc03c` |
| EOS R6 Mark II RAW full | 6188x4120 | `1ea0c746f3e46947` | `02f68dfc65a20f3d` |
| PowerShot V1 RAW full | 5928x3944 | `7f552f6a265054ee` | `358544c76f27c9f1` |
| EOS R RAW full | 6888x4546 | `62881efa1ae0aab4` | `23ff0e819304ad6a` |
| EOS R5 RAW 16x9 | 8352x5586 | `1149c8068e1240f7` | `5140df2536fa8f27` |
| EOS R5 C RAW full | 8352x5586 | `9a705009b572478b` | `6581ffef491373ae` |
| EOS R7 RAW full | 7128x4732 | `c366b91c284c813c` | `fa895fcb03026fa0` |

[Complete primary proof TSV](../bench/evidence/canon-cr3-dual-final8-primary-linux-2027-01-01.tsv)
and [separate indexed plane proof TSV](../bench/evidence/canon-cr3-dual-final8-indexed-linux-2027-01-01.tsv)
preserve exact sample SHA, full native FNV and serialized SHA, geometry,
mode counts and source commit as separate literal columns. Reproduce
with the existing ordinary/indexed native C consumers and both pinned
direct LibRaw reference consumers, exactly as described for the previous
eight. Do not count secondary as another ordinary manifest sample.
With the previous eight ordinary and eight dual inputs, **all 24 remaining
non-burst CR3 manifest inputs in this historical cloud backlog** now
have physically exact primary native proof on the named source, with
32 explicitly indexed dual-plane comparisons across the 16 dual files.
This is not a burst-roll proof, independent metadata parity statement,
or a claim about every local/latest source or camera capture variant.

## Partial metadata observations

The [numeric metadata observation TSV](../bench/evidence/canon-cr3-dual-final8-metadata-linux-2027-01-01.tsv)
retains native and effective reference fields separately. All eight
native RGGB WB quads match both LibRaw effective WB observations after
RGBG-to-RGGB reordering; orientation (1, or 8 for V1) agrees with
corresponding LibRaw flip (0, or 5). Three of eight native black quads
numerically match both effective black+cblack after channel reorder.
The R8/R6II/R7 full RAW and EOS R full RAW differ by one or low counts
at particular channels; this does not by itself prove a native parser
defect because effective calibration is a separate stage. Native recorded
crop differs from effective reference margins in all eight (e.g. R5 crop
144/108/5088/3392 vs 144/108/5087/3391); do not silently apply a crop.

**Second actual PowerShot V1 native calibration mismatch on e6**:
the distinct V1 RAW dual physical sample, SHA
`687e03beed13b61e87828d71f2031f154fe054253cfaa1bead27d68f77140bd8`,
both bounded direct CTMD probes agree with the preceding V1 CRAW dual
case: ColorData version65, 3778 words, native black at 0x290 and alternate
0x17f both 512/512/512/512; WB at 0x69 is 1780/1024/1024/1654,
normal saturation word0x294 12535, specular word0x295 13036.
The independent LibRaw0.23 observation agrees with the native words
before its own effective changes (unpacked effective black511 each).
LibRaw0.22.3 older v65 field interpretation differs substantially
(normal148/specular160, black0/44/87/121), so the direct bounded CTMD words
are decisive here; avoid substituting older effective values for native.
LamaRaw e6 returned black0/0/0/0 and white16383; WB matched. The native
pixel arrays remain exact, but calibration parity is not established.
A targeted subsequent source change must rerun these two distinct
physical hashes. Seven other files did not meet this narrow v65/v66
direct-probe layout; retain their explicit nonzero exits without guessing.

The historical e6 preview query returned zero count on all eight while
both independent references exposed stored ranges. This is an existing
historical snapshot gap/semantic distinction, not a claim about the
unpublished latest local version. No preview rendering, secondary
calibration or timing is claimed. No images or pixel dumps in Git.
