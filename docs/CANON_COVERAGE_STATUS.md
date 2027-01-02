# Canon selected physical-input coverage

This report complements the [mode backlog](../cameras/coverage/camera_mode_backlog.tsv)
and [native-stage ledger](../cameras/coverage/canon_native_stage_evidence.tsv).
The [joined sample-status backlog](../cameras/coverage/canon_sample_status.tsv)
contains **one row for every distinct selected SHA-256 input**, with its standard
pixel result, separate native-stage counts, proof links, metadata/performance
status, and next pixel gate. Regenerate it via `scripts/camera_backlog.ps1`;
`-Check` validates freshness without downloading or decoding files.

## How to read the counts

After the five-file V42 combined-source recheck and two live headerless rechecks:

| Mutually exclusive input category | Files | Meaning |
| --- | ---: | --- |
| Standard consensus exact | 227 | All successful recorded references agree, including LibRaw and at least one independent reference. |
| Separate native-stage exact | 39 | 31 reduced CR2, six floating-point DNG and two explicit headerless inputs, exactly verified against the equivalent native representation; not compared to rendered or quantized outputs. |
| Explained reference disagreement | 2 | Actual complete raster comparisons prove different native/reference conventions. |
| Provisional explicit headerless layout | 0 | Both previously provisional inputs now match a live Rawler native decoder and independent bit oracle byte-for-byte; LibRaw remains unsupported. |
| Pending standard proof in this checkout | 0 | The five previously Windows-tested inputs now have linked combined-source results. |
| **Selected files** | **268** | Distinct SHA-pinned physical inputs, not unique camera bodies or all possible camera modes. |

The 227 ordinary results plus the 39 separate native-exact inputs give 266
exact distinct inputs on the cloud checkpoint. The five independently
Windows-tested ordinary files were rechecked on the current combined source
and are now in the standard ledger. Do not add the number of
supplemental *rows* to these input counts: indexed RAW tracks, burst frames,
and primary/secondary outputs can share an input SHA. All selected CR3
standard samples (103/103) are exact, and 103 distinct burst-frame results
are separate evidence. See [native stages](CANON_NATIVE_STAGE_EVIDENCE.md).

## Explicit open Canon work

| Input or work item | Current state | Next verification |
| --- | --- | --- |
| PowerShot G16, S100, S110, S120, SX50 HS (five ordinary CR2 inputs) | Windows and V42 Linux reverified, exact pixels and partial native metadata | [Completed five-file recheck](CANON_CR2_FINAL5_RECHECK.md); continue metadata, performance and platform gates. |
| PowerShot G5 CRW | Both live LibRaw versions exactly match the corrected native output; historical RawSpeed and Rawler match too. The alternative RAWmakase recorded hash is reproduced by omitting the width-2672 low-code correction. | Retain the documented difference; if further evidence is needed, run the exact live reference on the same physical input. [Detailed proof](CRW_G5_DISPUTE.md) |
| EOS-1D Mark III CR2 | Stored mosaic and live Rawler agree exactly; the LibRaw native output is the precisely reproduced flattened two-sample displacement with zero-padded tail. | Preserve stored coordinates and distinguish reference-effective crop; do not change the decoder or tolerate mismatches to force hashes to agree. [Detailed proof](CR2-1D-MARK-III-STAGE.md) |
| IXY 220F and PowerShot G7 X explicit headerless CHDK 12-bit | Full stored words match live pinned Rawler and independent bit oracle; explicit caller-supplied profile and guard proofs exact. Both live LibRaw versions reject. | [Live native-stage proof](CANON_HEADERLESS_LIVE_RAWLER.md); retain strict standard consensus gate and do not infer automatic layout/model detection. |
| Unrepresented camera labels and raw modes | Not all Canon model labels or shooting modes have licensed physical inputs; database records are not evidence of decode. | Keep the [missing coverage triage](CANON-MISSING-COVERAGE-TRIAGE.md) and [corpus discovery](CANON_CORPUS_DISCOVERY.md) unresolved rows until exact physical evidence is available. |
| Metadata, platform and performance | Pixel exactness is separate from recorded/native calibration coverage, embedded preview extraction, concurrency, release CI and speed/memory. | Verify those gates independently. Preserve original native RAW and embedded JPEGs; do not add demosaicing or rendering. |

The backlog remains open while work advances through Nikon, Sony, Fujifilm,
Leica and the remaining brands. An unavailable or stage-mismatched reference
is not a decoding failure by itself, and does not create an ordinary consensus
pass. A native-stage pass is not a claim of full camera-mode, metadata,
platform or performance parity.
