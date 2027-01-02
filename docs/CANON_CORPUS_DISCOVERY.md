# Canon physical corpus discovery audit (2027-01-01)

The selected physical corpus is a reproducible testing subset, not the
entire universe of Canon cameras, RAW files, and shooting modes.

A read-only check of the public RawDB set index on 2027-01-01 at 20:40–20:41
UTC used the documented public frontend's list endpoint:

`https://rawdb.dnglab.org/api/sets?maker=Canon&license=CC0%201.0&limit=250&sort=model&order=asc`

The response reported 154 sets, all returned in one page, under `Canon`
with set-level license `CC0 1.0`. There were 153 distinct case-insensitive
model labels (two case variants of the Rebel T7i label). Every one of
those labels was already represented by a SHA-pinned RawDB physical sample
in our selected manifest. The same 153 manifest labels were still in the
public index. This is a label-overlap audit, not a decoder test or an alias
resolution. No uploader names or RAW contents were collected in this report.

| Inventory | Count |
| --- | ---: |
| RawDB CC0 Canon set rows | 154 |
| Distinct case-insensitive labels | 153 |
| Public set-level listed files | 1,763 |
| Selected RawDB Canon physical samples in manifest | 261 |
| Additional listed files beyond selected sample count | 1,502 |
| Labels with additional listed files | 31 |
| Selected manifest supplemental Canon physical CR3 fixtures (other source) | 6 |
| Canon database/corpus labels without a directly matching selected sample | 115 |

See the [aggregated inventory rows](../bench/evidence/canon-rawdb-inventory-2027-01-01.tsv).
Set file counts are not a list of independent camera modes: extra files may
include exposure/ISO repetitions, other capture settings, non-RAW files,
movies or other variants. They are **unclassified**, not automatically
promoted to the physical proof ledger. Individual file licenses, exact
SHA-256, input geometry, raw semantics and reference consensus must be
checked before adding a sample to the manifest. New physical modes,
file-specific calibration, unusual layouts, and differing codec parameters
should be prioritized over redundant scene or ISO repeats. Preserve
exceptions as sample-needed, provisional or disputed rather than claiming
complete brand support from the label overlap.

A second public corpus, [raw.pixls.us](https://raw.pixls.us/), also hosts
RAW fixtures under per-file licenses. Its repository metadata endpoint
returned HTTP 503 at this check; that is an availability limitation, not
evidence that it has no extra Canon samples. Do not fetch a full mirror.
Future discovery should compare license, SHA and distinct mode metadata
before downloading only the additional required fixtures, with paced
requests and no photograph payloads committed to Git.
