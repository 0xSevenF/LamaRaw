# rawler baseline

`src/main.rs` calls rawler's public API only (rawler is LGPL-2.1; no rawler code is copied).

Build:

    cd bench\baselines\rawler
    cargo build --release

Run:

    target\release\rawler-baseline.exe [--runs N] <file> [file...]

Reads the whole file, then times `rawler::decode` (read time reported separately), and prints dimensions, bits per sample, black/white levels, CFA pattern, an FNV-1a 64-bit hash of the raw buffer (u16 little-endian) and median/min decode time over N runs. Output is tab-separated with a header line.
