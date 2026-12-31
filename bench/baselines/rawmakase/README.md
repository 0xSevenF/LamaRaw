# RAWmakase baseline

`rawmakase-baseline` calls the public API of `rawmakase-raw` (MIT, https://github.com/pch/rawmakase, `crates/rawmakase-raw`). It depends on it as a git dependency pinned to commit `a007184046fbe5d723e8f3eaa0adf4728fbe96cf`; `rawmakase-cancel` (needed for the `Cancel` argument of `decode`) comes from the same git workspace.

Build (Rust 1.98 or newer, edition 2024):

    bench\baselines\rawmakase\build.bat

which runs `cargo build --release --locked` with `RUSTFLAGS=-C target-cpu=native`.

Run:

    bench\baselines\rawmakase\target\release\rawmakase-baseline.exe [--runs N] [--dump out.raw] <file>...

The tool reads the file into memory (`read_ms`), then times `rawmakase_raw::open` + `rawmakase_raw::decode` (`decode_ms`). `decode` returns the raw sensor samples (`Sensor`, `u16` for every format except floating-point DNGs, which return normalized `f32`), before demosaic. The tool prints dimensions, channels, black/white, CFA and the FNV-1a 64-bit hash of that buffer.
