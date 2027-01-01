# Sony ARW / SR2 (experimental, synthetic evidence only)

This is the first bounded Sony integration checkpoint. The original LGPL
RawBlood ARW2, uncompressed and packed-12-bit kernels are adapted from
the user's earlier format branch, with the LibRaw and RAWmakase source
notices retained. The shared TIFF parser locates Sony CFA RAW IFDs, rather
than introducing a second TIFF parser. DNG detection still takes
precedence.

The path accepts contiguous sensor strips with exact byte counts and
known geometry: uncompressed u16 words, ARW2 32-sample blocks with a
file-recorded monotonic tone curve, and packed 12-bit little-endian
data. DSC-R1's big-endian word layout is supported by the kernel; no
physical SR2 camera compatibility is claimed yet. Other compression,
ARW1, new lossless/multishot modes, noncontiguous strips and native
maker-note calibration beyond explicitly bounded DSC-R1 uniform levels remain unsupported or unverified.

Ordinary, serial, caller-owned byte/typed C ABI and mapped output routes
share the same checked plan. The mapped owner writes directly into
demand-zero pages, with checked disjoint row bands and native LE16
copy for contiguous uncompressed strips; finite budgets decode serially.
Invalid min/max blocks fail through a joined error flag. No second
full-frame buffer is needed. CFA is read from the file when recognized;
native black/WB/active crop are not guessed, and white defaults to the coded
precision ceiling unless a supported explicit DSC-R1 tag is available.

Two independent Blood tests prove known pixels in all three layouts
(32x16 and 1024x300), serial/parallel/caller/mapped exactness, bounded
memory, short output, malformed blocks and truncated data. The independent
C fixture consumer exercises both byte and typed output, unlimited and
bounded memory. The three generated modes are included in local and
desktop CI mutation runs. No real Sony file has been marked supported:
the public RawDB object store was rate-limited after the Canon batches,
and the independent public sample site was unavailable. The camera
backlog stays unverified until SHA-pinned physical inputs agree with
live reference decoders. No Sony speed or memory comparison is claimed.

Exact committed code `efeac8e57b50010acf969d276b45f5b301fc58d8` passed
87/87 release unit tests on Windows, 62/62 malformed-input edge cases,
12 serial/parallel properties, all 36 required ABI exports, actual C
and C++ checks (including Sony's three synthetic modes in both memory
budgets), and 1,464 targeted/edge mutations (293 CR2, 293 CR3, 290 CRW,
296 ARW, 292 edge) plus the general fuzz smoke run, with no findings.
The exact same Git commit built on Linux x64 and passed both Sony
release tests and the independent C ABI consumer. Android ARM64/API 28
cross-build verified 41 required exports, 16 KiB ELF alignment and
DNG/CR2 consumer linking; SHA-256
`06d65120e6603b04ee83889695c1e0e653611eddc6d88a7133d11a8d9127f63d`.
Android device and iOS runtime remain unverified.

Follow-up oracle commit f98f4de adds two independent C synthetic modes: nonlinear ARW2 curves with nonzero residual steps across all five shift ranges and varying min/max positions, plus DSC-R1 big-endian words. All five generated ABI modes passed both byte and typed buffers under unlimited and finite memory. The same commit bounds shared TIFF SubIFD and tag counts and overflow-safe value access; 88/88 Windows release unit tests passed. This is still synthetic Sony evidence only.

## Explicit DSC-R1 SR2Private calibration (synthetic evidence only)

For DSC-R1 uncompressed words only, the optional private TIFF directory can provide an explicit white and uniform four-site black. The bounded parser caps the encrypted block at 64 KiB and rejects out-of-file, overlapping, misaligned-length or malformed tags and absolute offsets. An explicit raw-IFD white takes precedence over a decrypted value. Nonuniform black is not exposed until the native channel ordering has a physical-reference proof. No default black, WB or crop is invented; other Sony storage modes retain the coded ceiling.

Independent C fixture tests encrypt a deterministic SR2SubIFD, verify 512 uniform black and 16000 white, reject nonuniform black, an out-of-file length, pixel-overlapping offset and corrupted key while preserving all 512 coded pixels. A Blood test matches a fixed 16-byte keystream and rejects malformed encrypted record offsets. The valid generated SR2 fixture is also a mutation seed. This is still not physical-camera verification.
Windows release suite after the calibration change: 92/92 Blood tests, 36 ABI exports, all independent C/C++ consumers including the five metadata scenarios and 901 RAF stripe mutations, 1,775 general/format mutation cases without findings.
