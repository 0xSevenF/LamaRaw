# Explicit finite native CR3 encoding-3 frame budget

Scope: exact combined public-base `7b63d016d2d56ae019e67f0eae1ec8de3072d7b7` and isolated source candidate `33c7b9756633553d6de03e452675ae9a444a6687`, Linux x86-64, pinned Blood 0.0.28. Only explicit finite, caller-owned burst-frame decode for supported version512, four-plane, 14-bit CFA0, encoding3, three-level, single-tile CRX. The ordinary/mapped/indexed-track paths, all encoding0 modes and unlimited rule retain their former reservation. No generic memory-cap or performance claim. The separate malformed full-track selection issue below must be resolved in the joint candidate before production promotion.

## Allocation accounting

The API's finite budget subtracts borrowed input length and packed u16 output bytes first. The frame decoder separately prechecks a fixed 16 MiB parser reserve. In the scoped finite encoding3 path, `parallel` is false and `decode_crx_target` processes four plane units serially, never runs `Tasks.width`/parallel task dispatch, and transforms interleaved plane slots in-place in native C at the end. `crx_borrow`, `crx_scatter_row` and `crx_reconstruct_encoding3` allocate no additional raster. Blood 0.0.28 ownership rules: plain parameters borrow, indexed Vec/slices are views, no hidden reference counting/deep copy; owning duplication needs explicit clone/to-owned, absent in these decode paths. The pinned release suite checks Vec scalar capacity and cumulative geometric growth of parser IsoBox/u64 vectors across all allowed lengths.

Let coded even width `W`, height `H`, plane width `P=W/2`, plane height `Q=H/2`, each dimension checked by supported header guard (`MAX_DIM=100000`, CRX sample count at most 500,000,000, valid exact single tile and supported profile). All additions/multiplications in new allocation calculation use checked helpers. Let `ceil_div(a,b)` denote integer ceiling:

- One QP map has `ceil_div(W,16) × ceil_div(H,4)` i32 values, so `M=4*ceil_div(W,16)*ceil_div(H,4)`.
- At each of three levels use `w=P,ceil_div(P,2),ceil_div(P,4)`, low `l=ceil_div(w,2)`, high `r=floor(w/2)` (no neighbour halo). Row vector capacity payload is `4*(2*max(1,r)+2*max(1,l)+12*w)` bytes: HL/HH, LH/LL, four full-width row arrays plus ring and pending (4w each). Each of the three high-pass states uses two u8 and two u32 predictors per column; widths `r,l,r`, so `10*(2*r+l)`. Four u64 pending IDs add32 bytes. Sum all three level allocations. `max(1,...)` also covers tiny malformed layouts before the high-pass validation rejects them.
- LL array uses `n=ceil_div(P,8)`, `m=ceil_div(Q,8)`, `4*n*m` bytes. Its initial predictor scratch is at most `10*n` bytes (nonpartial Rice, versus partial's `4*n`), conservatively count it together with all live wavelet row vectors. Final emission row16 is `2*P` plus one i32 scratch.
- For conservatism charge *all four* plane payloads, even though their serial lifetimes do not overlap. Double explicit variable payload for capacity slack `2*(M+4*(LL+LLprep+sum_levels+2*P+4))`, add unchanged fixed 16 MiB parser/descriptor/runtime and small allocation reserve. A finite limit smaller than the resulting number returns `Limit` before decode/output writes. No change to encoding0 or other modes.

The fixed reserve is intentionally retained rather than trying to budget the parser down to a sample-specific measured overhead. The frame parser's `walk_boxes` budget is 4096 across top/moov/track/selected stbl walks, and its explicitly bounded extension/description walks add at most 80 events. It retains bounded IsoBox vectors (24-byte 64-bit layout), three u64 traversal stacks (one track's stack live at any time), no sample-count-sized arrays, validates direct stsz/stsc/stco/co64 data by bounded reads, and frame count <=4096. Pinned capacity test verifies cap <=8*n and sum of every growth capacity <=16*n for all 1..4096 parser vector lengths; thus even charging all visited box vector growth in one parse is <=16*4176*24 bytes. Each track stack entry comes from a visited box or the one initial entry per track (conservative aggregate <=8192 entries, 3 stacks of u64). Their aggregate growth payload <=16*8192*3*8. Two sequential parses (public shape and decoder plan) conservatively sum <9.5 MB for these parser payloads even counting all reallocations, below retained 16 MiB. Fixed codec descriptor counts one tile, 40 bands, one map descriptor, three split-level descriptors per plane; small Vec capacity padding and allocation/runtime bookkeeping use the reserve. The 2x variable payload plus reserve covers size-slack/capacity checks, and actual allocator residency/page rounding is OS-dependent. This is the library's allocation policy, not a hard cap on unrelated process stacks, mappings, allocator arenas or OS resident set. The user-supplied input/output must not overlap. No claim Windows/macOS or device execution from Linux evidence.

