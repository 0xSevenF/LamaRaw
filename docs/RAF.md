# Fujifilm RAF (experimental, synthetic evidence only)

This prototype integrates a small, deliberately narrow uncompressed RAF subset
with LamaRaw's common raw API. The earlier LGPL RawBlood format branch supplied
the RAF container layout, with LibRaw and RAWmakase source notices retained.
The usual TIFF decoder is reused for the private raw directory. A dedicated
bounds-checked RAF header-record reader validates the big-endian container
pointers, explicit geometry and byte counts before output allocation.

- Embedded classic little-endian TIFF, contiguous raw words (12–16-bit
  declared precision) and tightly packed little-endian 12-bit pairs only.
- Independent 2x2 Bayer phase and 6x6 X-Trans layout from explicit native
  fields. Missing or unverified camera metadata is not invented; black,
  WB, active crop and actual calibrated white remain unverified.
- Serial, parallel, caller-owned byte/typed C ABI and mapped output share
  a checked plan. Native LE16 bands go straight into the demand-zero output
  owner. The packed-pair and word unpack kernels are shared with Sony in
  `src/decoder/packing.blood`, not duplicated or called through another format.
- Finite budgets choose the serial path and account for input/output staging
  in the C ABI. Unknown compression, legacy/SuperCCD, vertical tiles,
  packed-word and padded-row layouts remain unsupported.

The two Blood tests generate exact independent TIFF structures at 32x16 and
1024x300, checking all four combinations of word/packed storage and
Bayer/X-Trans, sample equality, multiple disjoint bands, both memory budgets,
caller padding, short output, corrupt layout and truncated file rejection.
A separate C generator independently writes four deterministic synthetic
fixtures and verifies geometry, CFA and both C ABI output methods with
unlimited/finite memory. Those fixtures are used by the mutation runner.

No physical RAF sample has been verified in this integration. Earlier
RawBlood format-branch performance measurements are historical and do not
establish current LamaRaw parity. The public corpus could not be fetched
during this integration. No camera backlog entry is promoted and no speed/memory
advantage is claimed from synthetic runs alone.

Windows release validation: 90/90 unit tests, all 36 required ABI exports, C and C++ consumers including four generated RAF combinations and five Sony modes (both byte and typed, unlimited and finite budgets), and 1,742 general/format-specific mutation cases completed without findings. No speed claim and no physical support promotion follow from these synthetic tests.
