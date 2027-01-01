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
maker-note calibration remain unsupported or unverified.

Ordinary, serial, caller-owned byte/typed C ABI and mapped output routes
share the same checked plan. The mapped owner writes directly into
demand-zero pages, with checked disjoint row bands and native LE16
copy for contiguous uncompressed strips; finite budgets decode serially.
Invalid min/max blocks fail through a joined error flag. No second
full-frame buffer is needed. CFA is read from the file when recognized;
native black/WB/active crop are not guessed, and white is a coded
precision ceiling, not verified camera calibration.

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
