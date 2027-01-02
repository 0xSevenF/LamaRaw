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
