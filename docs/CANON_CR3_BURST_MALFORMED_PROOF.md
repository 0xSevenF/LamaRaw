# CR3 malformed burst track selection proof

Linux x86-64, Blood 0.0.28, LLVM 19.1.7, release, generic CPU; source
`a15885089bb0f2cfe004ca36635b6593316cfed9`. Public licensed CC0 EOS R8 burst
input SHA-256 `4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d`,
161,309,192 bytes. Native RAW track 6188 x 4120 coded, 6000 x 4000 declared;
smaller CRX preview track 1624 x 1080 coded.

A cross-worker in-memory diagnostic verified the pre-fix `7b63d016` baseline:
zeroing the big-endian coded width at CMP1 payload offset 54471+8 caused
frame info and decode to return success, choosing 1624 x 1080 preview and
writing 1,753,920 non-canary samples. The correction ranks CMP1-bearing
tracks by the independent visual sample-entry dimensions first, requires a
unique positive declared area winner, then validates the selected header;
a bad coded dimension cannot demote the real RAW track below the preview.

The same exact diagnostic (`bench/canon_cr3_burst_malformed.c`) now returns
Corrupt (4) for width zero: shape 0/0/0/0/0, zero changed output samples,
intact canary and no trap, at 512 MiB context budget. Ten other malformed
controls retained their previous outcome: width UINT32_MAX, odd width,
wrong tile size, bits 13, levels 2, unsupported extended median, oversize
header, index 11 and truncated input return Corrupt; short destination
returns Invalid (1) with successful shape query. All preserve output.
The diagnostic mutates only memory and does not write any image.

Synthetic C ABI verifies the same no-proxy guard for zero and small nonzero
coded width, zero declared width, equal declared areas, explicit frame and
generic primary rejection. Ordinary/indexed and burst controls pass. Full
Blood suite 117/117. Each of the 11 actual unmodified burst frames retains
previous independent native SHA-256 from the R8 native frame evidence table.
No performance or newly supported camera claim.

## Follow-up descriptor integrity

Source `c4cf45aca8953bd1154d3adc18d49df38555946f` covers a native CMP1
that is absent, renamed, truncated or duplicated, in addition to the prior
coded width guard. A bounded audit of actual CRAW sample entries showed
visual previews use explicit `JPEG` or `HEVC` extensions, often with the
same declared dimensions as the RAW image. Native CRX uses `CMP1` and
normally `CDI1`. The selection distinguishes these explicit visual preview
entries only when there is no native CMP1/CDI1 marker. Unknown or absent
descriptors are not treated as proof of a preview. Both ordinary/indexed
and burst selection require the largest declared native candidate's CMP1.

The expanded in-memory R8 diagnostic renamed CMP1 to `free`, truncated the
CMP1 box to 8 bytes, and changed the adjacent CDI1 tag to CMP1 (duplicate).
All three failed closed (Corrupt 4) in frame and generic primary shape and
decode, zero changed samples, no trap, intact canary. Synthetic absent and
truncated guards passed. 117/117 full release tests, 49 required exports,
all 11 unmodified R8 native hashes unchanged.

The physical control table `bench/evidence/canon-cr3-descriptor-physical-controls-2027-01-01.tsv`
records 37 distinct non-burst CC0 inputs: 37 primary, 37 indexed image zero,
and 19 indexed image one (93 full native byte comparisons), all identical
to the frozen pre-descriptor decoder (`a9734ae2275459da819b705f5d3c7febe72c889a`
tree contains the same tested codec as the earlier 79ed427 source). Primary
C harness also compared packed, typed and caller-borrowed bytes, geometry,
crop, coded precision, orientation, white, CFA and WB/mask presence output.
No new support count or performance claim is made by this regression.

## Joint descriptor, pointer and finite-budget regression proof

Combined source `6da17f24b66e13c0c41f4d39ae13eecec7c8df97` passed Blood
check, 119/119 release tests, full C/C++ ABI 49 exports with no internal
frame gateway dynamic exports, mixed-context 160/160, and the complete
synthetic pointer/burst guards. The actual original width-zero mutation
and the additional renamed, truncated and duplicate selected CMP1 mutations
all rejected with no modified output, canaries/traps clean. All 14 explicit
malformed/short-output cases plus three legacy-primary descriptor checks
match the expected rejections. See [joint physical malformed
proof](../bench/evidence/canon-cr3-r8-descriptor-malformed-final-joint-linux-2027-01-01.tsv).
Actual finite frame threshold probes still pass: exact 238,616,424 bytes
and 256 MiB native output exact; one byte below the calculated bound leaves
all caller output untouched. See [joint finite
proof](../bench/evidence/canon-cr3-r8-finite-final-joint-linux-2027-01-01.tsv).

All 37 actual prior nonburst files independently rechecked: 37 generic
primary, 37 indexed track0 and 19 indexed track1 controls (93 full native
SHA-256 comparisons total) matched the earlier physical evidence exactly.
See [joint descriptor controls](../bench/evidence/canon-cr3-descriptor-joint-controls-2027-01-01.tsv).
All eleven physical R8 burst frames also matched again; [joint native
R8 frames](../bench/evidence/canon-cr3-r8-final-guard-budget-joint-linux-2027-01-01.tsv).
This proves tested Linux behavior and specific malformed cases, not a
claim of all malformed input safety or unrun platform link correctness.
