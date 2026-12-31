# Benchmarks for additional formats

These results come from format decoders that are being merged into `main`. They were measured separately on the same 8-core desktop CPU (16 threads) running native Windows, and recorded on 2026-12-31. They are not results from a single combined benchmark run. Speedup is the other library's time divided by LamaRaw's time.

Library versions for the general baseline: [BASELINE.md](BASELINE.md). The general baseline reads each file into memory first, excludes file read time from decoding, performs one warm-up decode, and reports the median of 7 warm-cache runs.

| Format | Camera / mode | LamaRaw (ms) | Fastest other library (ms) | Speedup | Output match |
| --- | --- | ---: | --- | ---: | --- |
| Sony ARW | Sony A7 III / compressed ARW2 | 7.88 | 11.45 (RawSpeed) | 1.45× | exact |
| Sony ARW | Sony A7R IVA / uncompressed | 15.32 | 17.65 (RawSpeed) | 1.15× | exact |
| Sony SR2 | Sony DSC-R1 / uncompressed | 2.76 | 2.91 (RAWmakase) | 1.05× | exact |
| Nikon NEF | Nikon D7100 / 14-bit lossless Huffman | 21.65 | 50.71 (RAWmakase) | 2.34× | exact |
| Nikon NEF | Nikon Z6 / 14-bit lossy type 2 | 21.99 | 49.26 (RAWmakase) | 2.24× | exact vs LibRaw |
| Nikon NEF | Nikon D800 / 12-bit uncompressed | 15.82 | 29.42 (rawler) | 1.86× | exact |
| Nikon NEF | Nikon D800 / 14-bit uncompressed | 16.81 | 23.54 (RAWmakase) | 1.40× | exact |
| Nikon NRW | Nikon COOLPIX P7100 / 12-bit uncompressed | 3.93 | 4.70 (rawler) | 1.20× | exact |
| Canon CR3 | Canon EOS RP / C-RAW | 52.36 | 65.28 (LibRaw OpenMP) | 1.25× | exact |
| Canon CR3 | Canon EOS R6 Mark II / sample 1 | 52.02 | 52.27 (LibRaw OpenMP) | 1.00× | exact |
| Canon CR3 | Canon EOS R6 Mark II / sample 2 | 46.27 | 63.36 (LibRaw OpenMP) | 1.37× | exact |
| Canon CR3 | Canon EOS R6 Mark II / sample 3 | 47.94 | 56.65 (LibRaw OpenMP) | 1.18× | exact |
| Pentax PEF | Pentax K-3 II / 14-bit Huffman | 34.64 | 45.70 (RAWmakase) | 1.32× | exact |
| Pentax PEF | Pentax K-5 II s / 14-bit Huffman | 21.49 | 30.93 (RAWmakase) | 1.44× | exact |
| Canon CR2 | Canon EOS 5D Mark IV / lossless JPEG 14-bit | in progress | 107.60 (RawSpeed) | — | — |
| Canon CR2 | Canon EOS 5DS / lossless JPEG 14-bit | in progress | 213.67 (RawSpeed) | — | — |
| Canon CR2 | Canon EOS-1D X / lossless JPEG 14-bit | in progress | 74.58 (RawSpeed) | — | — |

#### Fujifilm RAF

| Format | Camera / mode | LamaRaw (ms) | RawSpeed, same session (ms) | Speedup | Output match |
| --- | --- | ---: | --- | ---: | --- |
| Fujifilm RAF | Fujifilm GFX100 / compressed | 200.7 | 261.2 (RawSpeed) | 1.30× | exact |
| Fujifilm RAF | Fujifilm X-H1 / compressed | 72.7 | 94.7 (RawSpeed) | 1.30× | exact |
| Fujifilm RAF | Fujifilm X-T3 / compressed | 74.3 | 99.7 (RawSpeed) | 1.34× | exact |
| Fujifilm RAF | Fujifilm GFX100 II / uncompressed | 16.1 | 30.7 (RawSpeed) | 1.91× | exact |
| Fujifilm RAF | Fujifilm X-T5 / uncompressed | 6.8 | 12.1 (RawSpeed) | 1.78× | exact |
| Fujifilm RAF | Fujifilm X-T2 / uncompressed | 4.8 | 7.4 (RawSpeed) | 1.54× | exact |
| Fujifilm RAF | Fujifilm F600EXR / 12-bit packed | 1.8 | 7.8 (RawSpeed) | 4.33× | exact |
| Fujifilm RAF | Fujifilm X100S / uncompressed | 3.4 | 5.3 (RawSpeed) | 1.56× | exact |
| Fujifilm RAF | Fujifilm S6500fd / SuperCCD | 1.6 | 17.9 (RawSpeed) | 11.19× | exact |

