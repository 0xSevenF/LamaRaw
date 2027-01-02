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
