# Combined legacy Canon cloud verification

This verification uses public base `e8c6f3f5ea05fea9d74b18598150551c449e7958`, not the owner's newer local main. Combined decoder source commit `7b70ccb` is identical to `f5dfaf1ba13d983486b60ba38c317d63c21896cb` under `src/`, `include/`, and `scripts/`; subsequent CR3 changes are proof-only. Blood 0.0.28, Debian LLVM/Clang 19.1.7, Linux x64.

- `blood check` passed; `blood test --release --timeout 20` passed 107/107, zero skipped/refused/failed, using the synthetic and 35 independent TIFF fixtures.
- `scripts/test_c.sh` passed; `scripts/check_abi.sh build/liblamaraw.so` passed 41 required exports.
- Recompiled `tests/c/test_chdk_physical.c` against the combined shared library: all 18 SHA-pinned consensus CHDK files, four caller-supplied profile output modes each (72 observations), exact FNV and full output SHA-256 matching independently obtained reference dumps, finite-budget/strided canaries intact. Rechecked IXY 220F and G7 X in 8 observations; remain provisional under current LibRaw-required consensus rule. Explicit layout does not prove automatic file/model recognition or capture metadata.
- Recompiled `bench/canon_legacy_tif_compare.c` with `src/cabi/support/lamaraw_util.c`: both legacy TIFFs and five CR3 sample rasters (7 observations) exact shape, FNV and independent-reference full output SHA-256, packed/typed/borrowed output comparisons and guards. These do not establish full metadata parity.
- `build/test_pro70` against the SHA-pinned physical input and a freshly emitted LibRaw native dump (SHA `a9f3705510744ae73db28b5db1a821b1218df6ebc5ecc970de86bf7687bcc2c6`) passed all byte/typed/borrowed comparisons, absent native RGB calibration fields, finite budget and guards. Prior pinned Rawler and FlashRaw comparison proven separately.

The original per-sample performance evidence is retained with its original source provenance, not re-attributed to this combined build. No new performance claims; strict stable-machine regression gates and newer local main integration still pending. No fixture payloads are committed.

## Combined second validation

This second joint build also uses historical public base e8c6f3f, with
source commit `f94e57bba3c32e5796f2d3c1e0c7f9a469cd9924`, including the
revised indexed CR2 path and explicit native-f32 DNG. The ordinary CR2
prepare function is preserved; isolated cloud timing controls do not certify
stable-machine no-regression. Exact release test summary: **111/111**,
zero failure/skip/refusal. `blood check`, the full C/C++ ABI consumer suite,
45 required exports, and the actual independently verified 5D Mark IV indexed
C++ physical consumer passed. Both primary and secondary 6880×4544 raw
planes matched all supplied reference bytes, including ordinary primary,
the context budget and guard tests, and distinct-context concurrent calls.

Physical revalidation on the same rebuilt shared library:

- [CHDK](../bench/evidence/canon-combined-chdk-recheck-linux-2027-01-01.tsv):
  72/72 exact observations across 18 consensus inputs; 8/8 provisional
  observations across the two additional headerless layouts. Full output
  SHA and FNV, asserted geometry, all four explicit output paths and guards.
- [Mosaic](../bench/evidence/canon-combined-mosaic-recheck-linux-2027-01-01.tsv):
  17/17 physical files exact (2 TIFF, 13 CR3, 2 integer DNG), width/height,
  FNV and native packed output SHA, plus byte/typed/borrowed consistency
  and guard tests. Pro70 also passed the full actual byte comparator.
- [Native IEEE binary32 bits](../bench/evidence/canon-combined-native-float-recheck-linux-2027-01-01.tsv):
  six input files × parallel/finite output modes = 12/12 native f32 SHA/FNV
  exact to the recorded external native reference; shape, guards and
  short buffer errors checked, ordinary integer probe remains unsupported
  for the native-float API. Native-f32 agreement does not resolve existing
  manifest integer/rendered-stage manifest disputes, which remain unchanged.