The Fujifilm RAF benchmark compared LamaRaw only with RawSpeed, measured in the same session. A separate baseline recorded these results for all competing libraries; several were faster than that same-session RawSpeed time. In that separate run, RawSpeed was faster than LamaRaw on GFX100 compressed, and rawler was faster on F600EXR.

| Fujifilm camera / mode | LamaRaw (ms) | Fastest other library in separate baseline (ms) |
| --- | ---: | --- |
| GFX100 / compressed | 200.7 | 197.81 (RawSpeed) |
| X-H1 / compressed | 72.7 | 87.29 (RawSpeed) |
| X-T3 / compressed | 74.3 | 93.54 (RawSpeed) |
| GFX100 II / uncompressed | 16.1 | 25.67 (LibRaw OpenMP) |
| X-T5 / uncompressed | 6.8 | 11.77 (RawSpeed) |
| X-T2 / uncompressed | 4.8 | 7.35 (RawSpeed) |
| F600EXR / 12-bit packed | 1.8 | 1.38 (rawler) |
| X100S / uncompressed | 3.4 | 4.99 (RawSpeed) |
| S6500fd / SuperCCD | 1.6 | 2.60 (RAWmakase) |

## Method by format

### Sony ARW / SR2 and Canon CR3

Median decode times. Competitor times match the general baseline in [BASELINE.md](BASELINE.md). RawSpeed has no CR3 decoder.

### Nikon NEF / NRW

Release build, median of 7 runs, 16 threads. LamaRaw times use parallel decoding with a newly allocated output buffer.

| Camera | Caller-reused buffer (ms) | Serial (ms) | Peak RAM (MB) |
| --- | ---: | ---: | ---: |
| Nikon D7100 | 15.69 | 71.58 | 126.9 |
| Nikon Z6 | 15.70 | 75.99 | 125.0 |
| Nikon D800 12-bit | 5.87 | 36.59 | 131.1 |
| Nikon D800 14-bit | 6.28 | 15.73 | 148.7 |
| Nikon COOLPIX P7100 NRW | 1.01 | 7.29 | 40.0 |

### Fujifilm RAF

Median of 7 runs, `BLOOD_CPU=generic`, on the 8-core / 16-thread desktop CPU. The main RAF table uses LamaRaw's owned-output decoder.

Decoding into a caller-provided buffer:

| Camera | Caller buffer (ms) |
| --- | ---: |
| GFX100 compressed | 194.2 |
| GFX100 II uncompressed | 11.8 |
| X-H1 compressed | 69.2 |
| X-T3 compressed | 75.2 |
| X-T5 uncompressed | 4.3 |
| X-T2 uncompressed | 4.2 |
| F600EXR 12-bit packed | 1.0 |
| X100S uncompressed | 2.5 |
| S6500fd SuperCCD | 0.6 |

Peak working set on the 103 MP GFX100 compressed sample: 315.2 MB (owned output), 313.6 MB (memory-mapped input), compared with 317.1 MB for RawSpeed.

### Pentax PEF

Both Pentax samples matched the reference output in parallel and serial decoding. Competitor times are from the general baseline in [BASELINE.md](BASELINE.md), where RAWmakase was the fastest other library for both files.

### Canon CR2

CR2 is in progress. No finished LamaRaw measurements on this Windows machine are available. The competitor times are from the general baseline in [BASELINE.md](BASELINE.md), where RawSpeed was the fastest library for all three files.

### JPEG

The JPEG decoder is in development and takes about twice as long as libjpeg-turbo. See [PERF-AUDIT.md](../docs/PERF-AUDIT.md).
