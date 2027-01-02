# Independent scalar Nikon 12/14-bit and split-stage oracle proposal

Initially prepared as source-only draft. Synthetic execution is recorded
in the checkpoint below; no physical proof or new support claimed.
Exact source context public LamaRaw at
6a6afa8 (with subsequent public evidence-only/packing updates observed).
The existing bench/nef_scalar_native_oracle.cpp is left unchanged for
historical 12-bit proof reproducibility. New standalone
bench/nef_scalar_native_oracle_v2.cpp intentionally does not call
production NEF Huffman LUT, parser or runtime. It uses literal existing
LamaRaw canonical codebook constants, cross-checked read-only against
both authorized pinned public LibRaw native Nikon tables:
0.22.3 cf02d66eb5c19d4e46df7aee0582e47a4918509a and official 0.23
snapshot 42f89c165763272a5482a254c446337f8048e0df, nikon_load_raw and
nikon_read_curve in decoders_dcraw.cpp. Rawler pinned
1da3b50034e37aa57b6d15a16d9567ae15234d50 semantics considered only for
separate informational dither (nef.rs and bits.rs). No third-party
decoder implementation is linked/copied; bit-at-a-time canonical search,
checked wide signed residual/predictor math, explicit curve-domain
construction and stage guard are separate scalar oracle implementation.

## What it proposes to verify

Six valid canonical codebook families: 12-bit lossy, 12-bit shifted after
split, 12-bit lossless, 14-bit lossy, 14-bit shifted after split, 14-bit
lossless. Each Huffman symbol specifies full length low nibble and shift
high nibble. Consume exactly full-shift bits. For shift=0, signed
difference uses ordinary JPEG negative extension. For shift>0, the
discarded-bin midpoint is reconstructed as raw*2^shift+2^(shift-1);
the negative extension subtracts 2^full instead of 2^full-1. Strict
signed predictor uses wider checked arithmetic rather than depending
on wrapping compiler behavior. Vertical parity predictors are initialized
from observed metadata, updated on first two samples of each row, and
preserved across split row; later columns continue corresponding
horizontal parity. Actual nonzero split switches to next lossy
codebook at that row without reader alignment/reset or state reinit.

Nominal coded bits are explicit command-line input (12 or 14) from
independently bounded raw IFD observation, not inferred from filename.
Curve metadata is independently bounded absolute slice with explicit
endian. Accepted oracle candidate version families:
- 0x44/0x10 explicit recorded direct lookup, exact count within nominal
  code domain, complete monotone values and bounds.
- 0x44/0x20 regular grid, nominal 12/14-bit domain, count exact divisor
  of domain, split value observed at byte562, bounded integer interpolation.
- 0x44/0x40 candidate requires nominal14, 4096-entry coded domain,
  exact regular recorded grid and observed split. Tree still uses
  nominal14 (tree3, split tree4), not 12-bit tree.
- 0x46/0x00 or 0x46/0x30 identity candidate, nominal12/14-bit domain.

Unknown metadata versions, 0x49/0x58 displaced header, nonregular
grids, direct fallback 0x44/0x40 and implicit extrapolation rejected.
Type/maker/model/endian flag and raw IFD scope must be verified separately
from actual file metadata before using this oracle; no new runtime gate is
proposed here. 14-bit/split candidates are hypotheses until physical
native exact proof, not existing production support.

## Discrete stage policy, especially split halo

STRICT (default physical native stage): each mathematical predictor must
be within explicitly recorded code-domain entries; no clipping or
unknown values. For regular curves, additionally record how many actual
predictors fall outside pinned LibRaw's observed trimmed-curve permitted
range, without silently modifying direct output. The existing production
strict-domain behavior is unchanged.

Pinned LibRaw native source trims repeated final curve values then
after split allows a signed halo [-16, trimmedLimit+16) before lookup.
Its reference lookup clips to signed nonnegative domain up to 0x3fff.
That is a distinct candidate output convention, and current production
may reject actual out-of-domain codes. Optional explicit
split-reference-halo mode is a diagnostic only: requires observed regular
nonzero actual split; validates reference admitted range at each row,
projects negative to recorded index0, 14-bit upper to 0x3fff. If
recorded coded12 domain endpoint is explicitly present, permits that
endpoint only when it satisfies output precision; never invents
unrecorded intermediate/upper curve entries. Any such unknown reference
behavior is a blocker, not a guessed native sample. If actual strict
predictor fails and diagnostic matches a reference, preserve that
stage mismatch, quantify out-of-domain pixels/actual raw codes and
separate proof; do not relax production bounds on this basis alone.