The staged ledger is 136/267 exact Canon sample rows on this older public
base (36 newly recorded consensus physical sample checks). This is not a
claim about the newer owner's local main, automatic headerless recognition,
secondary phase/calibration, or complete metadata parity. No new speed claim
is attributed to this combined build. Original isolated measured controls
and limitations remain in their corresponding format proof documents.

## Additional CR3 physical batch D

The unchanged combined runtime source from `f94e57b` was used to recheck the
next ten independently SHA-pinned consensus CR3 files from batch D, each
with packed/typed/borrowed consistency, dimensions, FNV and native full
output SHA-256. [All 10 combined rechecks](../bench/evidence/canon-combined-cr3-batchD-recheck-linux-2027-01-01.tsv)
passed, including a real EOS R3 high-ISO fixture. The ExifTool 13.72
reference capture tag independently verifies ISO204800, not a filename
inference or a claim that the historical e8 capture ABI supports it.
The public-base staging ledger now records 146/267 exact Canon rows.

## Unified native reduced CR2 joint validation

Combined source `52c9711f3669f067414576c3a5c86c3df817ab3c` on the same
historical public base adds the explicit native reduced 422/420 C ABI.
`blood check` and release suite **113/113** passed with both the actual DP
and four actual reduced input/oracle fixtures enabled. Full Linux C/C++
consumer suite and **47 required ABI exports** passed. Actual C++ byte-for-byte
reference checks passed both DP planes and four full native reduced rasters
(50D mRAW, 7D II sRAW, 7D II mRAW with different SOF versus raster geometry,
5D II mRAW). Limits, alias/null/alignment/overflow, guard and separate-context
concurrency checks passed. Rendered manifest disputes remain unchanged.

Rebuilt library also rechecked all previously recorded consensus/provisional
samples and eight further physical CR2-labeled files:

- [27 prior mosaic native samples](../bench/evidence/canon-combined-v4-previous-mosaic-recheck-linux-2027-01-01.tsv)
  exact FNV/full SHA and packed/typed/borrowed consistency.
- [Seven classic CR2 plus one mislabeled explicit CHDK SX40](../bench/evidence/canon-combined-cr2-ordinary-recheck-linux-2027-01-01.tsv):
  all seven actual CR2 containers exact native full raster, SX40 exact
  in four caller-supplied profile paths, not automatic CR2 probing.
- [72 consensus CHDK paths plus eight provisional paths](../bench/evidence/canon-combined-v4-chdk-recheck-linux-2027-01-01.tsv)
  exact full SHA/FNV, plus actual Pro70 byte comparator passed.
- [12 native-f32 output paths](../bench/evidence/canon-combined-v4-float-recheck-linux-2027-01-01.tsv)
  exact full SHA/FNV (six physical input files, parallel/finite), no
  manifest promotion for unlike integer/native-float stages.

The historical public-base ledger now records 154/267 exact Canon rows
(54 additional physical consensus proofs); no claim these are merged into
newer local main. Explicit headerless, secondary phase calibration, all
metadata fields and stable-machine ordinary-path timing still have distinct
requirements. Native reduced isolated benchmark measures 1.80–2.09×
relative to pinned same-stage serial LibRaw and 55–64% lower median peak
process RSS on these four files. Existing speed controls are not certified
on the owner's stable machine; see format-level paired measurements.

## Rebel T3 native calibration follow-up

