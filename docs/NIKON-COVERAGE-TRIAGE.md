# Nikon selected corpus triage

The [camera backlog](CAMERA_BACKLOG.md) is the authoritative generated
inventory. As of the seven-file joint physical checkpoint on 2027-01-01
(Linux), Nikon has 152 distinct make/model labels, 142 database rows and
91 labels with 242 pinned public samples (232 NEF, 10 NRW). Exact pixel
evidence exists for seven selected ordinary samples. Three labels have
all *listed* samples exact, four have some listed samples exact, 84 have
samples but no exact proof, and 61 labels are sample-needed. Aliases, hacks,
scanner data and compound labels do not imply unique camera bodies or
support; no unresolved items are removed from the backlog.

| Selected manifest grouping | Agreement | Disputed |
| --- | ---: | ---: |
| Uncompressed | 37 | 3 |
| NEF Compressed/Uncompressed | 1 | 0 |
| NEF Compressed/Uncompressed (reduced to 12 bit) | 10 | 0 |
| NEF Compressed/Packed 14 bits | 5 | 0 |
| NEF Compressed/Unpacked 12 bits | 2 | 1 |
| NEF Compressed/Lossless (includes one NRW) | 0 | 86 |
| NEF Compressed/Lossy (type 1) | 0 | 12 |
| NEF Compressed/Lossy (type 2) | 0 | 80 |
| NEF Compressed/Small | 0 | 3 |
| NEF Compressed/High Efficiency / HE* | 2 | 0 |
| **Total** | **57** | **185** |

Agreement flags are not alone sufficient for consensus. Of the 57,
49 have four successful references, four have three; the others have
only one (two Coolscan nonmosaic and two Z f HE/HE*). The seven proved
ordinary samples are part of the 53 eligible consensus inputs: 46 remain
without direct evidence. Preserve the existing LibRaw-plus-one gate;
do not promote the four one-reference entries. Investigate scanner
color4-image and HE/HE* independently of ordinary Bayer NEF.

The 185 disagreements require separately explicit native stage and
reference semantics. Begin with actual D3/D500 lossless, D2H lossy
type1, 1 J2 lossy type2: compare coded geometry and decoded sample
indices, independently apply the recorded curve, and separately
observe any deterministic dither or reference-effective transform.
Do not alter recorded reference hashes to force agreement. Any proven
native-stage rows need linked input SHA, geometry, FNV and full output
SHA, explicit stage and tested commit, independent basis and distinct
status. They do not automatically count toward standard consensus.

After each representative layout, expand to the remaining physically
available samples. Keep metadata, pixel correctness, benchmark and
runtime platform gates distinct. The 61 missing exact labels and new
shooting modes remain open until licensed public input/identity and
physical native reference evidence establish them. The selected set
is neither a complete public sample catalogue nor exhaustive model support.