For actual R8 burst SHA `4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d`, 161,309,192 input bytes, W6188 H4120, packed output50,989,120 bytes:

| Accounting item | Bytes |
|---|---:|
| QP map | 1,594,440 |
| One plane LL | 399,384 |
| One plane all three level row + high pass states + pending IDs | 384,556 |
| One plane initial LL predictor | 3,870 |
| One plane row16 + one i32 | 6,192 |
| One plane total | 794,002 |
| Map + all four plane payloads | 4,770,448 |
| Double payload + 16 MiB fixed reserve | 26,318,112 |
| Caller input + output + scratch bound | **238,616,424** |

Old scratch reservation `16 MiB + 4*output` was 220,733,696 bytes, total433,032,008; it correctly rejected256 MiB before writes. New calculated policy admits this physical shape under256 MiB by29,819,032 bytes. This is reduced reservation, **not an implementation allocation or speed improvement**.

## Actual finite proof and allocator audit

Two freshly executed pinned native LibRaw builds (0.22.3 `cf02d66eb5c19d4e46df7aee0582e47a4918509a`, 0.23 snapshot `42f89c165763272a5482a254c446337f8048e0df`) independently unpacked frames0/5/10, same entire native u16 LE byte arrays as previous frame proof. The candidate [positive proof harness](../bench/canon_cr3_finite_frame_budget_proof.c) checks same complete bytes, FNV, extra guard sample and no traps: exact calculated threshold238,616,424 and256 MiB on all three. One byte below238,616,423 is `Limit` rc5 on all three with every output sample unchanged. [Finite rows](../bench/evidence/canon-cr3-finite-frame-bound-linux-2027-01-01.tsv) include reference raster SHA256.

Optional isolated [Linux/glibc allocation-event audit](../bench/canon_cr3_frame_alloc_audit_linux.c) interposes dynamic malloc/calloc/realloc/posix_memalign/aligned_alloc/memalign/free, explicit mmap/munmap and pthread_create, after caller input/output/context preallocated, one frame per process. Static fixed tracking data is not allocated during the measured call. Compile on Linux/glibc with `-Wl,--export-dynamic -ldl -pthread` linked to the exact candidate and `src/cabi/support/lamaraw_util.c`. Not a portable allocator API or timing tool; libc-internal VM activity and unrelated baseline stacks/process allocations are not claimed. Baseline binary SHA256 `65f417018ce2a234f99124ec0cc8c4fa9e17427ef23f9dd68da16b3741be7801`, candidate `f84f76d0bcef371b79cb7cb3a9b8ef8ef280f8cf5336f91e7da22856249efd47`. Every successful baseline512 MiB and candidate exact/256MiB call: 197 allocations, 4,681,184 requested bytes cumulatively, 4,681,640 actual usable bytes cumulatively, 2,412,208 peak live tracked bytes, 59,296 residual live at call return, largest allocation1,594,456, zero explicit mmap/thread creation, zero untracked frees/tracker overflow. Below-limit calls: 8 allocations, 1088 bytes requested/usable cumulative, peak776, no output writes. [Allocation rows](../bench/evidence/canon-cr3-frame-allocation-events-linux-2027-01-01.tsv). This corroborates the conservative source allocation accounting; does not establish a hard RSS cap or improve decode throughput.