Joint source `c41343fb7376011b8485ddc13375cf0429f86925` includes only the
additional proven native ColorData size/version branch and targeted C
consumer controls compared with the prior combined runtime. `blood check`,
113/113 release tests, full C/C++ ABI 47 exports, seven actual ordinary
CR2 files full byte/typed/borrowed/full stride/finite/cropped paths and
exact metadata dictionary comparison against the isolated calibration
candidate passed. [Combined recheck table](../bench/evidence/canon-cr2-combined-t3-calibration-recheck-linux-2027-01-01.tsv).
Actual T3 native black [2047,2047,2047,2048], WB [2024,1024,1024,1780],
specular white 15094, crop [72,23,4272,2848] and 4352×2874 full raster
FNV b51e0a5b73ce9ac3 matched; other six metadata dictionaries unchanged.
Indexed DP both planes and all four actual native reduced rasters passed
again. Ordinary paired timing evidence is separately attributed to the
historical source builds; shared-cloud timing drift does not certify
stable-machine regression or a universal memory-win claim.

## Additional CR3 batch E and cloud recovery

Batch E adds twelve individually verified consensus raw rasters on the
historical public e8 source; [batch E physical proof](../bench/evidence/canon-cr3-full-batchE-physical-linux-2027-01-01.tsv)
records all original tested source and reference provenance. Both pinned
live LibRaw versions, full packed/typed/borrowed outputs and manifest
hashes agreed. Native WB agreed for all twelve; native versus effective
black/geometry distinctions are preserved. The cloud workspace reset after
these source-only proofs were saved; the restored combined branch has the
evidence and valid ancestry, but the twelve sample files no longer exist
in cloud scratch. Combined-runtime physical rerun for E remains pending,
not asserted. The ledger now records 166/267 exact Canon rows on the
historical public-base staging, including the twelve separately tested e8
proofs and 54 already jointly rechecked additions. Existing local main and
its more recent tests remain separate; no push or local merge occurred.

## Next eight ordinary CR2 physical rechecks after recovery

The restored rebuilt combined library from exact source snapshot d9fd44c
was used again with eight new SHA-pinned classic CR2 files. All eight
native full rasters matched independently recorded geometry, FNV and
full output SHA-256, with packed/typed/borrowed consistency and guards.
See [joint recheck](../bench/evidence/canon-combined-cr2-ordinary-next-recheck-linux-2027-01-01.tsv).
Separately, the historical e8 proof records both pinned live LibRaw versions,
all seven ABI modes and native/effective fields. Three precise native ColorData
layouts not exposed by the historical base are being tested separately;
this is not a claim about the existing newer local main. The public-base
staged ledger now has 174/267 exact Canon rows (74 additions, 62 jointly
rechecked and 12 historical CR3 batch E awaiting combined rerun).

## Combined three CR2 layouts, C50 and mixed-context verification

Source `9998198e254123bc30581df4d5d0a82da5cb221d` (runtime identical to
`1cde47c7bd44d655e9530110e9350087ec7f81a5`) adds the physical native
ColorData layouts for Rebel T1i, T5, T2i and Cinema EOS C50. The merged
runtime passed Blood check, 114/114 release tests, full C/C++ ABI suite
(47 required exports) and 160/160 mixed independent-context operations
covering 10 native paths, including invalid/limit/guard/error isolation.
All eight physical CR2 files passed seven ABI paths again, full raster
SHA-256 matching pinned reference outputs. The three changed calibration
fields passed actual native C consumer checks; five controls retained
recorded calibration. C50 native black 2048/2048/2048/2048, WB
2118/1024/1024/1638, scalar white 14351 and 7144×4760 raw raster
FNV 1b38ff8dcd08b22d and full SHA-256 matched the independently
recorded native reference. See [combined actual recheck table](../bench/evidence/canon-combined-native-calibration-recheck-linux-2027-01-01.tsv).
No new ordinary-coverage row is implied by retesting these calibration
fixes; C50 ordinary batch F is tracked separately.

The eight-file calibrated CR2 [paired timing](../bench/evidence/canon-cr2-ordinary-next-paired-linux-2027-01-01.tsv)
measured 4.02–6.85× vs pinned serial LibRaw for identical native rasters.
Peak RSS was often higher, and timing variation in both changed and
unchanged files means a strict 1% ordinary-path regression gate is not
certified. No stable-PC, Windows, iOS or Android runtime claim is made.

