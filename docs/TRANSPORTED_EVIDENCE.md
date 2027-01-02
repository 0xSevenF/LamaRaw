# Transported test-commit provenance

The original tested source snapshots were developed in a cloud checkout.
The repository connector transports Git trees and creates new commit
identities, rather than preserving author/committer metadata or the
original commit graph. The first review branch therefore contains 25
content-identical snapshots, including every non-public test source
commit referenced by the three coverage ledgers and the final review
tree. Each tree ID was compared with the original Git tree ID and
the final review tree was independently fetched and compared.

The proof ledgers reference the transported ancestor of the reviewed
branch. The [provenance map](../cameras/coverage/imported_test_commit_provenance.tsv)
records the original tested Git commit ID, transported commit ID,
identical Git tree ID, and base64 of the original Git commit metadata
object (not source files or binary outputs). Tests and original
measurements remain attributed to the original source commits and
artifact digests. Commit identity is not equivalent to tree identity.

CI verifies the original metadata object's Git SHA-1 and tree header,
the transported commit's tree and ancestry, and its named metadata
lines. The original camera-backlog and native-stage ancestry checks
remain mandatory. No camera coverage, metadata correctness, performance
result, or test outcome is promoted merely because of transport.

## Continuing Nikon proof snapshots

After the Canon/initial-Nikon review was merged, the cloud checkout
was restored from the original repository's proof branch. Nine further
exact tree aliases and original metadata objects were checked, extending
the map to 34. The merged main CI verifier and its explicit successful
exit behavior were restored; all 34 mappings, nine provenance negatives,
the original Canon/Nikon stage checks and backlog freshness passed.
The runtime source and tests are byte-identical to the recovered
verified tree; no new measurement outcome was inferred from recovery.
