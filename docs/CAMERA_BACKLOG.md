# Camera and RAW-mode backlog

The development order is **Canon, then Nikon, Sony, Fujifilm, then Leica and the remaining
manufacturers**. Work advances one reviewable decoder/metadata milestone at a
time. The objective is independent RAW decoding, not demosaicing or rendering.

## Inventory and evidence

- [Camera backlog](../cameras/coverage/camera_backlog.tsv): one row per case-insensitive
  make/model label from the union of the pinned metadata database and the
  physical public corpus. These are labels, not a count of distinct physical
  camera bodies. Regional aliases and compound names remain separate until
  explicitly reconciled; a missing sample remains a blocker, not a pass.
- [Mode backlog](../cameras/coverage/camera_mode_backlog.tsv): one row per SHA-256-pinned
  physical RAW sample. Formats, compression, bit depth, dimensions, and
  reference agreement are retained from the manifest, including disputed
  samples. Database mode hints (including ISO and dimension overrides) are
  separately listed in the camera backlog; they do not prove a shooting mode.
- [Canon distinct-input status](CANON_COVERAGE_STATUS.md) and [joined sample backlog](../cameras/coverage/canon_sample_status.tsv): classify each physical input once, retaining separate exact native stages, explained disputes, provisional stages and outstanding standard proof. The supplemental ledger is never added to the ordinary consensus total.
- [Evidence ledger](../cameras/coverage/camera_evidence.tsv): only recorded, reproducible
  test evidence. A row identifies the tested source commit, platform, actual
  pixel hash and evidence location. The initial ledger records the verified
  CR2 samples; historical benchmark tables are not automatically promoted.
  Newly tested samples must be recorded with a precise scope and evidence.

| Status | Meaning |
| --- | --- |
| pixel: not_run | No ledger result, even if a decoder exists |
| pixel: exact | Dimensions and decoded u16 LE FNV-1a matched all successful recorded references (at least two including LibRaw) on the tested sample |
| pixel: mismatch / unsupported / error | Observed gap, not a pass |
| metadata: partial | Some independent native metadata fields verified; no claim of complete parity |
| metadata: verified | Agreed full metadata contract independently checked for this sample |
| performance: measured | Reproducible benchmark recorded; not necessarily faster or leaner |
| sample_needed | Database label without a directly matching public fixture |
| all_listed_samples_exact | Every listed sample for the label matched; not all possible shooting modes |

A dash marks an empty field. Reference disagreement is retained in the backlog, not resolved by selecting
whichever library matches. Use [TEST_DATA.md](TEST_DATA.md) for missing samples,
licensing and verification. Do not copy any RAW files into Git.

## Workflow

1. Select the next brand, model and format/mode from the backlog.
2. Locate a licensed public sample; pin input SHA-256 and independent references.
3. Verify decode and metadata against their separate contracts; exercise C ABI,
   malformed inputs, memory bounds and concurrency. Benchmark with repeated
   release runs when relevant. Compare both speed and peak memory.
4. Record the results against the tested source commit in the ledger, including
   mismatches and unsupported inputs. Keep limitations and proof in the format
   documentation. Never count an unsupported or untested row as complete.
5. Regenerate both reports, review the diff and run the freshness check:

```powershell
powershell -NoProfile -File scripts/camera_backlog.ps1
powershell -NoProfile -File scripts/camera_backlog.ps1 -Check
```

GitHub CI checks that the committed reports match the source inventory and
ledger. A new camera or manifest entry therefore cannot silently disappear from
the backlog. The coverage goal extends beyond the pinned database and corpus:
add new cameras and modes as upstream sources and public evidence become
available. No reference database is exhaustive, and a passing sample does not
establish device runtime, metadata parity or support for every file.

## Canon work order

1. CR2 full mosaic RAW: expand across EOS and PowerShot families; investigate
   early layouts, CFA and dual-pixel discrepancies, and maker-note versions.
2. CR2 reduced RAW (sRAW/mRAW): define and prove the reference output contract.
3. CR3 RAW/CRAW: cover standard, dual-pixel, burst and other distinct modes;
   eliminate unsafe global decode state before integration.
4. CRW/CIFF and legacy Canon TIFF RAW (EOS-1D/1Ds); track DNG and unusual modes
   separately. Do not retire Canon's backlog until every known gap is accounted
   for, including sample-needed and disputed cases.

The consensus checker requires two or more successfully recorded references
including LibRaw, and rejects any contradictory successful hash or disputed
manifest flag. For the native CRW G1 row, RAWmakase cannot decode the sample;
the other three reference hashes agree. A positive full-backlog check passed
and isolated negative copies rejected a mismatched RawSpeed hash, a disputed
flag and a one-reference-only row (2027-01-01).

Explicit headerless CHDK profile coverage is a separate capability: a pixel
`exact` row linked to [CHDK.md](CHDK.md) proves the independently verified
raster with the caller-supplied packing and dimensions. It does not establish
automatic file identification or any native capture/calibration metadata.
Eighteen such sample rows have consensus pixel proofs; two further blank-reference
sample layouts are provisional under the existing LibRaw-required consensus rule.

The SX40 HS corpus sample with a `.CR2` catalog extension is also a
headerless CHDK12 dump. Its additional `exact` row is explicit-profile
pixel evidence, not automatic CR2 file support.

For explicit native reduced/float output, secondary indexed planes and
disputed/provisional reference semantics, see the separate
[native-stage evidence supplement](CANON_NATIVE_STAGE_EVIDENCE.md). These
rows are not counted twice and do not weaken the existing consensus gate.

For the distinction between the selected physical corpus, the current
public set index, and unresolved model labels, see the
[Canon corpus discovery audit](CANON_CORPUS_DISCOVERY.md). Inventory overlap
alone does not establish support and extra listed files must be classified
before being added as proof candidates.