Optional dither output only in strict even-width stream with observed
24-bit seed; this is the separately labelled Rawler-style informational
observation. It cannot be emitted in halo mode, is not default native
output and never feeds deterministic direct values. Rawler actual
clamping/domain and dither behavior must be verified against the live
pinned reference on every input. The existing historical disputed
manifest FNVs remain intact.

## Later replay (explicit CPU authorization only)

Build standalone C++17 consumer using exact source:
g++ -std=c++17 -Wall -Wextra -O2 bench/nef_scalar_native_oracle_v2.cpp -o build/nef_scalar_native_oracle_v2
Then run build/nef_scalar_native_oracle_v2 --self-test. No self-test
was run during the source preparation. Added independent fixed literal
codeword vectors exercise direct type1 odd width, 12-bit identity long
positive/negative residual, 14-bit tree5 length-8+14-bit payload,
12-bit shifted 0x39 and 14-bit shifted 0x5c (both signs), split tree
switch and parity state continuity, 0x4440 coded12/nominal14
integer interpolation, metadata bounds, malformed split and incomplete
entropy, strict rejection vs explicit signed reference lower/upper
halo, refusal to extrapolate unknown upper entries, separate dither
arithmetic. Compare actual output to literal expected values under
sanitizers later. Test errors never promote proof.

Standalone CLI:
nef_scalar_native_oracle_v2 INPUT ENTROPY_OFFSET ENTROPY_LENGTH META_OFFSET META_LENGTH NATIVE_WIDTH NATIVE_HEIGHT BITS le|be NEW_SCRATCH_PREFIX strict [dither]
or explicitly named split-reference-halo without dither for the
diagnostic mode. Prefix must be unique; exclusive scratch outputs
prevent overwrite. Failure means discard partial output. Outputs
codes.i32le (signed mathematical predictors), in strict mode also
codes.u16le compatible with earlier proof; deterministic direct.u16le
or separately named reference-halo.u16le; separate dither.u16le only
on explicit strict request. Output stage, sampled code extrema,
count outside domain, reference range flag count, exact sample count,
bits consumed/available, split row and final-two-row nonzero count
printed. No output images committed or transferred. Entire declared
raster decoded, not fabricated padding; unused entropy recorded,
but specific tail padding convention must be proved per format.

Regression first: reacquire no samples without explicit network
authorization. With existing authorized exact caches, verify and rerun
the previous four 12-bit physical files (D2H/1J2/D3/D500), exact same
independently bounded metadata/entropy offsets from historical native
proof TSV. Compare all strict code/direct/dither output bytes/hashes to
historical scalar oracle and both freshly pinned native references
(stage-specific Rawler dither comparison). Verify direct FNV, SHA,
consumed bits and final-row geometry exactly. D500 cache absent after
reset: do not imply regression until reacquired/authorized.

Then choose 14-bit identity D3/D500 and actual 14-bit lossy D3/D300
candidate inputs from static plan only after ordinary eligible queue
and network handoff. Independently bound actual 0x96 field and metadata
version/endian/curve layout/split; run strict output first. Compare
complete deterministic native raw words (full raster storage incl row
pitch) byte-for-byte to both pinned live LibRaw 0.22.3 and 0.23.
Record exact input size/SHA, output SHA/FNV, scalar binary/source
commit, code range and actual consumed bits, stage and reference
version. Dither output separately compare only if appropriate and
matches full live pinned Rawler bytes. Do not assign an ordinary
manifest exact row from a distinct dither/native stage. Investigate
reference halo only if an actual strict sample demonstrates need;
preserve signed code/strict rejection, do not change production
until independent evidence. Full runtime/ABI/budget/fuzz/negative
controls remain later implementation requirement.

This proposal contains no actual new camera support, benchmark or
metadata completeness claim. It does not change the public repository,
privacy gate, ordinary consensus ledger or runtime.

## Synthetic execution checkpoint (2027-01-01, Linux)

The isolated oracle compiled with C++17 `-O2 -Wall -Wextra -Werror`
and an independent `-O1 -g -fsanitize=address,undefined
-fno-omit-frame-pointer -Wall -Wextra -Werror` build. Both
`--self-test` runs passed the fixed direct 12/14-bit, split, coded12,
halo, and malformed synthetic checks without sanitizer findings.
The only compilation portability adjustment was an explicit FILE
deleter instead of using a function-pointer type with ignored
GCC attributes. The historical 12-bit oracle remains untouched.
No physical 12-bit regression or 14-bit/split proof was run at this
checkpoint. Do not equate synthetic truth with physical coverage or
change production stage-default semantics.
