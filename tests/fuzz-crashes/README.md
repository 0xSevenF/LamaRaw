# Fuzzer findings

These files are minimized repros of robustness bugs found while building the
mutation fuzzer. They are synthetic TIFF/DNG bytes, not camera photos.

| File | Original failure | Status after the decoder limits |
| --- | --- | --- |
| `oom-huge-dims.bin` | `arena_out_of_memory` trap in `lamaraw.dng.decode` when ImageWidth/ImageLength were 100000×100000 | returns a clean `Corrupt` error |
| `overflow-sample-count.bin` | `integer_overflow` trap in `lamaraw.dng.decode` when width, height and SamplesPerPixel overflowed the sample-count multiply | returns a clean `Corrupt` error |
| `hang-lj92-65535.bin` | decode of a 65535×65535 LJ92 frame ran until the harness timeout | returns a clean `Corrupt` error |
| `huffman-oversubscribed.bin` | `bounds_check` trap in `HuffmanTable.rebuild` when a DHT claimed 8 codes of length 2 | returns a clean `Corrupt` error |
| `sos-huffman-id.bin` | `bounds_check` trap in `decode_tile_into` when SOS named Huffman table id 4 | returns a clean `Corrupt` error |
| `rational-overflow.bin` | `integer_overflow` trap in `tiff.get_u32_vec` when a RATIONAL numerator was near `u32::MAX` | returns a clean `Corrupt` or successful decode without trapping |
| `lj92-cpu-bomb.bin` | 92-byte LJ92 stream claiming 32776×4100 samples ran past the 2 s harness timeout | returns a clean `Corrupt` error |

`lamaraw-dev run-fuzz` replays every `*.bin` in this directory before mutating
new cases. A replay that crashes or hangs fails the job.