## CR3 batch F joint primary physical recheck

Twelve additional SHA-pinned CR3 files from batch F passed full geometry,
FNV and output SHA-256 matching both recorded live LibRaw native references,
including seven named crop/aspect modes and two cropped dual-pixel files
(primary raster only). The combined runtime source `145992a4e435affe3e5af444c0deee48bc449699`
was checked again with packed byte, typed u16, borrowed full raster and
canaries. See [joint physical recheck](../bench/evidence/canon-cr3-batchF-combined-recheck-linux-2027-01-01.tsv)
and [original independent reference proof](CANON_CR3_BATCH_F_PHYSICAL.md).
The ordinary ledger on the historical public base rises to 186/267 exact
(86 additional, 74 jointly rechecked; 12 earlier E samples await combined
rerun after the workspace reset). The two cropped dual indexed paths are
not yet promoted; the base failure is documented and a narrow guard
correction is being validated. This is not a newer Windows main claim.

## Cropped CR3 dual indexed geometry correction

Joint source `426e33fbc8ce325af6e8c3566c70100ecf64640a` passed Blood check,
114/114 release tests, full C/C++ ABI 47 exports and the mixed-context
160/160 native operations. The indexed CR3 tests distinguish active sample
entry dimensions from coded full raster geometry and reject zero,
oversized, inconsistent or overlapping tracks. Both cropped dual samples
(R5 and R6 Mark II) plus the uncropped EOS R control passed six actual
indexed checks against both independent reference outputs, including full
SHA-256 and explicitly distinct secondary planes. See [joint indexed
proof](../bench/evidence/canon-cr3-indexed-combined-recheck-linux-2027-01-01.tsv).
All twelve F ordinary primary outputs remained exact after the fix; see
[ordinary path recheck](../bench/evidence/canon-cr3-batchF-after-indexed-fix-linux-2027-01-01.tsv).
The ordinary cloud ledger remains 186/267; the supplemental ledger now
includes the six separate indexed stages (26 native_exact total).
This proves exposed encoded native planes, not dual-pixel demosaic or
phase correction, nor stable-PC performance or device runtime.

## Further eight native reduced CR2 actual proofs

The exact latest combined runtime `426e33fbc8ce325af6e8c3566c70100ecf64640a`
was checked again with eight SHA-pinned native reduced modes: 7D, 5D Mark
II, 6D, 60D, 70D and 1D X Mark II sRAW; 5D Mark III and 7D mRAW. All
native output words, full reference SHA-256 and FNV, limits, guards and
concurrent contexts passed with `BLOOD_THREADS=8`. The three separately
recorded direct reference byte streams shared exactly the same digest.
See [joint native recheck](../bench/evidence/cr2-reduced-expansion2-current-recheck-linux-2027-01-01.tsv)
and [original native-stage proof](../bench/evidence/cr2-reduced-combined-expansion2-linux-2027-01-01.tsv).
Twenty of the 31 reduced CR2 physical sample disputes now have a separate
native-stage exact proof; the rendered-stage manifest entries remain
unchanged. No new ordinary consensus or performance claim is made.

The [indexed CR3 paired timing record](CR3_INDEXED_PERFORMANCE.md) on the
same 426e33f runtime retained all 126 exact timed outputs. All six indexed
physical stages were slower than the fastest matching one-thread LibRaw
reference (1.27–1.82× elapsed); median peak process RSS was 6.8–10.4%
lower. Ordinary-path regression and pool scaling remain separate gates.

## Final eight planned ordinary CR2 physical rechecks

