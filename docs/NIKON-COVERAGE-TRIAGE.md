# Nikon selected corpus triage

The [camera backlog](CAMERA_BACKLOG.md) is the authoritative generated
inventory. The selected corpus has 152 distinct make/model labels, 142
database rows and 91 labels with 242 pinned public samples (232 NEF, 10 NRW).
Sixty-one labels are sample-needed. Aliases, hacks, scanner data and
compound labels do not imply unique camera bodies or support; no unresolved
items are removed from the backlog.

For current exact counts consult the generated
[mode backlog](../cameras/coverage/camera_mode_backlog.tsv) and
[model backlog](../cameras/coverage/camera_backlog.tsv). The separate
[Nikon native-stage ledger](../cameras/coverage/nikon_native_stage_evidence.tsv)
records explicit stages when the complete live reference outputs differ.
Do not add those rows to the standard consensus totals. See [NEF.md](NEF.md)
for individual physical and malformed-input proofs.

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
only one (two Coolscan nonmosaic and two Z f HE/HE*). The 53 historically eligible inputs are a candidate queue, not proof;
subsequent live checks can expose differences even where old hashes agreed.
Preserve the existing LibRaw-plus-one gate;
do not promote the four one-reference entries. Investigate scanner
color4-image and HE/HE* independently of ordinary Bayer NEF.

The 185 recorded disagreements require separately explicit native stage and
reference semantics. The first actual D3/D500 lossless, D2H lossy
type1 and 1 J2 lossy type2 files have deterministic native stage
proofs; expand with more versions and camera modes using the same method:
compare coded geometry and decoded sample
indices, independently apply the recorded curve, and separately
observe any deterministic dither or reference-effective transform.
Do not alter recorded reference hashes to force agreement. Two historically
agreed NRW P7700/P7800 entries have separately proved complete stored-word
rasters, but current Rawler shifts the words right by four bits. Retain the
standard consensus gate and preserve all stored bits; the supplemental rows
are not a second count of cameras. Any proven
native-stage rows need linked input SHA, geometry, FNV and full output
SHA, explicit stage and tested commit, independent basis and distinct
status. They do not automatically count toward standard consensus.

After each representative layout, expand to the remaining physically
available samples. Keep metadata, pixel correctness, benchmark and
runtime platform gates distinct. The 61 missing exact labels and new
shooting modes remain open until licensed public input/identity and
physical native reference evidence establish them. The selected set
is neither a complete public sample catalogue nor exhaustive model support.

The previously eligible 53-row selected ordinary/agreed queue has
now been physically tested: 51 standard consensus-exact; the two
P7700/P7800 physical stored-word results are separate due to the
observed native/reference-stage difference. No change to the agreement
rule. Four single-reference rows remain unpromoted and the remaining
recorded disagreements need individual stage evidence. This milestone
does not establish compression, all cameras, full metadata, speed, or
platform parity.

