# Canon native-stage evidence supplement

[Stage evidence ledger](../cameras/coverage/canon_native_stage_evidence.tsv)
keeps exact evidence for explicit native representations and disputed
reference semantics visible alongside the normal
[camera-mode backlog](../cameras/coverage/camera_mode_backlog.tsv).
The ordinary consensus ledger and its required LibRaw-plus-independent
reference check are unchanged. **Do not add these stage rows to the ordinary
consensus count.** A sample can have several output stages or separately
indexed planes, and these are different contracts.

| Stage status | Meaning |
| --- | --- |
| `native_exact` | Physical SHA-pinned raw output checked against the documented equivalent native-stage reference, with geometry and complete output digest. |
| `provisional` | Explicit headerless layout verified physically, but the normal LibRaw-required consensus rule cannot be satisfied. |
| `disputed_explained` | A real difference in reference semantics was reproduced and documented; the ordinary manifest disagreement is retained. |

Current evidence contains twelve native reduced CR2 rasters, six native
binary32 DNG rasters, two indexed planes from one actual CR2 file, two
provisional headerless files and one explained CRW disagreement. For the
reduced and floating files, the normal reference manifest is comparing
unlike rendered/integer stages. The explicit API returns native grouped
Y/chroma or IEEE binary32 bits instead. The full raw dimensions and output
representations are explicit; no effective crop, color sampling,
interpolation, demosaicing or rendering is silently applied. The indexed
primary is already represented in the consensus ledger; the secondary is
additional physical plane evidence rather than another camera sample.

The `test_commit` identifies original actual source evidence, with details
in the linked TSV and format documentation. The joint cloud rebuild was
separately verified as described in
[combined verification](CANON_LEGACY_CLOUD_INTEGRATION.md). These are
physical pixel-stage proofs, not native calibration, metadata parity,
automatic headerless identification, device runtime or universal speed
claims. Preserve source-specific proof and add new rows only after actual
same-stage tests. If an engine cannot produce the same stage, document
that limitation rather than choosing an unrelated matching digest.

Eight additional reduced native checks on the rebuilt combined d9fd44c
snapshot matched every output word against direct Rawler native entropy
and both pinned LibRaw native references. See
[expanded reduced proof table](../bench/evidence/cr2-reduced-combined-expansion-linux-2027-01-01.tsv).
Actual files include 40D, 50D, 1D Mark IV and 5D Mark III sRAW, plus
5D Mark IV, 6D Mark II, 80D and 5DS mRAW. Their separately observed active
reference margins and scan geometries are not assumed to describe a
camera-recorded crop. No standard manifest rows are promoted: 12 native
reduced physical samples, with 19 other reduced sample rows still to
check in the disputed manifest subset.

## Independent evidence integrity gate

Run `pwsh -NoProfile -File scripts/check_canon_native_stage.ps1 -SelfTest`
locally or in CI. It checks the fixed schema, unique `(input SHA-256, native
stage)` keys, licensed physical Canon corpus members and model identity,
positive geometry and coded bit depth, both complete output digests,
status and stage contract, actual tested commit ancestry, and a linked
measurement TSV containing the input SHA-256 and both output hashes on
the same record. Eleven negative controls reject malformed or duplicate
rows, incorrect identities, fabricated digests/commits and invalid paths.
This validates evidence integrity, not a fresh decode: the physical test
results remain bound to the recorded source and reference stages. The
ordinary consensus checker and its counts are unchanged.

Six additional exact indexed CR3 plane records cover R5 and R6 Mark II
cropped dual RAW and an independent uncropped EOS R control. Both planes
of each physical file agree byte-for-byte with both pinned live LibRaw
references; each secondary differs from its own primary. The three
primary raster proofs overlap ordinary sample coverage and must not be
counted again. The corrected indexed active-versus-coded geometry guard
and ordinary primary regression are documented in
[CR3 batch F](CANON_CR3_BATCH_F_PHYSICAL.md). Total: 29 evidence rows,
26 native_exact, two provisional, one disputed-explained.

Eight further actual reduced modes (7D, 5D Mark II, 6D, 60D, 70D, 1D X
Mark II sRAW and 5D Mark III, 7D mRAW) matched all native words against
direct Rawler entropy and both pinned native LibRaw equivalents. The
[current combined recheck](../bench/evidence/cr2-reduced-expansion2-current-recheck-linux-2027-01-01.tsv)
repeated actual full bytes, SHA-256, bounds, finite-budget and concurrent
checks on the latest combined runtime. Twenty of the 31 rendered-disputed
physical reduced-sample rows now have distinct native-stage proof; 11
remain. Supplemental totals: 37 rows (34 native_exact, two provisional,
one disputed_explained). Ordinary consensus totals remain unchanged.