All eight additional classic CR2 files (PowerShot S100V, G9 X, G5 X,
Rebel T6s, T6i, T7i, PowerShot G1 X III, Rebel T7) were rechecked on
combined source `426e33fbc8ce325af6e8c3566c70100ecf64640a`. Seven ABI
paths per physical sample returned byte-exact full native output against
the pinned live reference, including caller-owned borrowed, strided,
finite-budget, cropped byte/typed and guarded output. All eight actual
native metadata dictionaries were identical to the separately tested
historical source, with explicit absence/fallback distinguished in the
original reference proof. See [joint recheck](../bench/evidence/canon-cr2-ordinary-final-combined-recheck-linux-2027-01-01.tsv)
and [independent physical reference checks](CR2-ORDINARY-FINAL.md).
The ordinary selected Canon ledger now records 194/267 consensus-exact
(94 additional on the older public base, 82 jointly rechecked and 12
historical CR3 batch E pending combined recheck after scratch reset).
Five remaining consensus-agreed ordinary CR2 samples have prior evidence
on the newer owner's local branch, not yet integrated or jointly rechecked
here; the remaining disputed reduced/dual/reference stages are separate.
No claim of all Canon cameras, all metadata or performance completion.

## EOS-1D Mark III native calibration and stored-raster dispute

Combined source `e6ee2d80d6975c4b4053a6262e337d9d466b8258` passed Blood
check, 115/115 release tests, full C/C++ ABI 47 exports and 160/160 mixed
context operations. Nine actual classic CR2 rechecks passed all seven
ABI paths, including all eight unchanged control metadata dictionaries.
The 1D Mark III provided native recorded black 1024/1024/1024/1024,
WB 2045/1040/1040/1556; absent explicit white remains precision fallback.
The stored 3984×2622 raster full SHA-256 matches the direct entropy oracle
and recorded live Rawler native bytes; the LibRaw two-sample coordinate
correction was independently reproduced, not silently imposed.
See [joint native recheck](../bench/evidence/canon-cr2-1d3-combined-native-recheck-linux-2027-01-01.tsv)
and [stage-specific explanation](CR2-1D-MARK-III-STAGE.md). Ordinary
consensus remains 194/267; the supplemental record is disputed_explained.

## New physical Canon PowerShot G10 corpus enrollment

The new immutable CC0-declared G10 sample was verified independently
against both live LibRaw versions and Rawler, then jointly rechecked on
`e6ee2d80d6975c4b4053a6262e337d9d466b8258` with seven guarded ABI paths
and full native SHA-256; recorded metadata matches as separately observed.
No code change to the decoder was needed. The narrow public source policy
checks the exact URL, SHA, bytes and identity; ten negative controls pass
and the ordinary independent-reference consensus rule is unchanged.
The selected public-base Canon ledger is now 195/268 consensus-exact,
including the newly located G10 (95 additional relative to the original
100/267 baseline, 83 jointly rechecked additions, 12 historical E proofs).
See [missing coverage triage and licensing provenance](CANON-MISSING-COVERAGE-TRIAGE.md).

## Final eleven native reduced modes: 31/31 selected samples exact

Eleven final actual reduced CR2 sample inputs were independently pinned;
three reference outputs agree full SHA-256, with direct Rawler native
entropy and both pinned LibRaw native equivalents. Source
`e6ee2d80d6975c4b4053a6262e337d9d466b8258` on the combined runtime
passed full native words, guards, limits and independent contexts with
`BLOOD_THREADS=8` for all eleven; see [joint physical
proof](../bench/evidence/cr2-reduced-final11-current-recheck-linux-2027-01-01.tsv).
All 31 selected manifest-disputed native reduced CR2 files now have their
separate exact native-stage proof. The unlike rendered reference manifest
still disagrees, with no interpolation or color conversion performed.
Ordinary consensus remains 195/268; supplemental rows now 49 (45
native_exact, two provisional and two disputed_explained). The earlier
paired timing supports six representative native stages only, not a
universal performance guarantee or a comfortable ordinary regression gate.

## Exact R8 burst native frames and encoding-0 regression

