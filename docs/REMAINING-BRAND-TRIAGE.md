# Next camera brands: selected corpus work queue

This is inventory triage, not a camera-support claim. Counts are derived from
the pinned `corpus/manifest.tsv` and generated camera backlog at
`3c236caf8019a3fbb064abb286245a6eb60691ed`. For current status, use
[camera modes](../cameras/coverage/camera_mode_backlog.tsv) and
[model labels](../cameras/coverage/camera_backlog.tsv). The order is Nikon,
Sony, Fujifilm, Leica, then remaining makers. Earlier unresolved Canon gaps
stay on the backlog, including stage, metadata, performance and missing-input
gates.

| Maker | Database/corpus labels | Labels needing a sample | Selected files | Historically eligible consensus candidates | Single/limited reference | Historically disputed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Sony | 187 | 87 | 194 | 63 | 8 | 123 |
| Fujifilm | 143 | 64 | 145 | 134 | 0 | 11 |
| Leica | 81 | 57 | 36 | 11 | 0 | 25 |

A candidate requires a recorded agreement flag and at least two successful
references including LibRaw. Full live native-byte comparison and all
existing promotion guards are still mandatory. The labels are not counts of
unique physical cameras, and the selected files are not exhaustive shooting
modes. Counts do not include prospective new public sources.

## Sony

- First exercise one physical representative of each already implemented
  ordinary storage mode: uncompressed words, packed-12, and DSC-R1 SR2; then
  the proprietary lossless variants. Check stored geometry and independent
  bit order against full native rasters. SRF and ARQ multi-shot require their
  own capture/output contracts, and verify all native planes separately if
  supported.
- Historical candidate breakdown: 32 uncompressed ARW, one 12-bit packed
  ARW, 28 lossless compressed ARW, one SR2 and one SRF. Sony's 105 ordinary
  compressed ARW disagreements are a priority for explicit-stage
  interpretation, not a license to weaken consensus. Eight Next quality
  variant files have limited reference support. Other compressed/multishot
  disagreements remain distinct.
- For compressed modes, establish recorded tone curve/native residual
  samples independently and identify reference transforms before choosing
  the native output contract. No demosaicing.

## Fujifilm

- 71 uncompressed, 38 lossless, 23 lossy and two unspecified RAF files
  have historical eligible agreement; 11 unspecified RAF files are disputed.
- Expand across Bayer and X-Trans, declared bit depth, ordinary and special
  dual-gain/legacy sensor layouts, including every physically available
  pixel-shift capture/container and its explicit native frame/plane contract.
  Do not equate conversion to DNG or a rendered RGB result with RAF support.
- The [X-T50 native verification](RAF.md) is one existing exact selected
  compressed file. Repeat independent data and metadata proofs by layout.

## Leica

- The selected set contains 15 DNG (10 eligible, five disputed), 20 RWL
  (all disputed), and one eligible RAW. Two DNG rows already have exact
  evidence. Verify current DNG native output against live references; use
  separately bounded Panasonic-derived RAW/RWL modes, not camera-name
  heuristics, for the remaining files.

## Per-file gates

Before promotion follow [engineering standards](ENGINEERING_STANDARDS.md):
SHA-256-pinned licensed public input, complete exact native raster compared
with independent same-stage references, explicit metadata presence and
provenance, full output routes and finite-memory/malformed tests. Portability,
concurrency, embedded JPEG native payload extraction, stage-matched timings,
and memory measurements have independent evidence; never infer these from
pixel agreement. Expand each proven mode before changing manufacturer.