The six additional physical modes in [NEF.md](NEF.md#six-further-deterministic-compressed-native-modes-2027-01-02)
raise the supplemental ledger to ten compressed stages plus two stored-word
stages, all separately verified. Of 185 recorded disagreements, ten now
have deterministic native-stage evidence; the recorded disputes themselves
are retained. The next physical gates cover 14-bit compressed modes and
nonmosaic scanner files. HE/HE* and NEFX must remain distinct rather than
being treated as generic lossless Bayer NEF modes.

Four actual 14-bit compressed inputs now add separate native exact stages
(two identity, two regular-grid lossy; both observed split rows zero),
with strict independent scalar/live reference evidence and fail-closed
physical declaration controls documented in [NEF.md](NEF.md#four-actual-14-bit-compressed-native-stages-and-fail-closed-declarations).
The supplemental ledger is sixteen, without standard consensus promotion.
Unknown explicit compressed14 declarations, HE/HE*, NEFX and scanner
output stages remain independently scoped. No physical nonzero-split
claim; no cross-platform or timing claim from these new stages.

Two native stored-RGB Coolscan IV/V inputs have now been implemented and
physically verified against independent freshly extracted codes and prior
live reference full-raster proof. They remain explicit nonmosaic stages
with distinct output/reference semantics; neither is promoted to the
standard CFA/LibRaw consensus count. [Scanner proof](NIKON_SCAN_REFERENCE.md).
Supplemental native-exact stages: 18; ordinary consensus: 51/242.

Three more exact native type-1 direct stages (D70/D40/D50) have actual
strict scalar and both live pinned LibRaw full native comparison proof,
with independently calculated dither matching recorded Rawler only.
Their specific compressed12 declaration guards and verification are in
[NEF.md](NEF.md#three-further-physical-nikon-12-bit-type-1-direct-entropy-profiles).
Supplemental native-exact stages: 21, standard consensus:51/242. Remaining
direct12 selected D40X/D3000/D80/D60/D2Xs have not been promoted.

D40X and D3000 are now two additional exact, explicitly stored-height
native profiles; both pinned live LibRaw stored-height diagnostic
arrays and independent scalar match, while default active-height
semantics remain a documented disagreement. See [NEF.md](NEF.md#d40x-and-d3000-stored-height-physical-native-stages).
Supplemental native-exact stages: 23; standard consensus 51/242.
Remaining selected direct12 D80/D60/D2Xs are not promoted.

D60 and D2Xs are two more verified direct12 native stages with full
stored scalar and live pinned LibRaw comparison (D60 stored-height
diagnostic; D2Xs ordinary full stored-height result). See
[NEF.md](NEF.md#d60-and-d2xs-direct-native-profiles). Supplement: 25 exact
stages; standard 51/242. D80 remains to be verified separately.

D80 closes the 12 selected type-1 lossy native pixel profiles. The
stored-height diagnostic is distinct from default LibRaw active height;
see [NEF.md](NEF.md#d80-direct-native-profile-and-type-1-queue-closure).
51 ordinary +26 independent native-stage exact = 77 of 242 selected
Nikon corpus inputs with pixel proof; 165 have neither, not unsupported
or unrecognized by inference. Remaining static manifest classes:
lossless12 34, lossless14 46 NEF and one Zf NRW, lossy type2 12-bit
43 and 14-bit 32, Small three, HE/HE* two, E5700 uncompressed12,
D5100 uncompressed14, 5000ED scanner16, P330 unpacked NRW12.
These are triage labels, not claims of observed actual encoding.

First three lossy type2 12-bit selected physical profiles (1 S1,
D300, D300S) now independently native-exact. Remaining same-size
D5000/D90 declarations must be physically observed before enabling
their narrow paths; no earlier proven profile affected by the
guard audit. [NEF.md](NEF.md#first-three-12-bit-type-2-interpolated-native-profiles).
51 ordinary +29 independent native exact = 80/242 selected Nikon
inputs with pixel proof, 162 without either proof; 40 of the
previously listed 43 type2 12-bit input proofs remain.

The D5000 split1037 and D90 split0 physical reference observations
match both pinned live LibRaw full stored rasters and strict scalar.
The cloud reset before a LamaRaw candidate was built; these are
reference-only, not additions to the native-exact ledger.
The selected 1 J1 strict declared raster ends three words short.
Its active 2604-row prefix matches both references, but neither that
prefix nor the observed zero tail proves how the incomplete declared
stored raster should be represented. Keep fail-closed and do not
extrapolate padding or promote the sample.
[Numeric triage](../bench/evidence/nikon-type2-reference-triage-linux-2027-01-02.tsv).

D5000 and D90 reference-only observations above are now superseded
by actual candidate proof: [GitHub run 53306105585](https://github.com/0xSevenF/LamaRaw/actions/runs/53306105585),
full SHA/FNV, 28 guarded ABI, 8 CLI, 48 malformed and 133 release
tests. The 1 J1 incomplete-raster observation stays reference-only.
Nikon selected corpus now 51 ordinary +31 native = 82/242 distinct
inputs with pixel proof, 160 without either; separate metadata and
performance gates remain.

### Pixel-shift capture sets and merged NEFX (separate backlog)

Current selected Nikon corpus has no NEFX fixture. Per-exposure NEF
pixel-shift series (Zf/Z8/Z6III/Z5II/ZR are documented examples, not an
exhaustive list) and NX Studio's premerged NEFX output must have separate
proof. For merged NEFX, the pinned LibRaw 0.22.3 source uses
three meaningful 14-bit samples in a four-slot color4_image buffer.
Verify actual pitch, geometry, and channel order; do not hash a padding
slot, treat the output as Bayer CFA, demosaic, or promise compositing.
Capture-set grouping/order, source exposure metadata, preview bytes,
HLG or bracket/focus variants and large Z8 memory/GPU handoff need
separate evidence. First obtain an approved intact small SDR capture
set and its original NX Studio Save/Save As NEFX; a rendered TIFF is
not an oracle for this native container. Status: not_run; no approved
fixture or decoder comparison exists in this selected corpus.

D3100/D700/D3S actual native pixels already matched the independent
reference before the generic structural guard. Six duplicate-selected
record false accepts have now been fixed and independently rejected;
the candidate preserves all three exact full native arrays. No new
model allowlist or measured speed claim.
[NEF.md](NEF.md#d3100-d700-and-d3s-generic-interpolated-mode-structure-hardening).
85/242 selected Nikon inputs have ordinary or separate native exact
pixel proof (51 standard +34 separate); 157 still lack either.

1 V2, 1 AW1 and Df now have distinct native exact stored-raster proof.
Their verified modern declarations are structural rather than a model
allowlist; V2/AW1 stored-height data differs from default reference
padding. J3/D4 same geometry remains unproven. [NEF.md](NEF.md#nikon-1-v2-1-aw1-and-df-shared-modern-12-bit-declarations).
88/242 selected Nikon inputs have ordinary or separate exact native
pixel proof (51 standard +37 separate); 154 remain without either.

J3 and D4 untested notes above are superseded by exact actual
physical native proof; D7000 generic baseline also verified.
Narrow BE original+modern note compatibility and type7 guard were
verified on D4 and a retained real Df regression, with compatible
in-memory positive controls. No broader unobserved mode claim.
[NEF.md](NEF.md#nikon-1-j3-d4-and-d7000-native-stage-and-be-note-compatibility).
91/242 selected Nikon inputs have pixel proof (51 ordinary +40
separate native exact); 151 lack either, metadata and performance
tracked separately.

D4S, D6 and D500 are now actual native-stage exact. Modern 4420
supports validated structure and bounded even geometry, with
synthetic varied-size proof; D6's distinct 4440 path is nominal12
and coded10, not a generic 10-bit RAW or original-note 4440.
[Physical run 53310877554](https://github.com/0xSevenF/LamaRaw/actions/runs/53310877554)
verified fresh scalar and all candidate native paths across three
actual inputs; no broad unobserved mode, metadata or speed claim.
94/242 selected Nikon inputs with pixel proof (51 standard +43
separate native exact); 148 remain without either.

V3/D750/D7500 selected physical type2 12-bit files are exact native
proofs on the existing generic modern source, no additional decoder
change. V3 stored-height vs ordinary reference padding remains
explicit. [NEF.md](NEF.md#v3-d750-and-d7500-unchanged-generic-modern-decoder-evidence).
97/242 selected Nikon input proofs (51 ordinary +46 separate native
exact); 145 lack either. No wider model/metadata/performance claim.

D3300, 1 J4 and D7100 verified on unchanged generic modern source:
[physical numeric proof](../bench/evidence/nikon-interp-d3300-j4-d7100-native-linux-2027-01-02.tsv)
and full local gates observed before a scratch reset. J4 strict
complete declared raster differs from J1 incomplete entropy;
the 242-input denominator remains unchanged. 100/242 selected
inputs have pixel proof (51 ordinary +49 distinct native exact);
142 without either.

J1 alternate-fixture leads: three distinct raw.pixls.us originals
are separately listed by reference corpus tooling. Current RawDB input size and full
SHA differ or are not confirmed identical; a decoded FNV match
does not prove file identity. Before fetching one alternate,
verify primary per-file license and pin exact digest; compare
strict whole-row extent within declared strip, effective active
crop, default vs full stored reference and warning/error states.
Do not count alternate input as replacing current selected J1
without an explicit roster reconciliation. No alternate tested.
Z6 true nominal12/coded10 observed 0x0051 settings declaration and
native independent scalar/both live LR match FNV a63b22e83bb7c82f,
SHA21a8b49581eca7f29f81f88ba229087b2863456dae2a5775e07077eeaa104630;
baseline unsupported, candidate pending, no ledger promotion.

The Z 6 reference-only row above is now superseded by exact candidate
physical proof ([run 53313936754](https://github.com/0xSevenF/LamaRaw/actions/runs/53313936754)).
Distinct unique 0x0051 typed settings structure, nominal12/coded10,
fresh strict scalar and full CLI/ABI verified native pixels against
previous independent reference digests, 33 negatives,136 release,
full C/50 ABI. No other variant/model promotion.
101/242 selected Nikon inputs now have physical pixel proof
(51 standard +50 separate native exact),141 remain without either.