Joint source `7b63d016d2d56ae019e67f0eae1ec8de3072d7b7` passed Blood check,
117/117 release tests, full C/C++ ABI 49 required exports, 160/160 mixed
context operations and bounded synthetic burst-table tests. All eleven
actual R8 native frames passed full exact output SHA-256 against both
pinned reference outputs on this joint runtime; generic primary packed,
typed and borrowed paths match frame0. See [joint burst frame
proof](../bench/evidence/canon-cr3-r8-burst-combined-recheck-linux-2027-01-01.tsv).
Twelve previous ordinary CR3 F samples and six exact indexed planes
remained byte-for-byte unchanged after the encoding-3 codec change;
see [joint encoding-0 controls](../bench/evidence/canon-cr3-encoding0-after-burst-combined-recheck-linux-2027-01-01.tsv).
R8 frame0 is one standard consensus sample; all eleven native frames
are separate supplemental stage records. The cloud selected Canon ledger
now records 196/268 standard exact, with 60 supplemental rows (56
native_exact, two provisional and two explained disputes). Actual frame
calibration was independently observed, but this pixel-only candidate
intentionally does not inherit frame0 metadata. Additional pre-slice raw
pointer hardening and per-frame calibration remain separate gates before
production integration; no device, performance or general encoding-3 claim.

## Eight further ordinary CR3 exact native rasters after burst support

Eight additional ordinary non-burst CR3 inputs (six named CRAW crop
modes, R5 C ordinary RAW in a filename labelled MS_BURST, and one R5
1:1 RAW) passed physical input SHA, both live pinned reference byte
outputs and standard manifest FNV. On joint source
`7b63d016d2d56ae019e67f0eae1ec8de3072d7b7` all eight again returned
byte-exact generic packed, typed and caller-owned borrowed output and
separate indexed track0 with count1. See [joint physical
proof](../bench/evidence/canon-cr3-nonburst-next8-joint-recheck-linux-2027-01-01.tsv)
and [independent proof](CANON_CR3_NONBURST_NEXT8.md). No filename or
as-shot mode label substitutes for actual container observation.
The ordinary selected Canon ledger increases to 204/268, including
85/103 selected CR3 files; metadata and performance remain not_run for
these new eight. Supplemental totals unchanged (60 records, 56 exact).
Some of these may overlap newer owner-local evidence, so this is not a
net-new local merge or device-runtime claim.

## Eight further dual-pixel CR3 physical exact primary and secondary modes

Joint source `7b63d016d2d56ae019e67f0eae1ec8de3072d7b7` repeated eight
actual generic primary packed/typed/borrowed full native outputs and
sixteen distinct indexed track outputs. All 24 paths had exact full raw
SHA-256 and FNV, with both planes agreeing with the previously compared
live LibRaw references. See [joint physical recheck](../bench/evidence/canon-cr3-dual-next8-joint-recheck-linux-2027-01-01.tsv)
and [independent physical and metadata observations](CANON_CR3_DUAL_NEXT8.md).
The ordinary selected Canon ledger increases to 212/268 exact (93/103
CR3). Supplemental stage totals are 76 rows, 72 native_exact, two
provisional and two disputed_explained. Seven ordinary metadata rows
remain partial; the actual PowerShot V1 ColorData v65 historical result
is a specifically observed calibration mismatch on e6, not a pixel
failure. The narrow v65 black/white layout awaits a separate joint
correction and regression proof. No latest local metadata claim.

## Final eight selected non-burst CR3 inputs, primary and both native planes