## Regression and explicit separate blocker

Exact isolated candidate passed `scripts/test_all.sh 3`: Blood check, 119/119 release tests, no skips; complete synthetic C ABI suite, 49 required exports, 8,868 fuzz cases with zero findings (plus deterministic C mutation cases). New synthetic tests verify exact actual formula, odd plane split ceilings, maximum allowed dims100000×5000, rejection of zero/odd/oversized/max-sample-exceeding/unsupported profile/tile/precision, exact and one-below budget, encoding0 original budget, scalar Vec capacity and parser growth. Four independent synthetic encoding0 burst configurations (fixed/variable stsz × one/multiple chunks) external proof of the original ABI total exact threshold and one-below: all exact-tail/unchanged respectively, baseline identical. Eighteen real encoding0 controls (12 ordinary-primary and 6 indexed tracks) rechecked at finite1 GiB, baseline/candidate complete bytes exact and prior proof FNV and SHA256 all unchanged [control rows](../bench/evidence/canon-cr3-frame-budget-encoding0-controls-linux-2027-01-01.tsv).

Actual malformed in-memory mutations (same original public file, no mutated photo output), finite512 MiB baseline and candidate result tables identical. Main CMP1 payload offset54471 was independently identified by version512, W/H6188/4120, tile same, bits14, planes/CFA64, encoding/levels51. Oversize raw width UINT32_MAX, odd width6187, half tile, invalid precision13, levels2, extended median bit, tile header UINT32_MAX, frame index11 and truncated input n−1 reject `Corrupt` rc4 with all output unchanged; short dst rejects `Invalid` rc1 unchanged. **Pre-existing separate selection bug:** main coded width0 (four bytes at payload+8) makes both runtimes silently select smaller preview CRX track, returning SUCCESS shape1624×1080×1 14-bit 11 frames and writing1,753,920 samples, canary intact/no trap. This is not a regression from the budget change. It must be fixed separately by fail-closed declared full-resolution track selection, rather than choosing a smaller preview when main coded geometry is malformed. [Actual baseline/candidate comparison](../bench/evidence/canon-cr3-frame-budget-malformed-baseline-linux-2027-01-01.tsv). The budget patch deliberately does not alter parser selection and does not claim complete malformed-input safety; joint parser fix and tests required before promotion.

## Joint bounded-frame and initial malformed selection guard recheck

Joint source `b74c88e12131e8b4dde10e4c6bcfcee77ca6c5e9` includes the
separate raw-range boundary hardening and the initial largest-declared
burst track selection guard. Blood check, 119/119 release tests, full
C/C++ ABI 49 exports, 160/160 mixed contexts and Linux internal symbol
check passed. Actual frames 0, 5 and 10 accepted the exact calculated
238,616,424-byte limit and 256 MiB budget with full reference bytes
matching, guards intact; one byte below the calculated limit returned
Limit with all output untouched. See [joint physical budget proof](../bench/evidence/canon-cr3-r8-finite-joint-linux-2027-01-01.tsv).
All eleven previously measured malformed or short-output cases now
reject without changed caller samples, including the coded width-zero
case; see [joint malformed proof](../bench/evidence/canon-cr3-r8-malformed-joint-linux-2027-01-01.tsv).
The broader malformed missing/renamed descriptor guard remains a
separate candidate with additional controls. This does not claim a
reduction in actual allocator RSS or throughput, and production/link
checks on other platforms remain pending.