EOS-1D Mark III has a separate `disputed_explained` stage record: the
stored mosaic matches native Rawler and direct entropy bytes exactly;
both live LibRaw versions return a precisely reproduced two-sample
coordinate displacement. The original disputed consensus row and stored
raster remain unchanged. The new native 674/v2 WB and black layout was
separately verified on the combined runtime. See [stage explanation and
calibration](CR2-1D-MARK-III-STAGE.md). Supplemental totals: 38 evidence
rows, 34 native_exact, two provisional and two disputed_explained.

The final eleven selected reduced CR2 cases were checked on latest
combined runtime `e6ee2d80d6975c4b4053a6262e337d9d466b8258`, with all
native words matching both pinned LibRaw equivalent outputs and direct
Rawler entropy, full SHA and FNV, bounded geometry, guard, budget, and
independent-context checks. See [final joint physical
rechecks](../bench/evidence/cr2-reduced-final11-current-recheck-linux-2027-01-01.tsv).
All **31/31** existing selected reduced CR2 physical sample disputes now
have native packed-stage byte evidence. This does not imply a rendered
or interpolated RGB match and does not change ordinary consensus. Total:
49 supplemental evidence rows, 45 native_exact, two provisional and two
explained disputes.

Eleven native indexed **frame** records from one physical R8 burst roll
now confirm exact 6188×4120 coded CFA output on the joint source.
These are distinct frames within a single full-size RAW track, not
secondary dual-pixel tracks or eleven cameras. Only frame0 contributes
one standard consensus sample. See [all joint exact frames](../bench/evidence/canon-cr3-r8-burst-combined-recheck-linux-2027-01-01.tsv)
and [burst scope](CANON_CR3_BURST_TABLE_AUDIT.md). Total: 60 supplemental
records, 56 native_exact, two provisional, two disputed_explained.

Another eight physical dual-pixel CR3 files each have two distinct
indexed native output proofs, jointly rechecked on `7b63d016d2d56ae019e67f0eae1ec8de3072d7b7`.
Their ordinary primary raster agreement counts once per file; sixteen
separate primary/secondary stage rows are retained, not counted as new
cameras. See [joint exact physical dual-plane rechecks](../bench/evidence/canon-cr3-dual-next8-joint-recheck-linux-2027-01-01.tsv).
Totals: 76 stage rows, 72 native_exact, two provisional, two
explained disputes.

The final eight selected non-burst dual CR3 physical inputs received
sixteen additional exact primary/secondary stage records, jointly
rechecked on `f5be0c10ce04205ec95d17f68c01a7cdec240280`; see [joint
physical dual-plane proof](../bench/evidence/canon-cr3-dual-final8-joint-recheck-linux-2027-01-01.tsv).
Totals are now 92 supplemental evidence records, 88 native_exact, two
provisional and two disputed_explained. The eight ordinary samples are
counted exactly once in the standard ledger, not twice for dual planes.

All 103 physically selected Canon burst frames have separate joint
native SHA-256 proofs on runtime `23d8767881de982721f42f0f27e0c57eb41e75b5`,
including all 92 R10 and R7 frames newly added. The same replay checked
their own CTMD native black/WB/normal/specular fields as separate evidence,
not inherited/effective defaults. [Joint frame records](../bench/evidence/canon-cr3-all-burst-frames-joint-linux-2027-01-01.tsv).
Totals: 184 supplemental records, 180 native_exact, two provisional and
two disputed_explained. The standard ledger counts only one primary
consensus row per input (222/268 selected Canon inputs).

### Live verification of the two previously provisional headerless inputs

Both IXY 220F and PowerShot G7 X physical SHA-pinned files now have full
byte agreement between live pinned Rawler 0.9.0, an independent generic
word extraction oracle, and the explicit caller-profile LamaRaw decode
on both the Canon-only and combined V42 runtimes. Eight full output
paths per runtime and 46 malformed/finite checks per runtime pass, with
all negative-output buffers untouched and no traps. Both pinned LibRaw
versions remain unsupported. The combined native-stage records are now
`native_exact` for the explicit headerless stage only; ordinary standard
consensus remains unchanged. Automatic model/layout identification and
native file metadata are still unavailable for these headerless files.
[Physical methods and exact tables](CANON_HEADERLESS_LIVE_RAWLER.md).
The supplemental ledger contains 184 rows: 182 native_exact,
zero provisional, two explained reference disagreements. These rows
include overlapping inputs and indexed planes/frames; the distinct-input
backlog counts only 39 additional native-exact input files.