All eight additional dual CR3 files passed generic primary native
packed, typed and caller-owned borrowed output and both distinct indexed
track outputs on joint runtime `f5be0c10ce04205ec95d17f68c01a7cdec240280`.
Every one of 24 paths returned full exact native SHA-256/FNV against
both previously independently compared live LibRaw versions. See
[joint actual checks](../bench/evidence/canon-cr3-dual-final8-joint-recheck-linux-2027-01-01.tsv)
and [original native/metadata proof](CANON_CR3_DUAL_FINAL8.md). Canon
ordinary selected corpus now records 220/268 exact; CR3 is 101/103,
with the R10 and R7 multi-frame burst rolls remaining. All selected
non-burst CR3 primary mosaics are exact, and indexed secondaries have
separate evidence. V1 RAW and CRAW both have the separately observed
historical v65 native calibration discrepancy, not a pixel problem;
metadata correction and associated rechecks remain a separate gate.
Supplemental totals now 92 records, 88 native_exact, two provisional
and two explained disputes. This does not imply full brand/metadata,
production readiness or performance completion.

## Joint selected Canon burst and calibration closure

Runtime `23d8767881de982721f42f0f27e0c57eb41e75b5`: all 103 selected
burst frame mosaics (R8 11, R10 26, R7 66) match the full independent
native SHA-256 from both pinned LibRaw references. Each frame has a
distinct digest within its roll. Native black, WB, normal and specular
white are independently matched against bounded direct CTMD observations
and both selected-reference opens for all 103 frames, with explicit
presence and untouched output guards. The combined replay
[native C++ burst replay](../bench/canon_cr3_burst_recheck.cpp)
records the independent FNV of the same proven SHA-exact byte sequence;
see [joint evidence](../bench/evidence/canon-cr3-all-burst-frames-joint-linux-2027-01-01.tsv).
The R8 finite frame budget remains exact at 238616424 bytes and 256 MiB,
one byte below rejected with the entire output unchanged on frames 0, 5,
10 ([proof](../bench/evidence/canon-cr3-r8-calibration-budget-joint-linux-2027-01-01.tsv)).
Blood check, 119/119 release tests, full C/C++ ABI 50 symbols and mixed
independent contexts 160/160 pass on Linux. Cross-platform device/runtime
validation is pending actual CI.

Standard selected Canon pixel evidence: 222/268, including 89/126 CR2,
103/103 CR3, 26/29 CRW, 2/8 DNG, 2/2 TIF. The remaining 46 are 31
reduced RAW and six native-float stage disagreements (separately proven
native output), two explained differences, two provisional headerless
layouts and five standard CR2 samples awaiting a joint proof in this
checkout. This is not exhaustive camera support. Missing physical
model/mode samples, complete capture/preview/metadata parity and
same-stage speed/memory checks remain distinct gates. See
[corpus discovery](CANON_CORPUS_DISCOVERY.md), [native evidence](CANON_NATIVE_STAGE_EVIDENCE.md),
and [frame calibration](CANON_CR3_FRAME_CALIBRATION_PROOF.md). Continue
to Nikon physical sample validation while retaining these open gates.

**2027-01-02 follow-up:** All five remaining standard consensus-eligible CR2
inputs passed on the V42 combined runtime; see [five-file independent
recheck](CANON_CR2_FINAL5_RECHECK.md). The strict ordinary total is now
**227/268** (94/126 CR2, 103/103 CR3, 26/29 CRW, 2/8 DNG, 2/2 TIFF).
The remaining 41 selected inputs are 37 separately exact native stages,
two explained reference disagreements and two provisional headerless
layouts. The [distinct-input backlog](CANON_COVERAGE_STATUS.md) keeps
these categories separate, without weakening the reference gate.

Both previously provisional headerless files also now match live pinned
Rawler plus independent full native word extraction and guarded explicit
profile ABI output on the combined V42 build. See [live stage proof](CANON_HEADERLESS_LIVE_RAWLER.md).
The distinct-input status is **227 standard exact, 39 additional native
stage exact, two explained reference-stage disagreements**, with no
selected physical sample unaccounted for. LibRaw-required standard gate
remains unchanged. No automatic headerless recognition or full camera
coverage/metadata/performance claim.
