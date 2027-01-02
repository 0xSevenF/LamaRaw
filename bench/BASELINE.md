# Baseline results

Machine: 8-core desktop CPU (16 threads), Windows 11, native (no WSL).
Date: 2026-12-31. Updated after adding LibRaw single-thread vs OpenMP, RawSpeed and RAWmakase.

| Baseline | Version | Build |
| --- | --- | --- |
| libraw-st | LibRaw 0.22.3, built from source without OpenMP | `bench/baselines/libraw/build_libraw.sh` + `build.bat`, MSYS2 mingw64 g++ 16.2, `-O3 -march=x86-64-v3`, static |
| libraw-omp | LibRaw 0.22.3, built from source with OpenMP (`-fopenmp -DLIBRAW_FORCE_OPENMP`) | same flags, static, needs `libgomp-1.dll` |
| rawler | rawler 0.8.0 (crates.io) | `cargo build --release` in `bench/baselines/rawler` (Rust 1.98, MSVC, default target CPU) |
| rawspeed | RawSpeed develop `f04002f` (2026-12-29), OpenMP | `bench/baselines/rawspeed/build.bat`, MSYS2 mingw64, Release `-O3 -march=native`, OpenMP on, static librawspeed |
| rawmakase | RAWmakase `rawmakase-raw` 0.1.0, git rev `a007184046fbe5d723e8f3eaa0adf4728fbe96cf` (MIT) | `bench/baselines/rawmakase/build.bat`: `cargo build --release --locked` with `RUSTFLAGS=-C target-cpu=native` (Rust 1.98, MSVC) |

## LibRaw and OpenMP

The MSYS2 mingw64 LibRaw package used in phase 1 ships both `libraw-25.dll` and `libraw_r-25.dll`, and both depend on `libgomp-1.dll`. The `_r` suffix means the reentrant library, not "no threads"; it is not an OpenMP switch. On MinGW, LibRaw only turns on its OpenMP code when `LIBRAW_FORCE_OPENMP` is defined (`libraw/libraw_types.h`), so a MinGW build needs `-fopenmp -DLIBRAW_FORCE_OPENMP`. The installed package library does contain OpenMP calls (crx, fuji_compressed, pana8, demosaic, ...), so the phase 1 LibRaw numbers were the OpenMP build.

For this rerun LibRaw 0.22.3 was built twice from source, once without OpenMP and once with it, and the baseline tool was linked statically against each.

## Method

- Every tool reads the whole file into memory first (`read_ms_median`), then times container parsing, metadata and decompression into the raw sensor buffer (`decode_ms_median`). No demosaic, no postprocessing.
  - LibRaw: `libraw_init` + `libraw_open_buffer` + `libraw_unpack`.
  - rawler: `rawler::decode` on the file bytes in memory.
  - RawSpeed: `RawParser` + `getDecoder` + `decodeRaw` + `decodeMetaData`. `cameras.xml` is loaded once at startup and is not timed.
  - RAWmakase: `rawmakase_raw::open` + `rawmakase_raw::decode`.
- Each file is decoded once by each tool to warm the file cache, then timed for 7 runs; medians are reported.
- Each tool prints raw dimensions, black/white levels, CFA and an FNV-1a 64-bit hash of the raw buffer (u16 samples, little-endian, row order).
- `cpu_ms_median` is process CPU time per decode (LibRaw and RawSpeed only); CPU time well above wall time means the decode used several cores.
- Reproduce: `powershell -File bench\run_baselines.ps1 -Runs 7`. Raw output: `bench/results/baselines.tsv` (ignored by git).

## Timing table (median decode ms, warm cache, 7 runs)

| File | Camera | Format | Raw size | LibRaw ST | LibRaw OpenMP | rawler | RawSpeed | RAWmakase |
| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
|raf/Fujifilm/X-T5/X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | Fujifilm X-T5 | RAF, X-Trans | 7872x5196 | 40.38 | 42.27 | 39.02 | **12.19** | 16.23 |
|raf/Fujifilm/X-T5/X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | Fujifilm X-T5 | RAF, X-Trans | 7872x5196 | 40.48 | 41.25 | 38.06 | **11.77** | 15.55 |
| GFX 100_ISO_100_Bitdepth_14_101 MiB.RAF | Fujifilm GFX 100 | RAF, compressed | 11808x8754 | 3141.25 | 304.15 | 315.31 | **197.81** | 431.92 |
| GFX100_II_14bits_uncompressed_4x3.RAF | Fujifilm GFX100 II | RAF, uncompressed | 11808x8754 | 25.79 | **25.67** | 52.34 | 29.02 | 39.94 |
|dng/Canon/EOS 5D Mark III/compress.dng | Canon EOS-1D X | DNG | 5344x3584 | 262.54 | 264.94 | 38.75 | **9.78** | 44.51 |
| (no public corpus file) | Fujifilm GFX 100 | DNG, pixel shift, 3 cpp | 23296x17472 | failed | failed | **1515.11** | 6512.52 | 2768.85 |
|arw/Sony/ILCE-7M3/ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW | Sony ILCE-7M3 | ARW, compressed | 6048x4024 | 84.10 | 83.67 | 19.16 | **11.45** | 70.72 |
|arw/Sony/ILCE-7RM4A/ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | Sony ILCE-7RM4A | ARW, uncompressed | 9600x6376 | 60.26 | 60.72 | 55.04 | **17.65** | 20.92 |
|arw/Sony/ILCE-7RM4A/ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | Sony ILCE-7RM4A | ARW, uncompressed | 9600x6376 | 60.58 | 60.34 | 54.99 | **17.78** | 18.43 |
|nef/Nikon/D7100/NIKON D7100_ISO_200_14bits_Lossless.NEF | Nikon D7100 | NEF | 6036x4020 | 296.99 | 298.44 | 130.41 | 85.26 | **50.71** |
|cr3/Canon/EOS R6 Mark II/Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | Canon EOS R6 Mark II | CR3 | 6188x4120 | 225.45 | **52.27** | 164.12 | no CR3 decoder | 154.97 |
|cr3/Canon/EOS R6 Mark II/Canon EOS R6m2_RAW_ISO_100_dual_nocrop.CR3 | Canon EOS R6 Mark II | CR3 | 6188x4120 | 232.27 | **63.36** | 192.41 | no CR3 decoder | 176.60 |
|cr3/Canon/EOS R6 Mark II/Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | Canon EOS R6 Mark II | CR3 | 6188x4120 | 225.83 | **56.65** | 170.40 | no CR3 decoder | 164.85 |

Bold marks the fastest decoder for that file. Paths are relative to `$LAMARAW_SAMPLES`. LibRaw fails on the pixel-shift DNG with "Image too big for processing". RawSpeed reports "No decoder found" for CR3.

File read time (median ms) is similar for all tools: about 21-28 ms for the X-T5 RAFs, 23-32 ms for the compressed GFX RAF, 52-64 ms for the uncompressed GFX100 II RAF, about 5 ms for the EOS-1D X DNG, 336-493 ms for the 1.4 GB pixel-shift DNG, 5-7 ms for the A7 III ARW and the NEF, 29-42 ms for the A7R IVA ARWs and 5-11 ms for the CR3 files.

## Threads

- LibRaw OpenMP only helps where LibRaw has OpenMP loops in the unpack path: the compressed GFX 100 RAF (3141 -> 304 ms, CPU 4266 ms vs wall 304 ms) and the CR3 files (about 226-232 -> 52-63 ms, CPU about 200-250 ms vs wall 52-63 ms). X-Trans RAF, uncompressed GFX RAF, DNG, ARW and NEF take the same time with and without OpenMP (CPU time about equal to wall time). The OpenMP build reports 16 threads.
- RawSpeed is built with OpenMP and reports 16 threads. CPU time is far above wall time for the compressed GFX RAF (2844 vs 198 ms), the EOS-1D X DNG (141 vs 10 ms) and the pixel-shift DNG (12484 vs 6513 ms). For the other files CPU time is close to wall time.
- RAWmakase reports 16 rayon threads. rawler does not report a thread count.

## Hash comparison

| File | LibRaw ST | LibRaw OpenMP | rawler | RawSpeed | RAWmakase |
| --- | --- | --- | --- | --- | --- |
| X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | withheld | same | same | same | same |
| X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | withheld | same | same | same | same |
| GFX 100_ISO_100_Bitdepth_14_101 MiB.RAF | withheld | same | same | same | same |
| GFX100_II_14bits_uncompressed_4x3.RAF | withheld | same | same | same | same |
| compress.dng | withheld | same | same | same | same |
| (no public corpus file) | failed | failed | withheld | same | same |
| **ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW (A7 III)** | withheld | withheld | withheld | withheld | withheld |
| ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | withheld | same | same | same | same |
| ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | withheld | same | same | same | same |
| **NIKON D7100_ISO_200_14bits_Lossless.NEF (D7100)** | withheld | withheld | withheld | withheld | withheld |
| Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | withheld | same | same | no CR3 decoder | same |
| Canon EOS R6m2_RAW_ISO_100_dual_nocrop.CR3 | withheld | same | same | no CR3 decoder | same |
| Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | withheld | same | same | no CR3 decoder | same |

All buffers were dumped and compared sample by sample for the two files where the hashes differ:

- **Sony A7 III ARW (`ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW`)**: LibRaw and RAWmakase are identical. rawler differs from LibRaw in 17,965,836 of 24,337,152 samples, and RawSpeed differs from LibRaw in 17,952,447 samples; in both cases the other decoder is mostly 1 lower. rawler and RawSpeed also differ from each other in 9,698,701 samples, by small amounts in both directions. So three different results exist for this compressed ARW; RAWmakase agrees with LibRaw.
- **Nikon D7100 NEF (`NIKON D7100_ISO_200_14bits_Lossless.NEF`)**: LibRaw and RAWmakase are identical. rawler and RawSpeed are identical to each other, and differ from LibRaw/RAWmakase in 18,195,746 of 24,264,720 samples, always by exactly 1 lower, spread evenly over all four CFA positions. The difference is not a fixed mapping of sample values (the same LibRaw value maps to both itself and itself minus 1), so it is not a simple lookup-table or offset difference. RAWmakase agrees with LibRaw.

RAWmakase output: `decode` returns a `Sensor` whose `SensorData::U16` is documented as "whole-number samples ... on the scale of its levels", i.e. the raw sensor values before demosaic; only floating-point DNGs come back as normalized `F32`. All files here came back as `u16`, and the hashes matching LibRaw confirm the buffer holds raw sensor values. The hash is computed over that `u16` buffer.

Black/white levels are still reported differently between libraries (for example LibRaw black 0 vs rawler 1023 for the X-T5, and white 16380 for LibRaw vs 16300 for RAWmakase vs 15360 for rawler/RawSpeed on the A7 III). The pixel hashes are not affected by these metadata values.

## Additional formats (2026-12-31)

32 more files from the public corpus, listed in the public corpus. Camera and compression were identified with LibRaw's decoder information and the container tags; one file per distinct camera and compression variant was selected. Same method and builds as above: five decoders run sequentially, median of 7, warm cache, decode time excluding file read.

Reproduce:

    powershell -File bench\run_baselines.ps1 -Runs 7 -List corpus\tiers\standard.txt -Out bench\results\baselines-extra.tsv

Skipped as duplicates of variants already benchmarked: `ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW` (Sony ILCE-7M3 lossy compressed ARW2, like `ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW`), `cr3/Canon/EOS R6 Mark II/Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3` (Canon EOS R6 Mark II lossless CR3), and `GFX100_II_14bits_uncompressed_4x3.RAF` (Fujifilm GFX100 II, uncompressed RAF; its data is 14-bit, while `GFX100_II_14bits_uncompressed_4x3.RAF` is 16-bit, but both use the same uncompressed 16-bit storage and LibRaw decoder). Duplicate copies and macOS metadata files were also skipped.

### Additional timing table (median decode ms, warm cache, 7 runs)

| File | Camera | Format / compression | LibRaw ST | LibRaw OpenMP | rawler | RawSpeed | RAWmakase |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| DMC-GX85_ISO_200_4fmt_16x9.RW2 | Panasonic DMC-GX85 | RW2, Panasonic compressed 12-bit | 87.53 | 87.81 | 17.40 | **7.76** | 9.08 |
| PENTAX K-3 II_RAW_ISO_100.PEF | Pentax K-3 II | PEF, Pentax Huffman 14-bit | 291.91 | 291.65 | 122.23 | 78.60 | **45.70** |
| PENTAX K-5 II s_RAW_ISO_200.PEF | Pentax K-5 II s | PEF, Pentax Huffman 14-bit | 215.81 | 215.49 | 97.92 | 83.45 | **30.93** |
| Canon EOS 5D Mark IV_ISO_100_RAW.CR2 | Canon EOS 5D Mark IV | CR2, lossless JPEG 14-bit | 419.19 | 414.11 | 203.18 | **107.60** | 140.36 |
| Canon EOS 5DS_ISO_1000_RAW.CR2 | Canon EOS 5DS | CR2, lossless JPEG 14-bit | 735.07 | 735.21 | 376.53 | **213.67** | 239.85 |
| Canon EOS-1D X Mark II_ISO_500_RAW.CR2 | Canon EOS-1D X | CR2, lossless JPEG 14-bit | 264.69 | 264.88 | 132.44 | **74.58** | 88.81 |
| Canon EOS 750D_ISO_100_RAW.CR2 | Canon EOS 750D | CR2, lossless JPEG 14-bit | 346.59 | 345.00 | 173.43 | **101.33** | 115.17 |
| Canon EOS-1D Mark III_ISO_1000_RAW.CR2 | Canon EOS-1Ds Mark III | CR2, lossless JPEG 14-bit | 296.70 | 296.73 | 146.34 | **78.84** | 91.83 |
| Canon EOS-1D Mark IV_ISO_400_RAW.CR2 | Canon EOS-1D Mark IV | CR2, lossless JPEG 14-bit | 225.10 | 224.89 | 110.65 | **58.83** | 75.67 |
|cr2/Canon/EOS 5DS R/Canon EOS 5DS R_ISO_100_RAW.CR2 | Canon EOS 5DS R | CR2, lossless JPEG 14-bit | 770.95 | 772.21 | 368.28 | 250.35 | **248.64** |
|cr2/Canon/EOS 5D Mark IV/Canon EOS 5D Mark IV_ISO_100_mRAW.CR2 | Canon EOS 5D Mark IV | CR2, sRAW | 454.15 | 454.60 | 224.86 | **122.62** | 275.49 |
| Powershot A620.CRW | Canon PowerShot A620 (LibRaw) | .crw, headerless packed 10-bit | 22.35 | 22.10 | 7.86 | **7.28** | 21.55 |
| Canon EOS RP_CRAW_ISO_100_nocrop_nodual.CR3 | Canon EOS RP | CR3, C-RAW (lossy wavelet) | 233.91 | **65.28** | 125.87 | failed: no CR3 decoder | 210.39 |
| NIKON Z 6_Large_ISO_100_14bits_Lossy (type 2).NEF | Nikon Z 6 | NEF, lossy compressed (type 2) 14-bit | 299.41 | 299.39 | 128.18 | 84.44 | **49.26** |
| NIKON D800_ISO_50_12bits_Uncompressed.NEF | Nikon D800 | NEF, uncompressed packed 12-bit | 120.64 | 120.41 | **29.42** | 30.78 | 141.53 |
| NIKON D800_ISO_50_14bits_Uncompressed.NEF | Nikon D800 | NEF, uncompressed 14-bit | 29.31 | 29.41 | 33.97 | 32.76 | **23.54** |
| COOLPIX P1000_ISO_100_12bits_Uncompressed.NRW | Nikon COOLPIX P7100 | NRW, uncompressed packed 12-bit | 30.74 | 30.78 | **4.70** | 8.50 | 35.58 |
| DSC-R1_ISO_160_14bits_Uncompressed.SR2 | Sony DSC-R1 | SR2, uncompressed 16-bit storage | 15.98 | 16.00 | 9.68 | 9.35 | **2.91** |
| iPhone_12_pro.dng | Apple iPhone 12 Pro | DNG 1.4, LinearRaw lossless JPEG | 476.73 | 474.85 | **40.76** | failed: unsupported JPEG predictor 7 | 136.60 |
| DJI_Mini-3-Pro_fullres.dng | DJI Mavic 3 Pro (FC4382) | DNG 1.4, Bayer lossless JPEG | 175.63 | 175.26 | **85.36** | failed: unsupported JPEG predictor 6 | 165.67 |
|dng/Apple/iPhone 15 Pro/Apple_iPhone15_pro_jpegxl_linear_no_opcodes.dng | Sony ILCE-7RM4 | DNG 1.7, JPEG XL linear integer | failed: no JPEG XL support | failed: no JPEG XL support | **729.14** | failed: no RAW chunks found | 2115.06 |
|dng/Samsung/S24/Samsung_Galaxy_S24_12_MB_T_16bit_jpegxl.dng | Sony ILCE-7RM4 | DNG 1.7, JPEG XL linear float | failed: no JPEG XL support | failed: no JPEG XL support | failed: unsupported JPEG XL tiles | failed: no RAW chunks found | **637.48** |
|dng/Samsung/S24/Samsung_Galaxy_S24_24_MB_W_16bit_jpegxl.dng | Sony ILCE-7RM4 | DNG 1.7, JPEG XL Bayer integer | failed: no JPEG XL support | failed: no JPEG XL support | **759.88** | failed: no RAW chunks found | failed: unsupported interleaved DNG |
| (no public corpus file) | Canon EOS 5DS | DNG (Adobe DNG Converter), Bayer lossless JPEG | 754.58 | 739.01 | 108.85 | **26.87** | 130.15 |
| (no public corpus file) | Fujifilm X-T50 | DNG (Adobe DNG Converter), X-Trans lossless JPEG | 612.66 | 590.58 | 81.90 | **16.68** | 96.10 |
| (no public corpus file) | Panasonic DMC-GX85 | DNG (Adobe DNG Converter), Bayer lossless JPEG | 230.55 | 231.38 | 37.77 | **8.33** | 38.06 |
| FinePix F770EXR_ISO_100.RAF | Fujifilm F600EXR | RAF, EXR packed uncompressed 12-bit | 25.70 | 25.74 | **1.38** | 7.21 | 11.28 |
| FinePix S6500fd_ISO_100.RAF | Fujifilm S6500fd | RAF, SuperCCD uncompressed | 6.66 | 6.66 | 20.76 | 15.69 | **2.60** |
| X100S_ISO_200_Bitdepth_14.RAF | Fujifilm X100S | RAF, X-Trans uncompressed 14-bit | 16.33 | 16.33 | 15.05 | **4.99** | 6.44 |
| fuji_xh1_compressed.RAF | Fujifilm X-H1 | RAF, X-Trans compressed 14-bit | 869.31 | 125.70 | 123.82 | **87.29** | 154.78 |
| X-T3_ISO_160_Bitdepth_14_26 MiB.RAF | Fujifilm X-T3 | RAF, X-Trans compressed 14-bit | 960.45 | 136.72 | 129.85 | **93.54** | 164.95 |
|raf/Fujifilm/X-T2/X-T2_ISO_200_Bitdepth_14_48 MiB.RAF | Fujifilm X-T2 | RAF, X-Trans uncompressed 14-bit | 24.51 | 25.05 | 22.00 | **7.35** | 9.53 |

Paths are relative to `$LAMARAW_SAMPLES`. Bold marks the fastest decoder. Fastest-decoder counts: LibRaw ST 0, LibRaw OpenMP 1, rawler 7, RawSpeed 16, RAWmakase 8.

### Additional hash comparison

26 of 32 files give the same hash in every decoder that decoded them; the other 6 files differ.

| File | Agreement | Hash groups |
| --- | --- | --- |
| DMC-GX85_ISO_200_4fmt_16x9.RW2 | **differs** | `withheld`: LibRaw ST, LibRaw OpenMP, RAWmakase; `withheld`: rawler; `withheld`: RawSpeed |
| PENTAX K-3 II_RAW_ISO_100.PEF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| PENTAX K-5 II s_RAW_ISO_200.PEF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS 5D Mark IV_ISO_100_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS 5DS_ISO_1000_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS-1D X Mark II_ISO_500_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS 750D_ISO_100_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS-1D Mark III_ISO_1000_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS-1D Mark IV_ISO_400_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
|cr2/Canon/EOS 5DS R/Canon EOS 5DS R_ISO_100_RAW.CR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
|cr2/Canon/EOS 5D Mark IV/Canon EOS 5D Mark IV_ISO_100_mRAW.CR2 | **differs** | `withheld`: LibRaw ST, LibRaw OpenMP; `withheld`: rawler; `withheld`: RawSpeed; `withheld`: RAWmakase |
| Powershot A620.CRW | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| Canon EOS RP_CRAW_ISO_100_nocrop_nodual.CR3 | all successful decoders agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RAWmakase |
| NIKON Z 6_Large_ISO_100_14bits_Lossy (type 2).NEF | **differs** | `withheld`: LibRaw ST, LibRaw OpenMP; `withheld`: rawler, RawSpeed; `withheld`: RAWmakase |
| NIKON D800_ISO_50_12bits_Uncompressed.NEF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| NIKON D800_ISO_50_14bits_Uncompressed.NEF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| COOLPIX P1000_ISO_100_12bits_Uncompressed.NRW | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| DSC-R1_ISO_160_14bits_Uncompressed.SR2 | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| iPhone_12_pro.dng | **differs** | `withheld`: LibRaw ST, LibRaw OpenMP; `withheld`: rawler; `withheld`: RAWmakase |
| DJI_Mini-3-Pro_fullres.dng | all successful decoders agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RAWmakase |
|dng/Apple/iPhone 15 Pro/Apple_iPhone15_pro_jpegxl_linear_no_opcodes.dng | **differs** | `withheld`: rawler; `withheld`: RAWmakase |
|dng/Samsung/S24/Samsung_Galaxy_S24_12_MB_T_16bit_jpegxl.dng | all successful decoders agree | `withheld`: RAWmakase |
|dng/Samsung/S24/Samsung_Galaxy_S24_24_MB_W_16bit_jpegxl.dng | all successful decoders agree | `withheld`: rawler |
| (no public corpus file) | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| (no public corpus file) | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| (no public corpus file) | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| FinePix F770EXR_ISO_100.RAF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| FinePix S6500fd_ISO_100.RAF | **differs** | `withheld`: LibRaw ST, LibRaw OpenMP, RAWmakase; `withheld`: rawler, RawSpeed |
| X100S_ISO_200_Bitdepth_14.RAF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| fuji_xh1_compressed.RAF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
| X-T3_ISO_160_Bitdepth_14_26 MiB.RAF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |
|raf/Fujifilm/X-T2/X-T2_ISO_200_Bitdepth_14_48 MiB.RAF | all 5 agree | `withheld`: LibRaw ST, LibRaw OpenMP, rawler, RawSpeed, RAWmakase |

Details of the differences, from dumped buffers:

- **Panasonic RW2**: LibRaw and RAWmakase are identical. rawler differs from them in 3,599 samples and RawSpeed in 4,484 samples (of 16,682,624); rawler and RawSpeed differ from each other in 8,083 samples. Some differences are large (up to 2,048 for rawler and 4,186 for RawSpeed), which may come from different handling of corrected or defective pixels.
- **Canon CR2 sRAW**: all four libraries differ. LibRaw outputs 4 components per pixel (three used plus zero), RAWmakase also 4, rawler and RawSpeed 3. The values and ranges differ substantially, so the libraries appear to convert or scale Canon sRAW differently.
- **Nikon Z 6 NEF (lossy type 2)**: rawler and RawSpeed are identical. LibRaw and RAWmakase each produce their own distinct result. Differences are small: rawler/RawSpeed differ from LibRaw by at most 6, and RAWmakase differs from LibRaw by at most 3.
- **Apple iPhone 12 Pro DNG**: LibRaw and RAWmakase have identical RGB values. Their hashes differ only because LibRaw hashes a 4-component buffer while RAWmakase returns 3 components. rawler returns different RGB values.
- **JPEG XL linear integer DNG**: only rawler and RAWmakase decode it, and their values differ almost everywhere (rawler range 0..65534, RAWmakase 90..28391).
- **Fuji S6500fd SuperCCD**: LibRaw and RAWmakase return the stored 4224x1544 buffer with identical hashes. rawler and RawSpeed return a 3592x3591 buffer and agree with each other, apparently after rearranging the SuperCCD layout.
- **JPEG XL linear float DNG**: only RAWmakase decodes it, as normalized `f32` samples (black 0, white 1).

### Observations

- Every additional file was decoded by at least one library. The JPEG XL linear float DNG is decoded only by RAWmakase, and the JPEG XL Bayer DNG only by rawler. LibRaw (this build has no JPEG XL support) and RawSpeed decoded none of the three JPEG XL DNGs.
- RawSpeed has no CR3 decoder and failed on the iPhone and DJI DNGs because of unsupported lossless JPEG predictor modes (7 and 6).
- `Canon EOS RP_CRAW_ISO_100_nocrop_nodual.CR3` is a Canon EOS RP C-RAW: the CRX header has 3 wavelet levels, whereas the existing R6 II CR3 files and `Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3` have 0 (lossless). The three EOS RP files are the same variant.
- `Powershot A620.CRW` has no CIFF header. Its size is exactly 3152 x 2340 x 10 / 8 bytes, and all decoders read it as packed 10-bit data; LibRaw identifies it as a Canon PowerShot A620.
- LibRaw OpenMP was clearly faster than LibRaw single-thread only on the EOS RP C-RAW CR3 (233.91 -> 65.28 ms) and the compressed X-Trans RAFs from the X-H1 (869.31 -> 125.70 ms) and X-T3 (960.45 -> 136.72 ms).
- The Adobe-converted Canon EOS 5DS DNG has the same pixel hash as the original `Canon EOS 5DS_ISO_1000_RAW.CR2`, and the Canon EOS-1D X CR2 has the same hash as the existing `compress.dng`.
- rawler decoded the Fuji F600EXR file in 1.38 ms, much faster than the others; its hash matches all other decoders.
- The Fuji F600EXR RAF contains two raw images according to LibRaw; the baseline decodes the first one.

## LamaRaw Milestone 1 — DNG Decoder (`lamaraw 0.1.0`)

Built with Blood `0.0.28` (`BLOOD_CPU=native`, `blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin`), 16 threads (`PoolTasks`), median of 7 warm-cache runs, sequential on idle CPU.

| File | Dims / Layout | LamaRaw (ms) | Fastest Baseline (ms) | LamaRaw vs Fastest | Hash (FNV-1a u16-LE) | Match |
|---|---|---:|---:|---|---|---|
| Canon EOS-1D X (`compress.dng`) | 5344×3584, 1-comp Bayer, 294 tiles (pred 1) | **13.85** (min 13.64) | 9.78 (RawSpeed) / 20.69 (rawler) | 1.49× faster than rawler; 4.72 ms is `Vec.filled` | `withheld` | exact |
| Fujifilm GFX 100 (`(no public corpus file)`) | 23296×17472, 3-comp Linear, 33,124 tiles (pred 1) | **891.83** (min 874.23) | 1,515.17 (rawler) | **1.70× faster (#1 overall)** | `withheld` | exact |
| Apple iPhone 12 Pro (`iPhone_12_pro.dng`) | 4032×3024, BE, 3-comp, LinearizationTable, 64 tiles (pred 7) | **32.17** (min 29.09) | 40.76 (rawler) | **1.27× faster (#1 overall)** | `withheld` | exact |
| DJI Mavic 3 Pro (`DJI_Mini-3-Pro_fullres.dng`) | 4032×3024, 1-tile 8064×1512 (pred 6) | **59.59** (min 59.51) | 85.36 (rawler) | **1.43× faster (#1 overall)** | `withheld` | exact |
| Canon EOS 5DS (`(no public corpus file)`) | 8896×5920, 1-comp Bayer, 840 tiles (pred 1) | **39.06** (min 38.14) | 26.87 (RawSpeed) / 53.75 (rawler) | 1.38× faster than rawler; 13.82 ms is `Vec.filled` | `withheld` | exact |
| Fujifilm X-T50 (`(no public corpus file)`) | 7728×5152, X-Trans 6×6, 651 tiles (pred 1) | **30.03** (min 29.86) | 16.68 (RawSpeed) / 38.67 (rawler) | 1.29× faster than rawler; 9.85 ms is `Vec.filled` | `withheld` | exact |
| Panasonic DMC-GX85 (`(no public corpus file)`) | 4620×3464, 1-comp Bayer, 266 tiles (pred 1) | **10.36** (min 10.27) | 8.33 (RawSpeed) / 15.86 (rawler) | 1.53× faster than rawler; ~3.9 ms is `Vec.filled` | `withheld` | exact |
| Sony A7R IV JXL DNGs (`01/02/03_jxl_*.dng`) | DNG 1.7, compression 52546 | `error(unsupported)` | — | clean unsupported | — | n/a |

Notes:
- LamaRaw beats LibRaw (ST and OMP), rawler, and RAWmakase on **all 7 supported DNGs**, and is the **#1 fastest decoder overall** on GFX 100 400MP Pixel-Shift, Apple iPhone 12 Pro ProRAW, and DJI Mavic 3 Pro.
- On the 4 Bayer/X-Trans pred-1 DNGs where RawSpeed remains ahead, **30–35% of LamaRaw's decode time** is Blood 0.0.28's single-threaded `Vec.filled<u16>` zeroing (no `calloc` / lazy zero pages yet; see `docs/blood-issues.md`). Excluding that serial allocation tax, LamaRaw's parallel LJ92 decode itself already beats RawSpeed on 1DX, 5DS, and GX85.

## Peak memory

Measured 2026-12-31 on the same 8-core desktop CPU, Windows 11 (96 GB RAM), with the existing release builds from `fcfe5a2`.
Reproduce with `powershell -File bench\run_memory.ps1`. All 270 measurements cover 45 files from the benchmark lists × 6 tools.

- Each tool and file ran in its own fresh process with `--runs 1`; all processes ran sequentially. No benchmark warm-up process was launched. Normal desktop applications remained open.
- Peak working set is Windows `PeakWorkingSetSize` (physical RAM used by the process, including shared pages). Peak private bytes is `PeakPagefileUsage` (committed private memory). Both cover the whole process lifetime: startup, reading, decoding, hashing and output.
- After waiting for exit, the script queries the retained process handle with `GetProcessMemoryInfo`. The .NET `Process.PeakWorkingSet64` and related properties return zero after exit in Windows PowerShell 5.1.
- 1 MB = 1,048,576 bytes. Raw buffer = `raw_samples × 2`. Overhead = peak − raw buffer; it therefore includes the input file, decoder scratch space and runtime.
- The tables use one common raw buffer per file, taken from the first successful tool in the order LamaRaw, LibRaw ST, LibRaw OMP, RawSpeed, rawler, RAWmakase. The TSV also contains each tool's own raw buffer and overhead. These differ for `Canon EOS 5D Mark IV_ISO_100_mRAW.CR2` (129.2 MB vs. 96.9 MB for RawSpeed and rawler), `iPhone_12_pro.dng` (69.8 MB vs. 93.0 MB for LibRaw), and `FinePix S6500fd_ISO_100.RAF` (12.4 MB vs. 24.6 MB for RawSpeed and rawler). The nominal float JPEG XL buffer is also counted as 2 bytes per sample here, although float samples use 4 bytes.
- Only successful decodes are ranked. Unsupported and failed runs still have their memory recorded in the TSV.

### Peak working set

Each cell: **peak working set MB (+overhead MB)**. The lowest value in each row is bold; some differences are only a fraction of a MB.

| File | Format | File MB | Raw buffer MB | LamaRaw | LibRaw ST | LibRaw OMP | RawSpeed | rawler | RAWmakase |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | RAF | 81.5 | 78.0 | unsupported | **165.4 (+87.4)** | 165.6 (+87.5) | 166.6 (+88.6) | 331.4 (+253.4) | 165.8 (+87.8) |
| X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | RAF | 81.1 | 78.0 | unsupported | **165.1 (+87.1)** | 165.2 (+87.2) | 166.3 (+88.3) | 330.7 (+252.7) | 165.6 (+87.5) |
| GFX 100_ISO_100_Bitdepth_14_101 MiB.RAF | RAF | 111.3 | 197.2 | unsupported | **314.5 (+117.4)** | 315.7 (+118.5) | 317.2 (+120.0) | 549.2 (+352.0) | 512.4 (+315.2) |
| GFX100_II_14bits_uncompressed_4x3.RAF | RAF | 198.3 | 197.2 | unsupported | **401.4 (+204.2)** | 401.6 (+204.4) | 402.6 (+205.5) | 803.8 (+606.7) | 401.9 (+204.8) |
| compress.dng | DNG | 20.5 | 36.5 | 63.0 (+26.5) | **63.0 (+26.4)** | 63.1 (+26.6) | 66.4 (+29.9) | 130.8 (+94.3) | 80.0 (+43.5) |
| (no public corpus file) | DNG | 1424.0 | 2329.0 | 4383.7 (+2054.7) | failed | failed | **3766.6 (+1437.6)** | 5312.8 (+2983.8) | 4666.0 (+2336.9) |
| ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW | ARW | 23.7 | 46.4 | unsupported | **76.1 (+29.7)** | 76.3 (+29.9) | 78.5 (+32.1) | 106.5 (+60.1) | 99.2 (+52.8) |
| ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | ARW | 117.3 | 116.8 | unsupported | **240.1 (+123.3)** | 240.2 (+123.5) | 241.4 (+124.6) | 364.1 (+247.4) | 240.5 (+123.7) |
| ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | ARW | 117.5 | 116.8 | unsupported | **240.2 (+123.4)** | 240.3 (+123.6) | 241.5 (+124.7) | 364.4 (+247.7) | 240.7 (+123.9) |
| NIKON D7100_ISO_200_14bits_Lossless.NEF | NEF | 27.5 | 46.3 | unsupported | **79.7 (+33.5)** | 79.9 (+33.6) | 81.3 (+35.0) | 137.8 (+91.5) | 131.0 (+84.8) |
| Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | CR3 | 20.6 | 48.6 | unsupported | **75.6 (+27.0)** | 76.2 (+27.6) | failed | 206.6 (+157.9) | 206.4 (+157.8) |
| Canon EOS R6m2_RAW_ISO_100_dual_nocrop.CR3 | CR3 | 40.9 | 48.6 | unsupported | **96.0 (+47.3)** | 96.5 (+47.9) | failed | 247.0 (+198.4) | 193.7 (+145.0) |
| Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | CR3 | 19.9 | 48.6 | unsupported | **74.9 (+26.3)** | 75.5 (+26.9) | failed | 205.5 (+156.9) | 172.4 (+123.8) |
| DMC-GX85_ISO_200_4fmt_16x9.RW2 (GX85) | RW2 | 18.9 | 31.8 | unsupported | **56.6 (+24.8)** | 56.8 (+24.9) | 61.0 (+29.2) | 100.7 (+68.9) | 72.7 (+40.9) |
| PENTAX K-3 II_RAW_ISO_100.PEF | PEF | 31.7 | 46.8 | unsupported | **84.4 (+37.6)** | 84.5 (+37.7) | 85.6 (+38.9) | 122.4 (+75.6) | 136.2 (+89.5) |
| PENTAX K-5 II s_RAW_ISO_200.PEF | PEF | 21.7 | 31.3 | unsupported | **58.8 (+27.6)** | 59.0 (+27.7) | 60.1 (+28.9) | 86.8 (+55.6) | 94.9 (+63.6) |
| Canon EOS 5D Mark IV_ISO_100_RAW.CR2 | CR2 | 32.3 | 59.6 | unsupported | **98.1 (+38.4)** | 98.2 (+38.6) | 99.1 (+39.5) | 196.7 (+137.0) | 192.1 (+132.5) |
| Canon EOS 5DS_ISO_1000_RAW.CR2 | CR2 | 64.0 | 100.5 | unsupported | **170.6 (+70.2)** | 170.8 (+70.3) | 171.6 (+71.2) | 341.5 (+241.1) | 333.5 (+233.1) |
| Canon EOS-1D X Mark II_ISO_500_RAW.CR2 | CR2 | 24.9 | 36.5 | unsupported | **67.4 (+30.9)** | 67.5 (+31.0) | 68.6 (+32.1) | 135.6 (+99.1) | 129.1 (+92.6) |
| Canon EOS 750D_ISO_100_RAW.CR2 | CR2 | 32.1 | 47.2 | unsupported | **85.3 (+38.1)** | 85.4 (+38.3) | 86.5 (+39.3) | 171.2 (+124.1) | 164.9 (+117.8) |
| Canon EOS-1D Mark III_ISO_1000_RAW.CR2 | CR2 | 19.9 | 41.1 | unsupported | **67.0 (+25.9)** | 67.1 (+26.0) | 68.2 (+27.1) | 134.6 (+93.5) | 131.8 (+90.7) |
| Canon EOS-1D Mark IV_ISO_400_RAW.CR2 | CR2 | 18.6 | 32.4 | unsupported | **57.0 (+24.6)** | 57.1 (+24.7) | 58.2 (+25.8) | 114.7 (+82.3) | 110.4 (+78.0) |
| Canon EOS 5DS R_ISO_100_RAW.CR2 | CR2 | 71.8 | 100.5 | unsupported | **178.4 (+78.0)** | 178.6 (+78.1) | 179.4 (+79.0) | 357.1 (+256.7) | 348.1 (+247.7) |
| Canon EOS 5D Mark IV_ISO_100_mRAW.CR2 | CR2 | 24.1 | 129.2 | unsupported | **159.5 (+30.3)** | 159.7 (+30.5) | 177.7 (+48.5) | 255.3 (+126.1) | 265.5 (+136.3) |
| Powershot A620.CRW | CRW | 8.8 | 14.1 | unsupported | **28.5 (+14.4)** | 28.6 (+14.6) | 30.1 (+16.0) | 53.1 (+39.0) | 34.6 (+20.5) |
| Canon EOS RP_CRAW_ISO_100_nocrop_nodual.CR3 | CR3 | 13.6 | 51.4 | unsupported | **77.3 (+25.9)** | 77.8 (+26.4) | failed | 191.5 (+140.1) | 227.3 (+175.9) |
| NIKON Z 6_Large_ISO_100_14bits_Lossy (type 2).NEF | NEF | 24.8 | 46.7 | unsupported | **77.5 (+30.8)** | 77.6 (+30.9) | 79.0 (+32.2) | 129.4 (+82.7) | 129.1 (+82.4) |
| NIKON D800_ISO_50_12bits_Uncompressed.NEF | NEF | 56.2 | 69.7 | unsupported | **131.8 (+62.1)** | 132.0 (+62.3) | 133.1 (+63.4) | 247.3 (+177.6) | 184.7 (+115.0) |
| NIKON D800_ISO_50_14bits_Uncompressed.NEF | NEF | 73.7 | 69.7 | unsupported | **149.3 (+79.6)** | 149.5 (+79.8) | 150.7 (+80.9) | 299.7 (+229.9) | 219.7 (+149.9) |
| COOLPIX P1000_ISO_100_12bits_Uncompressed.NRW | NRW | 15.7 | 19.2 | unsupported | **40.8 (+21.6)** | 40.9 (+21.7) | 42.0 (+22.9) | 62.7 (+43.5) | 44.8 (+25.6) |
| DSC-R1_ISO_160_14bits_Uncompressed.SR2 | SR2 | 20.1 | 19.8 | unsupported | **45.8 (+26.0)** | 46.0 (+26.1) | 47.3 (+27.5) | 72.8 (+53.0) | 46.2 (+26.4) |
| iPhone_12_pro.dng | DNG | 27.8 | 69.8 | **103.2 (+33.5)** | 126.8 (+57.1) | 126.9 (+57.2) | unsupported | 152.3 (+82.5) | 146.0 (+76.3) |
| DJI_Mini-3-Pro_fullres.dng | DNG | 14.2 | 23.3 | **42.1 (+18.8)** | 43.5 (+20.3) | 43.7 (+20.4) | unsupported | 87.6 (+64.4) | 83.9 (+60.7) |
| Apple_iPhone15_pro_jpegxl_linear_no_opcodes.dng | DNG | 8.5 | 344.6 | unsupported | unsupported | unsupported | failed | 730.1 (+385.5) | **699.5 (+355.0)** |
| Samsung_Galaxy_S24_12_MB_T_16bit_jpegxl.dng | DNG | 5.6 | 186.9 | unsupported | unsupported | unsupported | failed | unsupported | **458.3 (+271.4)** |
| Samsung_Galaxy_S24_24_MB_W_16bit_jpegxl.dng | DNG | 24.0 | 140.0 | unsupported | unsupported | unsupported | failed | **771.6 (+631.6)** | unsupported |
| (no public corpus file) | DNG | 53.6 | 100.5 | 160.3 (+59.8) | **159.9 (+59.5)** | 160.1 (+59.6) | 163.4 (+63.0) | 328.9 (+228.5) | 207.8 (+107.3) |
| (no public corpus file) | DNG | 49.5 | 75.9 | 131.6 (+55.7) | **131.4 (+55.5)** | 131.5 (+55.6) | 134.6 (+58.7) | 272.5 (+196.5) | 158.7 (+82.8) |
| (no public corpus file) (GX85) | DNG | 15.3 | 30.5 | **51.7 (+21.2)** | **51.7 (+21.2)** | 51.8 (+21.3) | 55.1 (+24.6) | 111.2 (+80.6) | 67.9 (+37.4) |
| FinePix F770EXR_ISO_100.RAF | RAF | 24.3 | 15.6 | unsupported | **45.8 (+30.2)** | 45.9 (+30.3) | 47.0 (+31.4) | 76.8 (+61.2) | 46.4 (+30.7) |
| FinePix S6500fd_ISO_100.RAF | RAF | 13.1 | 12.4 | unsupported | **31.4 (+19.0)** | 31.5 (+19.1) | 57.3 (+44.9) | 85.4 (+73.0) | 31.9 (+19.5) |
| X100S_ISO_200_Bitdepth_14.RAF | RAF | 32.0 | 31.4 | unsupported | **69.3 (+37.9)** | 69.4 (+38.1) | 70.5 (+39.1) | 139.5 (+108.2) | 69.8 (+38.4) |
| fuji_xh1_compressed.RAF | RAF | 22.9 | 46.6 | unsupported | **75.5 (+29.0)** | 76.4 (+29.8) | 78.0 (+31.4) | 128.3 (+81.7) | 122.7 (+76.1) |
| X-T3_ISO_160_Bitdepth_14_26 MiB.RAF | RAF | 27.7 | 50.9 | unsupported | **84.5 (+33.6)** | 85.4 (+34.5) | 87.0 (+36.1) | 141.9 (+91.0) | 136.1 (+85.1) |
| X-T2_ISO_200_Bitdepth_14_48 MiB.RAF | RAF | 47.9 | 47.4 | unsupported | **101.2 (+53.8)** | 101.3 (+53.9) | 102.4 (+55.0) | 203.4 (+156.0) | 101.6 (+54.2) |

### Peak private bytes

Each cell: peak private MB (+overhead MB).

| File | Format | File MB | Raw buffer MB | LamaRaw | LibRaw ST | LibRaw OMP | RawSpeed | rawler | RAWmakase |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | RAF | 81.5 | 78.0 | unsupported | **162.6 (+84.5)** | **162.6 (+84.5)** | 163.0 (+85.0) | 329.0 (+250.9) | 162.7 (+84.7) |
| X-T5_ISO_125_Bitdepth_14_uncompressed.RAF | RAF | 81.1 | 78.0 | unsupported | **162.2 (+84.2)** | 162.2 (+84.2) | 162.6 (+84.6) | 328.3 (+250.3) | 162.5 (+84.5) |
| GFX 100_ISO_100_Bitdepth_14_101 MiB.RAF | RAF | 111.3 | 197.2 | unsupported | **312.1 (+114.9)** | 313.8 (+116.7) | 315.1 (+118.0) | 550.3 (+353.1) | 509.7 (+312.6) |
| GFX100_II_14bits_uncompressed_4x3.RAF | RAF | 198.3 | 197.2 | unsupported | 399.1 (+201.9) | 399.1 (+201.9) | 399.4 (+202.2) | 802.3 (+605.2) | **398.9 (+201.8)** |
| compress.dng | DNG | 20.5 | 36.5 | 90.5 (+54.0) | **59.9 (+23.3)** | 59.9 (+23.4) | 63.2 (+26.7) | 127.7 (+91.2) | 76.3 (+39.7) |
| (no public corpus file) | DNG | 1424.0 | 2329.0 | 4422.8 (+2093.8) | failed | failed | **3770.7 (+1441.7)** | 5320.8 (+2991.7) | 4672.1 (+2343.1) |
| ILCE-7M3_ISO_400_12bits_Compressed RAW.ARW | ARW | 23.7 | 46.4 | unsupported | **73.0 (+26.6)** | 73.0 (+26.6) | 74.6 (+28.2) | 103.6 (+57.2) | 96.0 (+49.6) |
| ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | ARW | 117.3 | 116.8 | unsupported | **237.3 (+120.6)** | 237.3 (+120.6) | 237.7 (+121.0) | 361.7 (+244.9) | 237.5 (+120.8) |
| ILCE-7RM4A_ISO_250_14bits_Uncompressed RAW.ARW | ARW | 117.5 | 116.8 | unsupported | **237.4 (+120.7)** | 237.5 (+120.7) | 237.9 (+121.1) | 362.0 (+245.3) | 237.7 (+120.9) |
| NIKON D7100_ISO_200_14bits_Lossless.NEF | NEF | 27.5 | 46.3 | unsupported | **76.7 (+30.4)** | 76.7 (+30.4) | 77.1 (+30.8) | 134.6 (+88.3) | 176.3 (+130.0) |
| Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | CR3 | 20.6 | 48.6 | unsupported | **72.5 (+23.9)** | 73.2 (+24.6) | failed | 209.5 (+160.9) | 315.2 (+266.6) |
| Canon EOS R6m2_RAW_ISO_100_dual_nocrop.CR3 | CR3 | 40.9 | 48.6 | unsupported | **92.9 (+44.3)** | 93.5 (+44.9) | failed | 250.1 (+201.5) | 286.6 (+238.0) |
| Canon EOS R6m2_RAW_ISO_100_nodual_nocrop.CR3 | CR3 | 19.9 | 48.6 | unsupported | **71.8 (+23.2)** | 72.6 (+24.0) | failed | 207.9 (+159.3) | 266.7 (+218.0) |
| DMC-GX85_ISO_200_4fmt_16x9.RW2 (GX85) | RW2 | 18.9 | 31.8 | unsupported | **53.5 (+21.6)** | 53.5 (+21.7) | 56.9 (+25.1) | 97.9 (+66.0) | 69.5 (+37.6) |
| PENTAX K-3 II_RAW_ISO_100.PEF | PEF | 31.7 | 46.8 | unsupported | **81.3 (+34.5)** | 81.4 (+34.6) | 81.8 (+35.0) | 119.3 (+72.5) | 199.5 (+152.7) |
| PENTAX K-5 II s_RAW_ISO_200.PEF | PEF | 21.7 | 31.3 | unsupported | **55.8 (+24.5)** | **55.8 (+24.5)** | 56.2 (+24.9) | 84.0 (+52.7) | 140.8 (+109.5) |
| Canon EOS 5D Mark IV_ISO_100_RAW.CR2 | CR2 | 32.3 | 59.6 | unsupported | **95.0 (+35.4)** | 95.1 (+35.5) | 95.3 (+35.7) | 193.6 (+133.9) | 245.2 (+185.6) |
| Canon EOS 5DS_ISO_1000_RAW.CR2 | CR2 | 64.0 | 100.5 | unsupported | **167.8 (+67.3)** | 167.8 (+67.4) | 168.0 (+67.5) | 338.8 (+238.4) | 457.1 (+356.6) |
| Canon EOS-1D X Mark II_ISO_500_RAW.CR2 | CR2 | 24.9 | 36.5 | unsupported | **64.3 (+27.8)** | 64.4 (+27.8) | 64.7 (+28.2) | 132.4 (+95.9) | 167.9 (+131.4) |
| Canon EOS 750D_ISO_100_RAW.CR2 | CR2 | 32.1 | 47.2 | unsupported | **82.3 (+35.1)** | 82.3 (+35.1) | 82.6 (+35.5) | 168.1 (+121.0) | 221.2 (+174.1) |
| Canon EOS-1D Mark III_ISO_1000_RAW.CR2 | CR2 | 19.9 | 41.1 | unsupported | **63.9 (+22.8)** | 63.9 (+22.8) | 64.3 (+23.2) | 131.5 (+90.4) | 160.0 (+118.9) |
| Canon EOS-1D Mark IV_ISO_400_RAW.CR2 | CR2 | 18.6 | 32.4 | unsupported | **53.9 (+21.5)** | 53.9 (+21.5) | 54.3 (+21.9) | 111.5 (+79.1) | 136.4 (+104.0) |
| Canon EOS 5DS R_ISO_100_RAW.CR2 | CR2 | 71.8 | 100.5 | unsupported | **175.6 (+75.1)** | 175.6 (+75.2) | 175.8 (+75.3) | 354.4 (+254.0) | 498.2 (+397.8) |
| Canon EOS 5D Mark IV_ISO_100_mRAW.CR2 | CR2 | 24.1 | 129.2 | unsupported | **156.9 (+27.7)** | 156.9 (+27.7) | 174.2 (+45.0) | 252.7 (+123.5) | 262.4 (+133.2) |
| Powershot A620.CRW | CRW | 8.8 | 14.1 | unsupported | **25.5 (+11.4)** | 25.5 (+11.4) | 26.1 (+12.0) | 50.1 (+36.0) | 31.3 (+17.2) |
| Canon EOS RP_CRAW_ISO_100_nocrop_nodual.CR3 | CR3 | 13.6 | 51.4 | unsupported | **74.3 (+22.8)** | 74.8 (+23.4) | failed | 200.6 (+149.2) | 260.3 (+208.8) |
| NIKON Z 6_Large_ISO_100_14bits_Lossy (type 2).NEF | NEF | 24.8 | 46.7 | unsupported | **74.4 (+27.7)** | 74.5 (+27.7) | 74.8 (+28.1) | 126.3 (+79.6) | 158.9 (+112.1) |
| NIKON D800_ISO_50_12bits_Uncompressed.NEF | NEF | 56.2 | 69.7 | unsupported | **128.9 (+59.2)** | 129.0 (+59.3) | 129.3 (+59.6) | 245.4 (+175.7) | 181.7 (+111.9) |
| NIKON D800_ISO_50_14bits_Uncompressed.NEF | NEF | 73.7 | 69.7 | unsupported | **146.5 (+76.8)** | 146.5 (+76.8) | 146.9 (+77.2) | 297.0 (+227.3) | 216.4 (+146.6) |
| COOLPIX P1000_ISO_100_12bits_Uncompressed.NRW | NRW | 15.7 | 19.2 | unsupported | **37.6 (+18.4)** | 37.7 (+18.5) | 38.1 (+18.9) | 59.3 (+40.1) | 41.5 (+22.3) |
| DSC-R1_ISO_160_14bits_Uncompressed.SR2 | SR2 | 20.1 | 19.8 | unsupported | **42.6 (+22.8)** | 42.7 (+22.9) | 43.1 (+23.3) | 70.0 (+50.1) | 42.9 (+23.1) |
| iPhone_12_pro.dng | DNG | 27.8 | 69.8 | **118.1 (+48.4)** | 124.0 (+54.2) | 124.0 (+54.2) | unsupported | 161.4 (+91.6) | 142.4 (+72.7) |
| DJI_Mini-3-Pro_fullres.dng | DNG | 14.2 | 23.3 | 41.0 (+17.7) | **40.3 (+17.1)** | 40.3 (+17.1) | unsupported | 84.5 (+61.3) | 132.9 (+109.7) |
| Apple_iPhone15_pro_jpegxl_linear_no_opcodes.dng | DNG | 8.5 | 344.6 | unsupported | unsupported | unsupported | failed | 733.2 (+388.6) | **696.9 (+352.3)** |
| Samsung_Galaxy_S24_12_MB_T_16bit_jpegxl.dng | DNG | 5.6 | 186.9 | unsupported | unsupported | unsupported | failed | unsupported | **542.7 (+355.8)** |
| Samsung_Galaxy_S24_24_MB_W_16bit_jpegxl.dng | DNG | 24.0 | 140.0 | unsupported | unsupported | unsupported | failed | **940.2 (+800.2)** | unsupported |
| (no public corpus file) | DNG | 53.6 | 100.5 | 190.9 (+90.5) | **157.1 (+56.6)** | 157.1 (+56.7) | 160.4 (+59.9) | 326.3 (+225.9) | 204.3 (+103.8) |
| (no public corpus file) | DNG | 49.5 | 75.9 | 162.3 (+86.3) | **128.4 (+52.5)** | 128.5 (+52.5) | 131.8 (+55.8) | 269.7 (+193.8) | 155.2 (+79.2) |
| (no public corpus file) (GX85) | DNG | 15.3 | 30.5 | 79.1 (+48.5) | 49.2 (+18.7) | **49.2 (+18.7)** | 52.0 (+21.4) | 108.1 (+77.6) | 64.1 (+33.6) |
| FinePix F770EXR_ISO_100.RAF | RAF | 24.3 | 15.6 | unsupported | 42.7 (+27.0) | **42.7 (+27.0)** | 43.2 (+27.5) | 73.9 (+58.3) | 43.1 (+27.4) |
| FinePix S6500fd_ISO_100.RAF | RAF | 13.1 | 12.4 | unsupported | **28.2 (+15.7)** | 28.2 (+15.8) | 53.4 (+40.9) | 84.7 (+72.3) | 28.5 (+16.1) |
| X100S_ISO_200_Bitdepth_14.RAF | RAF | 32.0 | 31.4 | unsupported | **66.2 (+34.9)** | 66.3 (+34.9) | 66.7 (+35.3) | 136.8 (+105.4) | 66.5 (+35.1) |
| fuji_xh1_compressed.RAF | RAF | 22.9 | 46.6 | unsupported | **72.5 (+25.9)** | 73.6 (+27.0) | 74.0 (+27.4) | 125.9 (+79.4) | 119.3 (+72.7) |
| X-T3_ISO_160_Bitdepth_14_26 MiB.RAF | RAF | 27.7 | 50.9 | unsupported | **81.5 (+30.6)** | 82.8 (+31.9) | 83.1 (+32.2) | 139.9 (+89.0) | 132.5 (+81.6) |
| X-T2_ISO_200_Bitdepth_14_48 MiB.RAF | RAF | 47.9 | 47.4 | unsupported | **98.2 (+50.8)** | 98.2 (+50.9) | 98.6 (+51.2) | 200.6 (+153.2) | 98.6 (+51.2) |

### Summary by format

Tool cells are medians over that tool's successful decodes: peak working set MB (+overhead MB). Because supported file sets differ, medians in the same row are not always based on identical files.

| Format | Files | Leanest by peak working set | LamaRaw | LibRaw ST | LibRaw OMP | RawSpeed | rawler | RAWmakase |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| DNG | 10 | LibRaw ST (4/10), LamaRaw (3/10), RAWmakase (2/10), RawSpeed (1/10), rawler (1/10) | 103.2 (+33.5) | 94.9 (+41.0) | 95.0 (+41.1) | 134.6 (+58.7) | 272.5 (+196.5) | 158.7 (+82.8) |
| CR2 | 8 | LibRaw ST (8/8) | — | 91.7 (+34.5) | 91.8 (+34.6) | 92.8 (+39.4) | 183.9 (+125.1) | 178.5 (+125.1) |
| CR3 | 4 | LibRaw ST (4/4) | — | 76.5 (+26.6) | 77.0 (+27.2) | — | 206.0 (+157.4) | 200.0 (+151.4) |
| CRW | 1 | LibRaw ST (1/1) | — | 28.5 (+14.4) | 28.6 (+14.6) | 30.1 (+16.0) | 53.1 (+39.0) | 34.6 (+20.5) |
| NEF | 4 | LibRaw ST (4/4) | — | 105.8 (+47.8) | 105.9 (+47.9) | 107.2 (+49.2) | 192.6 (+134.6) | 157.9 (+99.8) |
| NRW | 1 | LibRaw ST (1/1) | — | 40.8 (+21.6) | 40.9 (+21.7) | 42.0 (+22.9) | 62.7 (+43.5) | 44.8 (+25.6) |
| ARW | 3 | LibRaw ST (3/3) | — | 240.1 (+123.3) | 240.2 (+123.5) | 241.4 (+124.6) | 364.1 (+247.4) | 240.5 (+123.7) |
| SR2 | 1 | LibRaw ST (1/1) | — | 45.8 (+26.0) | 46.0 (+26.1) | 47.3 (+27.5) | 72.8 (+53.0) | 46.2 (+26.4) |
| RAF | 10 | LibRaw ST (10/10) | — | 92.9 (+45.8) | 93.4 (+46.0) | 94.7 (+49.9) | 172.6 (+132.1) | 129.4 (+80.6) |
| PEF | 2 | LibRaw ST (2/2) | — | 71.6 (+32.6) | 71.7 (+32.7) | 72.9 (+33.9) | 104.6 (+65.6) | 115.5 (+76.5) |
| RW2 | 1 | LibRaw ST (1/1) | — | 56.6 (+24.8) | 56.8 (+24.9) | 61.0 (+29.2) | 100.7 (+68.9) | 72.7 (+40.9) |

### LamaRaw DNG overhead

| DNG | Raw buffer MB | File MB | LamaRaw peak working set | Working-set overhead | Working set beyond file + raw buffer | LamaRaw peak private | Private overhead |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| compress.dng | 36.5 | 20.5 | 63.0 | 26.5 | 6.0 | 90.5 | 54.0 |
| (no public corpus file) | 2329.0 | 1424.0 | 4383.7 | 2054.7 | 630.7 | 4422.8 | 2093.8 |
| iPhone_12_pro.dng | 69.8 | 27.8 | 103.2 | 33.5 | 5.6 | 118.1 | 48.4 |
| DJI_Mini-3-Pro_fullres.dng | 23.3 | 14.2 | 42.1 | 18.8 | 4.6 | 41.0 | 17.7 |
| (no public corpus file) | 100.5 | 53.6 | 160.3 | 59.8 | 6.3 | 190.9 | 90.5 |
| (no public corpus file) | 75.9 | 49.5 | 131.6 | 55.7 | 6.2 | 162.3 | 86.3 |
| (no public corpus file) (GX85) | 30.5 | 15.3 | 51.7 | 21.2 | 5.9 | 79.1 | 48.5 |

### Memory observations

- **LibRaw ST has the lowest peak working set on 39 of 45 files**, including every non-DNG file. LibRaw OMP is within about 2 MB of it, and RawSpeed is usually within a few MB; RawSpeed also loads its camera database at startup. RawSpeed is leanest on the largest file, `(no public corpus file)`, and uses about that file plus the raw buffer only (3766.6 MB vs. 1424.0 + 2329.0 MB).
- **LamaRaw** decoded 7 of 10 DNGs and reported the other 3 (JPEG XL) and all 35 non-DNG files as unsupported. It has the lowest peak working set on the iPhone 12 Pro (103.2 MB), DJI Mavic 3 Pro (42.1 MB) and GX85 (51.7 MB, tied with LibRaw ST) DNGs. On the 1DX, 5DS and X-T50 DNGs its working set is within 0.4 MB of LibRaw ST. On all 7 supported DNGs its working set is lower than rawler's and RAWmakase's.
- LamaRaw's working-set overhead on the six smaller supported DNGs is 18.8–59.8 MB, of which most is the input file; only 4.6–6.3 MB remains above the input file plus the raw buffer.
- **LamaRaw commits more private memory than its working set shows.** On the same six DNGs, peak private memory is up to 30.7 MB above peak working set (5DS: 190.9 MB private vs. 160.3 MB working set). By peak private memory, LamaRaw is leanest only on the iPhone DNG. A separate diagnostic trace of the 5DS DNG showed private memory rising to about 191 MB after the input and output buffers had been committed, while the working set peaked at about 160 MB; the counters do not identify which allocation caused this.
- The **GFX 100 pixel-shift DNG** is LamaRaw's main memory outlier: 4383.7 MB working set and 4422.8 MB private, second only to RawSpeed by working set. Its overhead over the 2329.0 MB raw buffer is 2054.7 MB, which is 630.7 MB more than the 1424.0 MB input file. A diagnostic trace showed LamaRaw's memory growing in steps during the initial file read (for example, 260 MB, then 773 MB of private memory), consistent with buffer growth while reading.
- The measured LamaRaw CLI (`tools/cli/main.blood`) reads the entire input into a `Vec<u8>` with `std.sys.Fs.read`; it does **not** memory-map the file. The other five benchmark tools also read the whole file, so this comparison does not include any savings from memory mapping. LamaRaw then allocates the output with `Vec.filled<u16>`, which touches and zero-fills the entire output before decoding (see `docs/blood-issues.md`). That makes LamaRaw's complete output resident from the start, whereas other decoders may leave unused pages untouched. Future memory-mapped input would still count touched mapped pages in the working set, but those pages would generally not count as private committed memory.
- LamaRaw reads the whole file even when the container format is unsupported: on all 35 non-DNG files its peak working set was the file size + 4.5 MB. Checking the format header before reading the whole file would avoid this.
- **rawler** is the most consistent memory hog, typically using about 1.5–2× LibRaw's working set. It reached 5312.8 MB on the pixel-shift DNG and 771.6 MB on the 24.0 MB JPEG XL Bayer DNG (5.5× the raw buffer).
- **RAWmakase** is lean on several uncompressed files but memory-heavy on compressed CR2, CR3 and PEF. Its peak private memory often exceeds its working set: `Canon EOS 5DS R_ISO_100_RAW.CR2` reached 498.2 MB private vs. 348.1 MB working set, compared with 175.6 MB private for LibRaw ST.
- LibRaw rejects both JPEG XL linear DNGs, but still commits substantial private memory before failing: 472.1 MB on `Apple_iPhone15_pro_jpegxl_linear_no_opcodes.dng`, while its peak working set was only 14.6 MB.

## CR2 mosaic integration: public reference subset (2026-12-31)

Windows x64, Blood 0.0.28, `BLOOD_CPU=native`, release `--opt 3 --lto thin`,
16 worker threads, five alternating processes per decoder with seven
decodes/process, reporting the median of process medians. Public CC0
inputs are SHA-256 verified against [corpus/manifest.tsv](../corpus/manifest.tsv).
Both implementations matched the same exact pixel reference in every run.
RawSpeed develop-f04002f uses its baseline's parse + raw decode + metadata
operation; LamaRaw's native metadata is a limited subset, not full metadata
parity. Process peak working set includes input residency and runtime state;
LamaRaw maps input per run. Do not extrapolate these numbers to other cameras.

| Public full mosaic | Exact FNV-1a u16 LE | LamaRaw ms | RawSpeed ms | LamaRaw peak MiB | RawSpeed peak MiB |
| --- | --- | ---: | ---: | ---: | ---: |
| EOS 5DS | `3e2e5ff44f538920` | 116.56 | 185.79 | 240.64 | 165.77 |
| EOS-1D X Mark II | `f3cb78658c90f41f` | 48.56 | 78.45 | 99.42 | 70.19 |

The source recovered from the historical decoder was first measured separately
using its standalone release benchmark: 130.37 ms / 323.69 MiB for 5DS and
52.66 ms / 134.12 MiB for 1D X II. The in-place equal-slice transpose, bounded
speculative batches and span-checked bulk-copy resolver remove work rather
than changing output. Treat the old-versus-integrated numbers as a cross-harness
comparison, not identical timing boundaries.

One versus two worker waves was separately tested in the same current CLI,
five alternating process pairs with seven decodes per process: 5DS
113.56 ms / 267.43 MiB (two) versus 118.02 ms / 241.22 MiB (one);
1D X II 46.96 ms / 110.62 MiB versus 47.88 ms / 99.46 MiB.
The default selects one wave, trading roughly 2–4% time for 10% less peak
working set. Memory remains higher than RawSpeed; further work is warranted.

A generated 8192x4096 uncompressed 16-bit DNG served as the pre-existing
performance regression control. Exact FNV-1a `7fa3b84c184a2325`.
Fifteen alternating process pairs, eleven decodes per process, before/after
median 26.97 / 26.91 ms (median paired ratio 1.00 to two decimal places,
no significant change established). Five-pair peak working set was 133.68 /
133.63 MiB. This control does not prove all DNG mode performance unchanged.

Commands: build the release CLI with the flags above, then
`lamaraw bench --runs 7 <public-cr2>`. Build and run the pinned RawSpeed
baseline from `bench/baselines/rawspeed` with `--runs 7` and its XML used
only for runtime reference. Repeat sequential alternating processes and
measure operating-system peak working set as described in [MEMORY.md](../docs/MEMORY.md).
See [CR2 scope and metadata](../docs/CR2.md) for the known differences,
unsupported modes and standalone C ABI proof.

### Camera coverage correction regression control (2026-12-31)

No entropy-kernel change or speed improvement is claimed. On the same Windows
machine, Blood 0.0.28 native CPU release build with opt 3 and thin LTO,
sequential alternating process pairs compared the prior CR2 integration
(63395b8) with the primary-IFD/ColorData/CFA correction. Each decoded pixel
hash was independently checked. Each process reports the median of its
decode runs; peak working set and peak private usage come from the Windows
process memory counters. The table reports the median across process runs.

| Input | Runs per process / pairs | Prior ms | Candidate ms | Median paired ratio (new/old) | Prior / candidate peak working set MiB | Prior / candidate peak private MiB |
| --- | --- | --- | --- | --- | --- | --- |
| Synthetic 8192x4096 16-bit DNG, FNV 7fa3b84c184a2325 | 11 / 15 | 26.93 | 27.28 | 1.0041 | 133.65 / 133.66 | 84.97 / 84.98 |
| EOS 5DS native CR2, FNV 3e2e5ff44f538920 | 7 / 7 | 113.15 | 112.14 | 0.9921 | 241.50 / 241.16 | 246.23 / 246.09 |

The paired median DNG difference is +0.41%, with the unpaired medians
+1.30%; this does not establish a regression beyond observed timing
variation. The 5DS paired difference is -0.79%; that is not evidence
of meaningful speed improvement. No broad performance claim follows.
The CR2 correction's measured benefit is correctness and camera coverage.

## DNG adaptive band scheduling and typed-output C ABI (2026-12-31)

Six independently downloaded CC0 DNG samples from the pinned RawDB manifest were size/SHA-256 verified. The prior merged main (1e3b6cb, tree identical to d677bdd) and candidate after merging legacy Canon metadata (881463c) were built with Blood 0.0.28, BLOOD_CPU=native, release opt 3 and thin LTO. For each baseline and candidate, actual LibRaw 0.22.3 and RawSpeed develop-f04002f independently matched the same dimensions/u16 LE FNV-1a; every timed CLI run preserved that hash. These public files are not the earlier nonpublic Adobe-converted comparison files.

| Camera | Input SHA-256 | Dimensions | Agreed FNV-1a |
| --- | --- | --- | --- |
| Apple iPhone 6s Plus | 845fee4f09c832af3728778737f5ae9b99124debb821b6e2066b94aed1daa91c | 4032x3024 | 17e4d3c620d593c9 |
| DJI FC6310 | 6d10b59405200c84d0a7f1e317bfc2ef5a592f042ba3072b7208dc10da611bda | 5472x3648 | 6ebc2a580c7c2603 |
| Leica M10-R | ba35d25d521c7ddbc4feca69c8cdbe071ac65dcd6cf2c93374391bf6f3662b8d | 7872x5208 | 573a9fc49aa2284c |
| Leica Q2 | a71f98405e9e9c1e4ac0f2d2e6c52d65daae3234fc0a9f6eed2a84ee4ce794ad | 8424x5632 | bb4b2bf3ffd0e412 |
| Pentax 645Z | a8203686c61962af591b374331b6eb9dace4f2b29fce9f166303fc66fd210bb0 | 8384x6208 | 252954b5a64e1536 |
| Pentax K-5 II s | e7c150aa0cbb621f5c81805fa685ca034fb10ed6e2c350aa46973b42ce130ae5 | 4992x3284 | fe91762bd245bd8b |

### Regular CLI comparison

Each session ran five alternating process pairs of seven decodes, on the same Windows desktop. Decode time follows the respective CLI timing boundaries (file read excluded); memory is whole-process peak working set/private usage. Prior and candidate sessions are separate; the dedicated paired old/new experiment below isolates the scheduling change. Values are medians of process medians.

| Public DNG | Prior LamaRaw ms | Prior RawSpeed ms | Candidate LamaRaw ms | Candidate RawSpeed ms | Candidate peak WS LamaRaw/RawSpeed MiB | Candidate peak private LamaRaw/RawSpeed MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Apple iPhone 6s Plus | 10.63 | 7.34 | 9.97 | 6.78 | 39.12/42.18 | 44.05/39.20 |
| DJI FC6310 | 15.79 | 5.99 | 11.27 | 6.08 | 81.79/83.66 | 58.93/79.74 |
| Leica M10-R | 226.48 | 182.45 | 226.08 | 182.56 | 131.35/137.94 | 82.08/133.96 |
| Leica Q2 | 35.98 | 53.03 | 27.53 | 53.63 | 175.30/181.05 | 111.54/177.18 |
| Pentax 645Z | 257.49 | 201.18 | 257.18 | 201.01 | 166.89/175.69 | 103.23/171.91 |
| Pentax K-5 II s | 86.55 | 73.04 | 85.63 | 72.47 | 52.85/56.23 | 35.00/52.21 |

Five of six remain slower than RawSpeed on the regular CLI; the Leica Q2 is about 1.95x faster in the candidate session. This is not the final DNG optimization milestone.

### Targeted old/new scheduling experiment

The original split-uncompressed path scheduled bands of roughly 16K samples. The candidate uses adaptive bands of 16K-256K, aiming for at least four independent bands per worker where input size allows. Compressed and pre-existing multiple-tile/strip paths are not changed. A copy-only native helper was rejected after seven paired runs because it did not improve timings. Initial adaptive measurements were confirmed with eleven sequential alternating process pairs (seven decodes each, eleven for synthetic16); pixel hashes checked every time.

| Input | Prior ms | Adaptive ms | Median paired adaptive/prior ratio | Peak working set prior/adaptive MiB | Peak private prior/adaptive MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| DJI FC6310 | 16.45 | 11.26 | 0.6881 | 81.81/81.79 | 58.96/58.95 |
| Synthetic 8192x4096 packed 16-bit DNG (FNV 7fa3b84c184a2325) | 27.91 | 19.85 | 0.7169 | 133.66/133.63 | 84.99/84.96 |
| Leica Q2 packed 14-bit | 39.56 | 29.85 | 0.7563 | 175.32/175.30 | 111.54/111.54 |
| iPhone 6s Plus compressed control | 11.60 | 11.49 | 0.9887 | 39.22/39.14 | 45.12/44.98 |

The confirmation supports faster uncompressed decoding under the paired method with essentially unchanged peak memory; no material change established for the compressed control. A large odd-dimension single-strip synthetic gradient test exercises the changed scheduling, including the final band.

### Direct typed C ABI vs byte-output C ABI

The additive lamaraw_decode_u16_v1 API eliminates the byte-oriented bridge staging Vec and serialization for a naturally aligned packed caller buffer. Both variants use the same candidate DLL and already-open file. The independent Windows C benchmark allocates fresh demand-zero VirtualAlloc output inside the timed interval, decodes and checks the exact hash outside timing, then frees the output. Each entry is the median of five alternating processes per variant, each seven decodes; memory includes the input and output. This comparison isolates the output path and does not have RawSpeed CLI timing boundaries.

| Public DNG | Byte ABI ms | Typed ABI ms | Median paired typed/byte ratio | Peak WS byte/typed MiB | Peak private byte/typed MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Apple iPhone 6s Plus | 13.62 | 7.49 | 0.548 | 63.34/40.16 | 82.76/59.41 |
| DJI FC6310 | 16.73 | 4.43 | 0.265 | 121.36/83.27 | 140.55/102.36 |
| Leica M10-R | 222.55 | 203.45 | 0.915 | 215.05/136.84 | 217.84/139.44 |
| Leica Q2 | 52.24 | 11.32 | 0.215 | 271.00/180.52 | 290.49/199.78 |
| Pentax 645Z | 259.61 | 229.35 | 0.880 | 274.00/174.73 | 276.92/177.39 |
| Pentax K-5 II s | 84.50 | 77.86 | 0.922 | 86.54/55.28 | 89.10/57.71 |

Reproduce the typed ABI benchmark on Windows after building the release DLL and C consumer helpers:

~~~powershell
clang.exe -O2 -std=c11 -I include bench/cabi_output_win.c build/lamaraw_util.obj build/lamaraw.lib -o build/cabi_output_win.exe
build/cabi_output_win.exe byte <public-dng-file> <expected-fnv> 7
build/cabi_output_win.exe u16 <public-dng-file> <expected-fnv> 7
~~~

Alternate byte/u16 process order in five pairs and take medians, collecting process peak working set/private usage. Existing byte ABI remains valid for unaligned byte buffers. Typed full packed output avoids a second frame; cropped/strided decode retains existing intermediate-frame policy. Further DNG work: demand-zero owned output in the regular decoder, compressed LJ92 entropy/predictor performance and broader X-Trans, multishot, JPEG XL and variant coverage. No speedup claim beyond these measured inputs and timing contracts.

## Bounded single-strip lossless JPEG DNG (2026-12-31)

Source: prior main 2923b5fe17003b68c03a2f333efadf2c585e98ae and candidate
b0d66b6b3d3ad6063890421466ed1b44803d254b. Windows x64, Blood 0.0.28,
native CPU, release opt 3, thin LTO, 8 cores / 16 threads. Same six CC0 input
SHA-256s, geometry and reference FNV-1a hashes in the preceding table. Live
LibRaw 0.22.3 OpenMP and RawSpeed develop-f04002f matched independently before
timing every file. Each timed result also matched the exact hash and geometry.

Direct TIFF IFD and JPEG header inspection: M10-R (7872x5208), 645Z
(8384x6208), and K-5 II s (4992x3284) store one full-image LJ92 strip,
two interleaved JPEG components, predictor 1, no point transform or restart,
both components selecting DHT 0. The iPhone 6s Plus stores 64 LJ92 tiles
(504x378); FC6310 and Q2 are uncompressed. Only the three dense streams enter
the new fast path. It shares the existing CR2 speculative Huffman machinery
and predictor, with explicit per-window bit position and table phase. A wave
has at most 2 MiB of unstuffed input plus 16 real lookahead bytes, bounded
speculative results and per-scan tables; no full compressed input allocation.
A failed resynchronisation reruns the original decoder. The path requires
a frame-ordered SOF3 two-component scan with unit sampling, no curve, no
restart or transform, valid geometry and no symbol 16 (the CR2 and DNG
symbol-16 conventions differ). Finite memory budgets use the existing path.

Regular CLI timing: five alternating process triples, seven warm decodes per
process. For even pairs order prior/candidate/RawSpeed, for odd pairs reverse.
All timings exclude file read and include parse, output allocation and decode.
Peak working set (WS) and peak pagefile/private commit are from the retained
process handle, whole process, MiB. Compare same-boundary medians, not the
typed-output ABI timings in the prior section.

| Public camera | Prior ms | Candidate ms | RawSpeed ms | Candidate / RawSpeed paired median | WS prior / candidate / RS MiB | Private prior / candidate / RS MiB |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| iPhone 6s Plus | 10.36 | 10.40 | 7.57 | 1.376 | 39.28 / 39.25 / 42.18 | 45.55 / 45.09 / 39.19 |
| DJI FC6310 | 11.17 | 11.55 | 6.30 | 1.863 | 81.78 / 81.79 / 83.66 | 58.94 / 58.94 / 79.74 |
| Leica M10-R | 226.83 | 93.97 | 183.01 | 0.513 | 131.35 / 139.05 / 137.95 | 82.08 / 125.75 / 133.96 |
| Leica Q2 | 26.25 | 26.37 | 53.53 | 0.493 | 175.32 / 175.34 / 181.04 | 111.54 / 111.56 / 177.18 |
| Pentax 645Z | 258.95 | 147.18 | 202.19 | 0.727 | 166.89 / 174.24 / 175.69 | 103.22 / 147.21 / 171.91 |
| Pentax K-5 II s | 86.16 | 38.39 | 72.78 | 0.528 | 52.85 / 60.84 / 56.23 | 35.00 / 78.89 / 52.22 |

This is 2.41x, 1.76x and 2.24x faster than prior LamaRaw on M10-R,
645Z and K-5 II s, respectively. In the three newly accelerated cases the
working set increases by around 7–8 MiB over the serial prior decoder;
additional private commitment includes speculative and parallel-runtime
scratch. M10-R and 645Z private commit is lower than RawSpeed; K-5 II s
uses more memory than RawSpeed. Do not claim universal lower memory.

A rejected full-unstuff implementation was fast but peaked at 204.57,
261.66 and 80.57 MiB WS on those three cameras (separate measured experiment);
the bounded implementation reduces those peaks to 139.05, 174.24 and 60.84
MiB. A 512 KiB trial was slower on all three, so the 2 MiB wave was chosen.
These experiments do not alter the previous published measurements.

Eleven process pairs, seven warm decodes per process, alternating prior and
candidate alone for unaffected paths (all exact). The ratio is the median
of per-pair candidate/prior ratios, not a quotient of rounded medians.
The original CR2 full-stream resolver and ordinary tiled/packed paths
remain intact; common helpers reside in the shared module.

| Control | Prior ms | Candidate ms | Paired ratio | WS prior / candidate MiB | Private prior / candidate MiB |
| --- | ---: | ---: | ---: | --- | --- |
| Canon EOS 5DS CR2 | 112.39 | 112.97 | 1.0058 | 240.73 / 240.91 | 245.37 / 245.54 |
| Canon EOS-1D X Mark II CR2 | 47.44 | 47.66 | 1.0074 | 99.64 / 99.52 | 119.13 / 118.83 |
| iPhone 6s Plus DNG | 10.14 | 10.14 | 1.0000 | 39.25 / 39.16 | 44.99 / 45.18 |
| DJI FC6310 DNG | 11.04 | 11.13 | 1.0027 | 81.80 / 81.80 | 58.95 / 58.95 |
| Leica Q2 DNG | 26.21 | 26.28 | 1.0011 | 175.30 / 175.32 | 111.54 / 111.55 |

All five controls have paired median differences under 1%. The earlier
five-triple control results vary with process ordering; the eleven
direct-pair repetitions are the regression gate, not a new speed claim.

Reproduce with each pinned binary built from its exact source commit:
BLOOD_CPU=native, blood build lamaraw_cli.main --release --opt 3 --lto thin.
For each SHA-verified public input, use lamaraw bench --runs 7, independently
run libraw_omp_baseline --runs 1 and rawspeed_baseline --runs 7 --cameras
with the pinned external RawSpeed XML (runtime only), alternate complete
process order as above, verify raw_hash/raw_width/raw_height, and query
GetProcessMemoryInfo PeakWorkingSetSize and PeakPagefileUsage before releasing
the process handle (see bench/run_memory.ps1). No photos, private results or
camera XML are included.

Synthetic tests validate a large two-component scan spanning multiple waves
against an independent per-sample predictor recurrence, serial and regular
DNG decode, finite limits, stuffing, distinct tables, malformed scan order,
transform, symbol 16, truncated input and two concurrent dense decodes.
Native u16 output remains in-place and is not asserted safe for
write-combined GPU memory. This is a speed improvement for the described
DNG subset, not new cameras, full DNG metadata parity or iOS/device runtime.

Code-commit checks: 73/73 release unit tests; C/C++ consumer build and
synthetic CR2 checks passed. All 21 documented public CR2 files were
rechecked against live LibRaw and RawSpeed, including exact geometry,
pixel hashes, both ABI output modes and the previously documented partial
native metadata assertions (including G9/G11 optical black).
The C++ distinct-context consumer completed 32/32 exact synthetic CR2 and
32/32 exact real DNG decodes (M10-R and K-5 II s, 16 byte and 16 typed)
using two independent host threads. Run the optional public-sample test
with test_cr2_threads.exe <sample-a> <sample-b> <fnv-a> <fnv-b>;
this does not require committing photos. Platform runtime/CI results are
reported separately on the exact review head.

## Demand-zero owned DNG output and direct rectangles (2026-12-31)

Source: earlier review branch e944ac733632f5ccf74e298c508e15764c25d948
and candidate ca854e651baca550697acef83ff7655df7f2bb36. Same Windows x64
8-core/16-thread machine, Blood 0.0.28, BLOOD_CPU=native, --release --opt 3
--lto thin. Same six public CC0 input SHA-256s and exact geometry/FNV hashes
in the adaptive-band evidence above. Live LibRaw 0.22.3 OpenMP and RawSpeed
develop-f04002f matched all six independently before timing, and every
timed run preserved the agreed hash and dimensions.

The previous regular CLI owned Vec pays eager single-threaded initialization
on Windows. The new opt-in lamaraw.decode_mapped_bytes API returns a linear
MappedRaw with an OS-owned demand-zero sample mapping. No full-frame Vec
or output serialization is needed. Native checked LE16 bands copy directly
from mapped input into disjoint output regions. Packed uncompressed bands
use the existing decoder through pure per-band callbacks. Independent tiled
LJ92 work is scheduled in small dynamic groups; full predictor-1 interleaved
2-component tiles lend each disjoint destination row synchronously through
a checked native rectangle trampoline, preserving bit-reader and predictor
state in a per-tile context. No tile scratch is allocated on that row path.
Other eligible independent tiles use at most 262144 samples (512 KiB) per
worker of reusable scratch, checked blits and no full-frame temporary.
Finite budgets use the original tile-row band partition and existing budget
accounting; dense single-stream LJ92 uses the prior Vec decoder.

The mapped mode owns its output, exposes metadata, sample count, hash,
explicit copying conversions and a no-copy move to Samples. The prior
RawImage API and existing C ABI remain unchanged. Timing starts before
parse and allocation, stops after all decode workers finish, and excludes
file read, hash, optional dump and release, just as ordinary bench. Do not
compare this with earlier typed C ABI open-file timing or claim application
upload performance, pitched output or write-combined memory compatibility.

Five alternating process triples for the three dense LJ92 cases using
ordinary bench, eleven for the three mapped cases using bench-mapped
(candidate) and bench (earlier branch); prior/candidate/RawSpeed, reversed
on odd pairs. Seven warm release decodes per process. Windows counters from
the retained process handle; peak working set and peak private commit are
whole-process MiB. All samples exact on the specified path.

| Public DNG | Path | Earlier ms | Candidate ms | RawSpeed ms | Candidate/RS paired median | WS earlier / candidate / RS MiB | Private earlier / candidate / RS MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| iPhone 6s Plus | mapped | 9.93 | 4.70 | 5.78 | 0.748 | 39.18 / 40.60 / 42.21 | 45.08 / 65.30 / 39.20 |
| DJI FC6310 | mapped | 10.75 | 4.03 | 6.01 | 0.668 | 81.82 / 81.79 / 83.66 | 58.96 / 62.82 / 79.75 |
| Leica M10-R | Vec | 92.98 | 93.02 | 182.51 | 0.510 | 139.09 / 139.09 / 137.94 | 125.76 / 125.72 / 133.96 |
| Leica Q2 | mapped | 25.86 | 9.57 | 53.12 | 0.180 | 175.32 / 175.54 / 181.05 | 111.55 / 130.64 / 177.18 |
| Pentax 645Z | Vec | 144.40 | 143.78 | 201.42 | 0.712 | 174.29 / 174.29 / 175.69 | 147.16 / 147.16 / 171.93 |
| Pentax K-5 II s | Vec | 37.96 | 37.23 | 73.36 | 0.505 | 60.91 / 60.91 / 56.23 | 78.84 / 78.97 / 52.24 |

All six tested public DNGs are faster than RawSpeed on their specified
standalone API path. This is not all DNGs or all camera modes. DJI and Q2
use less peak working set and private commit than RawSpeed in this run.
The iPhone rectangle path has lower peak WS but higher private commit; the
K-5 II s dense path has higher both. No universal memory win is claimed.

The direct rectangle prototype replaced a dynamic tile-scratch version that
measured 6.01 ms and 45.25 MiB WS on iPhone with 4.74 ms and 40.82 MiB WS in
a separate five-pair screen. Per-tile Huffman pair-LUT caching was rejected
after slower screens. On the final candidate, eleven alternating process
pairs with --max-memory 67108864 (direct bands) vs unlimited (rectangles)
yielded 6.75 / 4.73 ms, paired ratio 0.6924, peak WS 39.34 / 40.53 MiB,
private commit 49.20 / 65.34 MiB. The lower-budget path is a genuine
memory/speed tradeoff, not the same as the maximum-speed path.

Ordinary compatibility Vec regression controls compared to e944ac7:
eleven alternating process pairs, seven decodes per process, all exact.
EOS 5DS varied by +1.28% in the first eleven-pair screen; twenty-one fresh
alternating pairs confirmed below 1%, reported separately rather than
discarding the first screen.

| Control | Earlier ms | New ordinary ms | Paired ratio | WS earlier / new MiB | Private earlier / new MiB |
| --- | ---: | ---: | ---: | --- | --- |
| EOS 5DS CR2, 21-pair confirmation | 111.21 | 111.18 | 0.9964 | 241.00 / 240.95 | 245.70 / 245.35 |
| EOS-1D X Mark II CR2 | 46.44 | 46.63 | 0.9925 | 99.60 / 99.75 | 118.85 / 119.12 |
| iPhone 6s Plus DNG | 10.46 | 9.35 | 0.8829 | 39.08 / 39.22 | 44.86 / 45.10 |
| DJI FC6310 DNG | 11.51 | 11.57 | 1.0078 | 81.82 / 81.82 | 58.96 / 58.94 |
| Leica Q2 DNG | 26.73 | 26.80 | 0.9897 | 175.33 / 175.37 | 111.56 / 111.56 |

The iPhone's presliced two-component row writer also improves the existing
ordinary Vec decoder. No confirmed regression exceeds 1% in the unaffected
controls. The original ordinary Vec path still pays Windows initialization,
so the two newly winning mapped cases must not be presented as ordinary
Vec wins.

Reproduce with the same pinned release executables and SHA-pinned public
inputs, replacing candidate bench with bench-mapped for the three eligible
rows. Optional bench-mapped --dump out.raw writes actual decoded bytes
after the timer, and take_samples transfers the mapping without copying.
All benchmarks and private/peak memory counters use the method in the
preceding section. No user photos or application files are required.

## Public derived lossless DNG corpus (2027-01-01)

The earlier native DNG corpus does not contain the same Bayer/X-Trans
predictor-1 tile geometry as several historical converted DNGs. Four
additional test inputs were generated from CC0 1.0 public RawDB originals
already listed in `corpus/manifest.tsv`, outside the repository. The
following are **derived DNG results**, not additional native camera format
support or replacement claims for the historical files.

Reproduction: obtain the original identified by its SHA-256 below, verify
its length and digest against the manifest, and convert with Adobe DNG
Converter 18.0 (Windows): `-c -p0 -dng1.4 -d <external-output-dir> <input>`.
Do not select linear/demosaiced output. Verify the resulting file hash and
length before testing; reproductions with different byte hashes are not
identical benchmark inputs. Local input names may be chosen to match the
derived filenames below. No raw or converted files are committed.

| Public source | Original SHA-256 | Derived local name | Derived bytes | Derived SHA-256 |
| --- | --- | --- | ---: | --- |
| Canon EOS-1D X Mark II RAW CR2 | `2e372710d546c9b8903a343696af4e7fd245794571f64258ab607a89dfa6aa97` | 1dx2-raw.dng | 21090746 | `143930e404fc0ab40941ed36d1c953b584d2f95b2265cf6aba1fe354f67fc2f8` |
| Canon EOS 5DS RAW CR2 | `3fdb8b7ada3b4a69ed5756fa814bee9bd51c1c22b40e70252a46890e2855df07` | 5ds-raw.dng | 54014118 | `9a53cfd50735865fbf1bdbb0e123baddd17bda526059395791b782661c84df8d` |
| Panasonic DMC-GX85 RW2 | `b60c6cf96efba1b21ed21a5517ddbcab2364e7ae1c349b4873226c16050b3c30` | dmc-gx85.dng | 19033550 | `b9ddf5496e3cda48faa36a97ed062ea294a32ff7589509be3d0709259ca8ed8d` |
| Fujifilm X-T50 lossless RAF | `2353162430a3d4e47ed4adf3e220f2ccdb1ef364a10528bb492432090d448894` | x-t50.dng | 53890662 | `ee3016df19f526cc68c6b62ac669753073ef15df144e14170026f5a1fc0bccd7` |

All four are 256x256 independent lossless JPEG tiles, precision 16,
predictor 1, one mosaic sample per output pixel. Live LibRaw 0.22.3 OpenMP
and RawSpeed develop f04002f agree with both LamaRaw Vec and mapped outputs:

| Derived DNG | Raw dimensions | Tile grid | JPEG components | Exact FNV-1a LE-u16 |
| --- | --- | --- | ---: | --- |
| EOS-1D X Mark II | 5568x3708 | 22x15 | 2 | `f3cb78658c90f41f` |
| EOS 5DS | 8896x5920 | 35x24 | 2 | `3e2e5ff44f538920` |
| DMC-GX85 | 4620x3464 | 19x14 | 2 | `8e21b8bf0c460925` |
| X-T50 | 7728x5152 | 31x21 | 1 | `611f345e42d6c9e0` |

The latter two DNGs have different dimensions than their source RAWs.
RawSpeed/rawler disagree with the LibRaw/RAWmakase native GX85 RW2 hash;
conversion does not resolve this dispute. Nor does it establish native RAF
decoding parity. Keep this evidence separate from the physical source
manifest and camera backlog.

The optimization uses dynamic independent tile groups when the number of
tile rows is below twice the worker count, subject to the existing
unlimited-memory and bounded-scratch conditions. Code-only Huffman LUT hits
that fit in the local reader now consume their magnitudes without a cold
call. The existing combined fast LUT and long-code fallback remain;
a synthetic 1/2-component predictor-1 scan tests signed large magnitudes,
long codes, category 16, byte stuffing and independent pixel recurrence.
No ABI changes or additional full-frame allocations.

Same 8-core/16-thread Windows machine, Blood 0.0.28, `BLOOD_CPU=native`,
`--release --opt 3 --lto thin`. Compare the exact merged main
`83d19083fe6b27cd148ff70ebd2a9413b55553b1` tree to this change, both
using `bench-mapped`; RawSpeed uses the same boundary. The timer includes
metadata, allocation and decoder work, excludes input read; seven warm
decodes per process, eleven alternating process triples. Every timed
process matched the reference hash and geometry. Column ratios are medians
of same-triple ratios, not ratios of independently aggregated medians.

| Derived DNG | Prior main ms | Candidate ms | RawSpeed ms | Candidate/prior | Candidate/RawSpeed | WS prior/new/RS MiB | Private prior/new/RS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| EOS-1D X Mark II | 10.66 | 10.14 | 11.20 | 0.9488 | 0.9033 | 67.35 / 67.38 / 68.85 | 81.96 / 82.07 / 65.72 |
| EOS 5DS | 25.39 | 22.82 | 27.05 | 0.8978 | 0.8449 | 159.54 / 160.08 / 161.35 | 142.98 / 144.34 / 158.36 |
| DMC-GX85 | 8.88 | 8.42 | 9.02 | 0.9408 | 0.9361 | 56.02 / 55.89 / 58.05 | 73.50 / 73.44 / 54.91 |
| X-T50 | 32.41 | 19.93 | 18.58 | 0.6275 | 1.0589 | 134.73 / 135.18 / 136.66 | 118.18 / 118.01 / 133.69 |

All four improve relative to the previous main in this run. Three lead
RawSpeed; X-T50 is still approximately 5.9% slower by the median paired
ratio despite the 37.3% paired time reduction. Peak working set is lower
than RawSpeed in these four cases; private commit is mixed. Wider LUTs,
direct one-component rectangles, earlier 24-bit refill thresholds, and
smaller dynamic tile groups did not demonstrate a better repeatable
speed/memory trade-off in exploratory exact-pixel screens and were not
retained. Do not interpret any of these numbers as speedups for unrelated
DNG modes, ordinary Vec output, the C ABI, or LamaLabPro.

To rerun with PowerShell 7, use `bench/run_derived_dng.ps1 -SampleRoot
<external-derived-directory> -Prior <prior-release-exe> -Candidate
<candidate-release-exe> -LibRaw <libraw-omp-baseline-exe> -RawSpeed
<rawspeed-baseline-exe> -CamerasXml <external-cameras.xml>`. The script
verifies all four SHA-256 values, exact reference and timed outputs,
records timings and process peak memory counters and writes the raw
measurements to the ignored `bench/results/derived-dng.csv`.

### Regression controls and local verification

Eleven alternating process pairs per control (seven warm decodes each,
all exact) compared to the same prior main. The mapped and ordinary
iPhone paths both use the affected row kernel. The dense Vec and
uncompressed controls exercise existing paths.

| Native DNG control | Prior ms | Candidate ms | Paired ratio | WS prior/new MiB | Private prior/new MiB |
| --- | ---: | ---: | ---: | --- | --- |
| iPhone 6s Plus mapped | 4.37 | 4.22 | 0.9875 | 40.50 / 40.77 | 65.47 / 65.53 |
| iPhone 6s Plus Vec | 9.08 | 8.92 | 0.9893 | 39.17 / 39.14 | 45.10 / 44.91 |
| DJI FC6310 mapped | 4.01 | 3.92 | 0.9700 | 81.82 / 81.82 | 62.85 / 62.83 |
| Leica M10-R Vec | 106.22 | 106.53 | 0.9958 | 139.14 / 139.14 | 125.86 / 125.93 |
| Leica Q2 mapped | 12.10 | 11.99 | 0.9976 | 175.54 / 175.54 | 130.66 / 130.64 |
| Pentax 645Z Vec | 144.14 | 144.21 | 1.0005 | 174.28 / 174.24 | 147.16 / 147.14 |
| Pentax K-5 II s Vec | 37.79 | 37.92 | 1.0074 | 60.87 / 60.93 | 78.90 / 78.88 |

All paired median ratios are within 1% of the prior path or better.
Absolute times can vary with CPU conditions; the comparison is the paired
ratio on this run, not the older absolute baselines.

Windows local validation: 80/80 release tests; 62/62 edge; 12/12
property-generated files matched serial and parallel; 843 short fuzz
cases (276 synthetic DNG, 283 synthetic CR2, 284 edge mutation) with no
findings. ABI export gate: 36 required symbols, C and C++ consumers,
plus 32/32 distinct-context concurrent decodes. All six native public
DNGs, 21 public CR2 files, and four derived DNGs matched the live LibRaw
and RawSpeed geometry/hashes, and both C ABI output variants matched the
truth hash. All eligible mapped and finite-memory DNG variants matched
as well. Native CR2 metadata assertions were rechecked. Device Android and
iOS runtime are not established by these Windows checks.

## Overlapping-bit refill follow-up (2027-01-01)

The one-component predictor-1 row now overlaps the partial next byte from
an FF-free 64-bit load. The extra bits are beyond the valid bit count and
are the same byte seen by the next fast refill. At every slow-reader or row
boundary, explicitly clear those bits to restore the shared reader's zero
padding invariant. No new allocation or API change.

Compared against merged main `961071185c23bb6a1ce70f1f9671a1f6bcc57b0c`
with the same four SHA-pinned derived DNGs and 11 alternating triples using
the preceding method, all exact. Fresh measurements are separate from
earlier runs; ratios are medians of paired process ratios.

| Derived DNG | Prior ms | New ms | RawSpeed ms | New/prior paired | New/RawSpeed paired | WS prior/new/RS MiB | Private prior/new/RS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| EOS-1D X Mark II | 9.77 | 9.74 | 10.98 | 0.9939 | 0.8853 | 67.55 / 67.60 / 68.82 | 82.16 / 82.04 / 65.73 |
| EOS 5DS | 22.10 | 22.18 | 25.93 | 1.0098 | 0.8554 | 159.98 / 160.01 / 161.36 | 144.16 / 144.06 / 158.38 |
| DMC-GX85 | 8.56 | 8.49 | 9.18 | 0.9976 | 0.9331 | 56.10 / 56.02 / 58.06 | 73.82 / 73.55 / 54.89 |
| X-T50 | 20.16 | 19.77 | 19.44 | 0.9867 | 1.0110 | 135.10 / 135.02 / 136.57 | 117.78 / 118.01 / 133.64 |

X-T50 improved by 1.33% by paired median, with exact output and essentially
unchanged peak memory. It remains 1.10% behind RawSpeed by the paired median.
Do not infer a win across every DNG. More complex alternatives (fused
magnitude shifts, right-aligned reservoir, unified and wider LUTs, weighted
tile groups, and unstuffed direct bit-offset reads) did not achieve a robust
improvement and were discarded. The 26-bit threshold and partial-prefix
FF screen were not retained either.

Windows release proof: 81/81 unit tests, including independent pixel
recurrence and sentinel-checked cropped writes across seven row widths;
62/62 edge cases; 12/12 property cases; 862 short fuzz cases with no findings
(281 synthetic DNG, 290 synthetic CR2, 291 edge mutation); 36 ABI symbols
and 32 concurrent synthetic C/C++ calls passed. The four derived DNGs
matched both actual byte and typed C ABI output hashes.

## CR3 reference subset (2027-01-01)

Two SHA-pinned public CR3 mosaics listed in [CR3.md](../docs/CR3.md) matched
three live independent decoders on Windows. RawSpeed did not support the
files; no claim of a comparison to a CR3 decoder that cannot decode them.
Blood 0.0.28, native CPU, release opt 3 thin LTO; five rotating process groups
of five decoders, each with seven warm decode runs, input read excluded and
output allocation included. Every timed output agreed in full geometry,
sample count and hash. Peak working set and peak private commit are
process medians, in MiB.

| Mode | Vec ms | Mapped ms | LibRaw OpenMP ms | RAWmakase ms | rawler ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| EOS RP CRAW | 48.58 | 43.75 | 68.16 | 214.89 | 126.16 |
| EOS R6 Mark II RAW | 51.04 | 45.33 | 54.16 | 161.96 | 165.78 |

Mapped/Vec paired ratios: 0.9006 (RP), 0.9017 (R6m2). Mapped/LibRaw paired
ratios: 0.6427 and 0.8655 respectively. The ordinary Vec and mapped paths
were faster than the three reference libraries on these two exact inputs
in this run. Mapped output is about 1.56x and 1.16x faster than the fastest
reference by paired medians.

| Mode | Peak WS Vec / mapped / LibRaw / RAWmakase / rawler | Peak private Vec / mapped / LibRaw / RAWmakase / rawler |
| --- | --- | --- |
| EOS RP CRAW | 73.30 / 73.30 / 78.93 / 280.26 / 246.91 | 77.59 / 78.08 / 76.10 / 313.14 / 259.33 |
| EOS R6 Mark II RAW | 76.25 / 76.34 / 83.68 / 250.00 / 270.99 | 57.52 / 61.42 / 80.69 / 371.10 / 277.07 |

No claim of a universal memory win: RP mapped private commit is slightly
higher than LibRaw, although working set is lower. All performance claims
are limited to these exact physical samples. Reproduce with PowerShell 7
`bench/run_cr3_public.ps1`, the two public inputs stored externally as
`rp-craw.cr3` and `r6m2-raw.cr3`, and the executable paths listed in the
script parameters. Use `bench/run_camera_truth.ps1` for independent full
geometry/hash and C ABI checks against the corpus manifest.

## CRW native CIFF Linux reference subset (2027-01-01)

Separate from Windows results. Shared Linux x64 VM, Blood
0.0.28 generic CPU, LLVM19 release opt 3 thin LTO; before scalar CIFF decoder
`1e59a56dd8eda7c5725886335cf2469d6bba40ad`, after exact source commit
`f37e81b5bf7710260db12c9f1a6d90b17ff0cf10`. Pinned non-OpenMP LibRaw 0.22.3
reference helper compiled GCC -O3. Five process groups, alternating before/after, seven decode
runs per median, input read excluded; allocation and parsing included.
The LibRaw C API baseline warms once, then measures open_buffer + unpack,
with pixel hash outside the timed region. All full output dimensions, sample
counts and hashes agree on every run. RawSpeed, rawler and RAWmakase are not
timed here; no universal fastest-decoder or memory claim.

| Camera | Scalar ms | Grouped ms | LibRaw ms | Paired grouped/scalar | Paired LibRaw/grouped |
| --- | ---: | ---: | ---: | ---: | ---: |
| EOS 10D | 46.09 | 38.05 | 88.57 | 0.8405 | 2.30x |
| EOS 300D | 43.50 | 36.06 | 85.51 | 0.8193 | 2.25x |
| EOS D30 | 22.07 | 19.90 | 46.30 | 0.8833 | 2.45x |
| EOS D60 | 48.42 | 40.17 | 94.66 | 0.8260 | 2.35x |
| EOS Digital Rebel | 46.38 | 39.59 | 99.87 | 0.8523 | 2.47x |
| PowerShot G1 | 21.21 | 22.04 | 46.88 | 1.0096 | 2.14x |
| PowerShot G6 | 53.69 | 45.85 | 114.51 | 0.8702 | 2.39x |

Six low-plane samples improve 11.7–18.1% by paired medians; the G1 high-bit-only
control is essentially unchanged (+1.0%, shared-host variability). LibRaw
paired speedups are 2.14–2.47x on these seven specific inputs. G6 has a slow
outlier in one paired run: see verbatim [five process groups](evidence/crw-linux-2027-01-01.tsv).
Peak memory was not measured in this shared VM, and these timings must not be
compared against Windows data. Reproduce the Linux LibRaw reference with
`bench/baselines/libraw/libraw_memory_linux.cpp` compiled against the pinned
LibRaw 0.22.3 non-OpenMP static archive (e.g. `g++ -O3 -std=c++17 -I <LibRaw> <source> <libraw.a> -lpthread -lm -lz -o libraw-memory`).
The candidate uses `lamaraw bench --runs 7 <file>`; repeat five rotating
process groups and verify SHA/FNV against [CRW.md](../docs/CRW.md) before timing.

## CR3 CTMD reference rerun (2027-01-01)

Repeat of the two original public CR3 Windows inputs after native CTMD
calibration, exact code commit `e06df0e8d478aac5dfbff2b31b7a37d2349dafbe`.
Same native Blood 0.0.28, release opt 3 thin LTO, five rotating groups and
seven warm-run decode medians, three live references, exact geometry and
hash on every timed output. See [raw measurements](evidence/cr3-ctmd-windows-2027-01-01.csv).
No claim of a statistically significant speedup from metadata parsing:
medians are comparable to the previous run and maintain the performance lead.

| Mode | Vec ms | Mapped ms | LibRaw OpenMP ms | RAWmakase ms | rawler ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| EOS RP CRAW | 47.22 | 43.31 | 66.92 | 211.86 | 128.77 |
| EOS R6 Mark II RAW | 49.66 | 44.63 | 52.95 | 162.33 | 164.74 |

Mapped/Vec paired ratios 0.9172 and 0.9006; mapped/LibRaw ratios 0.6443 and
0.8430 (1.55x and 1.19x, respectively).

| Mode | Peak WS Vec / mapped / LibRaw / RAWmakase / rawler | Peak private Vec / mapped / LibRaw / RAWmakase / rawler |
| --- | --- | --- |
| EOS RP CRAW | 73.52 / 73.65 / 78.95 / 280.38 / 246.83 | 77.71 / 78.36 / 76.09 / 313.36 / 259.50 |
| EOS R6 Mark II RAW | 76.34 / 76.25 / 83.68 / 238.88 / 271.06 | 57.64 / 61.28 / 80.76 / 371.79 / 277.19 |

Limits stay unchanged: RawSpeed cannot decode these CR3 inputs; mapped RP
private commit remains slightly higher than LibRaw, and no broader CR3
memory or speed win is inferred beyond the two timed samples.

## Native X-T50 RAF reference benchmark (2027-01-01)

Code commit `0d142013c1996cc491b90f4cc67876b3f6decb22`; the same
SHA-verified public native 14-bit lossless X-Trans RAF described in
[RAF.md](../docs/RAF.md). Every one of 42 process results matches geometry
7872x5196, one plane and FNV-1a `8d06ef475245ca81`.
Windows x64, Blood 0.0.28, native CPU, release opt 3 thin LTO.
Seven rotated process groups, seven warm decode runs per process, no
simultaneous builds or tests. Includes allocation and decode; excludes
file read. Median process decode times and peak process memory in MiB
(not allocations scoped to decoder alone).

| Decoder | Decode ms | Peak working set MiB | Peak private MiB |
| --- | ---: | ---: | ---: |
| LamaRaw Vec | 82.85 | 123.64 | 94.64 |
| LamaRaw mapped | 73.56 | 123.64 | 98.52 |
| LibRaw OpenMP | 180.41 | 130.27 | 127.58 |
| RawSpeed | 126.40 | 131.60 | 128.39 |
| RAWmakase | 236.57 | 286.15 | 282.91 |
| rawler | 182.75 | 300.31 | 298.16 |

Median paired ratios Vec/RawSpeed 0.6537 (1.53x), mapped/RawSpeed
0.5890 (1.70x). Both paths have lower peak working set and private
memory than the four reference processes in this measurement; mapped
has higher private memory than Vec. No inference about other RAF modes,
camera coverage or a universal speedup. This is the native RAF, not
the separate derived X-T50 DNG benchmark.

[Raw 42 process measurements](evidence/raf-xt50-windows-2027-01-01.csv).
Reproduce with `pwsh -File bench/run_raf_public.ps1` and the documented
required sample, candidate, four reference executables and camera XML
parameters; use `-Pairs 7 -Runs 7`.

## Native DMC-GX85 V4 RW2 fixed-position predictors (2027-01-01)

Generic source `462fa8797f6961651bfbf541c2348fb2809c6c65` vs optimized
`2ac62cf66b7b7df83130e9c6652d9243a410dd3a`. Same SHA-pinned physical
DMC-GX85 12-bit V4 native RW2 in [RW2.md](../docs/RW2.md). Windows x64,
Blood 0.0.28, native CPU, release opt 3 thin LTO; seven rotating process
groups, seven warm decode runs per process, includes output allocation and
decode, excludes file read. All 63 process results have matching geometry
4816x3464, 16,682,624 samples and their recorded expected per-reference
hashes. The default RawSpeed and rawler hashes remain disputed.

| Decoder | Decode ms | Peak working set MiB | Peak private MiB | FNV |
| --- | ---: | ---: | ---: | --- |
| Generic Vec | 9.78 | 55.68 | 52.64 | 5997db9de817b63f |
| Generic mapped | 6.26 | 55.68 | 56.55 | 5997db9de817b63f |
| Optimized Vec | 6.52 | 55.64 | 52.63 | 5997db9de817b63f |
| Optimized mapped | 3.25 | 55.66 | 56.56 | 5997db9de817b63f |
| LibRaw OpenMP | 95.51 | 56.72 | 53.49 | 5997db9de817b63f |
| RawSpeed preserve-zero | 6.24 | 59.20 | 55.85 | 5997db9de817b63f |
| RAWmakase | 9.22 | 93.58 | 90.35 | 5997db9de817b63f |
| RawSpeed default (disputed) | 6.63 | 61.03 | 56.91 | bc243f56c19a46d2 |
| rawler default (disputed) | 16.49 | 132.68 | 129.78 | 1de9afcbda318594 |

Median paired optimized/generic ratios Vec 0.6670 (1.50x), mapped 0.5217
(1.92x). Mapped/LibRaw 0.0340 (29.41x), mapped/RAWmakase 0.3518 (2.84x),
mapped/RawSpeed preserve-zero 0.5227 (1.91x). Vec/LibRaw 0.0683,
Vec/RAWmakase 0.7093, Vec/RawSpeed preserve-zero 1.0449 (4.49% slower).
Mapped working set is lower than the exact comparators, but private
memory is higher than LibRaw and preserve-zero RawSpeed; memory counters
are process peaks, not decoder-only allocations. No speed ratio against
the differing default outputs is used as an exact-output performance claim.

[Raw 63 process measurements](evidence/rw2-gx85-windows-2027-01-01.csv).
Reproduce with `bench/run_rw2_public.ps1 -Pairs 7 -Runs 7` using the
generic and optimized candidate executables and pinned reference binaries.
Build preserve-zero RawSpeed with unchanged baseline code and pinned
f04002f except the explicit `decoder->interpolateBadPixels = false;`
flag after `failOnUnknown = false`, as described in [RW2.md](../docs/RW2.md).
This is one physical sample and policy, not broader camera or format parity.

## Native C1 mapped lossless DNG rectangles (2027-01-01)

Prior source `c780c59261dcb681cd1e72afd5a0f62eb6380707`, optimized source
`80887beea7929d305050c13ec3cb0fc050011a81`. The new native predictor-1
one-component rectangle uses the parsed canonical 11-bit table with a
composite signed magnitude base, low missing bits and total code length.
The common path adds the remaining low bits without separate full/code-only
branches. The FF-free refill overlaps a partial byte and clears it before
a slow unstuffing refill. Unlike padded EOF decoding, the native path
requires actual available bits and rejects an incomplete code or residual;
eligible malformed tiles are not retried through a padded reader.
It writes the whole or cropped output rectangle directly, no full tile
scratch or blit. Other components/layouts are unchanged.

Same four SHA-pinned derived public DNGs and live LibRaw and RawSpeed
preflights. Windows x64, Blood 0.0.28, native CPU, release opt3 thin LTO,
seven rotating process triples and seven warm runs per process, read excluded.
All preflights and all timed hashes and dimensions exact.

| Derived DNG | Prior mapped ms | Native C1 mapped ms | RawSpeed ms | New/prior paired | New/RS paired | WS old/new/RS MiB | Private old/new/RS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| EOS-1D X Mark II | 9.48 | 9.53 | 9.98 | 1.0000 | 0.9492 | 67.45 / 67.26 / 68.86 | 82.20 / 81.99 / 65.75 |
| EOS 5DS | 20.78 | 20.76 | 24.07 | 0.9966 | 0.8636 | 160.12 / 160.10 / 161.39 | 144.14 / 144.20 / 158.39 |
| DMC-GX85 | 8.24 | 8.21 | 8.18 | 0.9964 | 0.9975 | 56.08 / 56.15 / 58.04 | 73.51 / 73.52 / 54.92 |
| X-T50 | 18.37 | 15.81 | 17.63 | 0.8606 | 0.8934 | 135.16 / 134.61 / 136.63 | 118.06 / 117.77 / 133.70 |

X-T50 mapped is 13.94% lower decode time than prior on the paired median,
10.66% lower than RawSpeed (1.12x). The other three are two-component
controls, unchanged within measurement noise. GX85 is essentially tied
with RawSpeed. Process peak working set and private memory are small
changes; do not infer universal memory or speed superiority. Earlier
non-inlined native and 11/12-bit full-fuse variants were not retained.

[Raw per-process results](evidence/dng-native-c1-derived-windows-2027-01-01.csv).
All six SHA-pinned native DNG Vec hashes also matched the existing ledger,
and the three previously mapped-eligible inputs (FC6310, iPhone 6s Plus, Q2)
remained exact; the same three dense/linearized inputs remain unsupported
for mapped output. [Native regression evidence](evidence/dng-native-c1-regression-windows-2027-01-01.csv).
No expansion in physical camera or compression coverage.

Windows validation: 98/98 Blood release tests, 36 C ABI symbols and
all C/C++ consumers, native 12/16-bit full/cropped/premature-tail tests
and 1,500 mutations under optimized and ASan/UBSan, seven independent
Blood mapped wrapper row widths; 2,682 full-suite mutations, 62 edge cases,
12 serial/parallel properties, 297 edge mutations, all pass. Android
API 28 arm64 cross-build checks 41 ABI exports, 16 KiB alignment and
DNG/CR2 consumer linkage; SHA-256
`da476e50076652ad6be7f246ed60760089004da5f6a463f65fe19888756c3500`.
No Android device runtime verified. The native C1 optimization in this
commit is mapped-only; Vec and typed C ABI are not implicitly accelerated.

## Native C1 caller-owned slice DNG optimization (2027-01-01)

Prior source 80887beea7929d305050c13ec3cb0fc050011a81 and candidate
84837f2f7bf7d3cb84f4aa6c0c628816f3061a49. Eligible parallel one-component
predictor-1 tiles now use the same strict native composite LUT through a
direct mutable slice, without a returned pointer or a second header parse.
Pure callback and finite serial paths remain unchanged. Measured separately:
ordinary Vec CLI decode and C ABI caller-owned u16 (fresh demand-zero
allocation included; file open/read excluded). Only compare within a path.

| Derived DNG | Vec old/new ms | Vec paired ratio | Typed old/new ms | Typed paired ratio | Vec WS old/new MiB | Typed WS old/new MiB | Vec private old/new MiB | Typed private old/new MiB |
| --- | --- | ---: | --- | ---: | --- | --- | --- | --- |
| EOS-1D X Mark II | 13.77 / 13.67 | 0.9870 | 8.58 / 8.67 | 1.0096 | 66.26 / 66.19 | 67.59 / 67.59 | 76.74 / 76.99 | 101.87 / 101.80 |
| EOS 5DS | 32.93 / 33.01 | 1.0006 | 20.66 / 20.25 | 0.9803 | 159.00 / 159.05 | 160.05 / 160.12 | 138.62 / 138.23 | 194.74 / 194.54 |
| DMC-GX85 | 11.60 / 11.59 | 1.0026 | 7.80 / 7.76 | 0.9945 | 54.64 / 54.60 | 56.69 / 56.51 | 65.37 / 64.77 | 88.73 / 88.58 |
| X-T50 | 29.49 / 28.14 | 0.9586 | 20.35 / 17.99 | 0.8833 | 134.11 / 134.34 | 135.43 / 135.53 | 113.71 / 114.07 | 169.92 / 169.93 |

Seven rotated process groups of four paths, seven warm runs per process;
all 112 rows exact expected geometry/hash. X-T50 typed 11.67% lower
paired decode time, Vec 4.14% lower. Other three controls are within noise.
Process peak memory essentially unchanged. [Raw paired results](evidence/dng-native-slice-paired-windows-2027-01-01.csv).
Reproduce with bench/run_dng_native_slice.ps1, supplying each exact CLI
and its separately linked C ABI runner next to the corresponding DLL.

All ten SHA-pinned public DNGs (six native and four derived) exact on
Vec, byte and typed ABI: [30-row regression](evidence/dng-native-slice-regression-windows-2027-01-01.csv).
Windows 99/99 Blood release,36 ABI exports, all C/C++ consumers, seven
direct-slice row-width fixtures, 2,650 full-suite mutations with no
findings; 62 edge cases,12 serial/parallel properties,296 edge mutations.
Android API 28 arm64 41 exports,16 KiB alignment,DNG/CR2 consumer linkage;
SHA-256 `66746a7d3667e32e35ecc5338363193eb92d3f80e01bf8cb546fc21b144f2c0e`.
No runtime verification. No broader format support claim.

## Bounded CR2 and compact dense LJ92 lookup (2027-01-01)

Prior exact source aca440064a41a57d8738437ad1010322533986b0 and candidate
b0935ac30acfbae4a04c8945eb4289c47dd754fe, Windows x64, Blood 0.0.28,
native CPU release opt 3/thin LTO, 8 cores/16 threads. The nonrestart CR2
parallel route now keeps one reusable ~2 MiB unstuffed entropy window with
16 lookahead bytes and bounded speculative scratch. The shared resolver
uses one 64-bit load per arbitrary prefix and a compact 12-bit
combined-code/difference lookup; uncommon codes use the canonical table
and CR2 category-16 convention. A failed proof reruns the existing full
input/serial fallback; finite-memory serial routing is unchanged.
DNG dense windows reuse the same compact lookup. This does not change
the previously measured C1/C2 tiled paths or add physical camera coverage.

Reproduce the two datasets with bench/run_bounded_ljpeg.ps1, -Corpus CR2
or -Corpus DenseDNG, public SHA-pinned paths supplied outside the repo,
prior/candidate release binaries and respective ABI DLL runners,
-RawSpeed, -CamerasXml, -LibRaw, -Pairs 7 -Runs 7. Seven rotating process
groups of seven warm decodes; every one of the 84 CR2 and 210 DNG process
rows matched the reference geometry and pixel hash. Vec timing excludes file
read, includes parse, output allocation and decode. Typed ABI timing uses an
open input handle and fresh demand-zero caller output, so compare only
within each path. Peak working set (WS) and peak process private commit are
whole-process MiB; they are not decoder-only allocation counts.

### Native CR2

| Public camera | Vec old/new ms | New/old paired | WS old/new MiB | Private old/new MiB | Typed old/new ms | Typed paired | Typed WS old/new MiB | Typed private old/new MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| EOS 5DS | 107.15/97.27 | 0.9091 | 240.88/167.04 | 246.16/148.78 | 81.12/72.28 | 0.8957 | 246.35/172.16 | 308.26/211.53 |
| EOS-1D X Mark II | 42.69/39.46 | 0.9252 | 99.85/74.11 | 119.18/87.55 | 33.03/29.25 | 0.8849 | 102.27/77.05 | 147.26/115.67 |

| Public camera | RawSpeed ms / new Vec speedup | LibRaw OpenMP ms / new Vec speedup | RS WS/private MiB | LR WS/private MiB |
| --- | ---: | ---: | ---: | ---: |
| EOS 5DS | 183.98 / 1.899x | 697.88 / 7.200x | 165.77/162.02 | 164.85/161.93 |
| EOS-1D X Mark II | 77.71 / 1.965x | 281.09 / 7.149x | 70.20/66.27 | 69.13/65.95 |

The 5DS paired Vec decode time falls 9.09%, peak WS 30.65% and private
commit 39.56%; the 1D X II paired Vec time falls 7.48% and WS 25.78%.
The typed route improves 10.43% and 11.51% respectively. New WS is close
to, but not lower than, RawSpeed or LibRaw on these files; 5DS Vec private
commit is lower than both while 1D X II is higher. [84 exact process rows](evidence/cr2-bounded-windows-2027-01-01.csv).

### Dense single-strip DNG and controls

| Public camera | Vec old/new ms | New/old paired | WS old/new MiB | Private old/new MiB | Typed old/new ms | Typed paired | Typed WS old/new MiB | Typed private old/new MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Leica M10-R | 87.17/77.58 | 0.8955 | 139.12/139.19 | 125.94/126.01 | 66.39/55.87 | 0.8397 | 144.12/144.18 | 183.16/182.93 |
| Pentax 645Z | 137.08/121.71 | 0.8916 | 174.34/174.32 | 147.06/146.98 | 109.92/93.93 | 0.8536 | 180.78/180.80 | 221.00/221.20 |
| Pentax K-5 II s | 35.57/32.37 | 0.9080 | 60.91/60.95 | 78.92/78.90 | 27.86/24.38 | 0.8769 | 62.62/62.61 | 101.18/101.24 |
| Apple iPhone 6s Plus (tile control) | 8.42/8.14 | 1.0106 | 39.14/39.37 | 44.05/45.13 | 5.82/6.18 | 1.0132 | 40.15/40.18 | 59.45/59.15 |
| DJI FC6310 (uncompressed control) | 10.21/10.21 | 1.0019 | 81.85/81.84 | 58.96/58.93 | 4.17/4.22 | 1.0159 | 83.34/83.36 | 102.37/102.37 |

| Public camera | RawSpeed ms / new Vec speedup | LibRaw OpenMP ms / new Vec speedup | RS WS/private MiB | LR WS/private MiB |
| --- | ---: | ---: | ---: | ---: |
| Leica M10-R | 182.14 / 2.349x | 569.17 / 7.321x | 137.95/133.96 | 136.71/133.68 |
| Pentax 645Z | 200.44 / 1.646x | 712.80 / 5.862x | 175.70/171.92 | 174.63/171.66 |
| Pentax K-5 II s | 72.27 / 2.232x | 226.92 / 7.003x | 56.23/52.24 | 55.13/51.87 |
| Apple iPhone 6s Plus | 4.71 / 0.591x | 163.76 / 20.098x | 42.23/39.19 | 39.11/35.80 |
| DJI FC6310 | 5.88 / 0.577x | 24.26 / 2.376x | 83.67/79.76 | 82.46/79.25 |

Three dense DNG Vec paths improve 9.20-10.84% and typed paths 12.31-16.03%
by paired medians. Memory is essentially unchanged. The tiled/uncompressed
controls are unchanged within small timing variation; their ordinary Vec
route is still behind RawSpeed and is not declared a win. Mapped output
has separate results elsewhere in this report. [210 exact process rows](evidence/dng-bounded-compact-windows-2027-01-01.csv).
No cross-format or device-performance claim follows.

Exact-source regression b0935ac30acfbae4a04c8945eb4289c47dd754fe:
101/101 release Blood tests, 36 required ABI exports and all C/C++ consumers
(including 1600x1200 same/distinct-table CR2 fixtures of 4,021,855 and
3,820,847 bytes, exact 67c62b18eeae6ce4 and 63211f5b27b7206a), 2,620
full-suite mutations without findings, 62 edge cases, 12 serial/parallel
properties, 297 edge mutations. Android API 28 arm64 cross-build, 41 exports,
16 KiB alignment and DNG/CR2 linkage; SHA-256
684dc2c53b7bbb6b7a3925de88f19917637b4a19073f560c5a5dba7c05f8dc42.
No Android device execution claimed.

## Caller borrowed encoded input and typed output (2027-01-01)

Exact source 6bfed613944db7d2d3805205ccf3ff4bb08daeb7. The additive
ABI-1 shape and full packed u16 functions allow the host to pass
immutable, disjoint encoded input and naturally aligned output for a
single call, without an owned file-handle copy of the encoded bytes.
Format scratch can still be allocated. Existing owned-file APIs remain
unchanged.

On Windows x64, Blood 0.0.28 native release opt 3/thin LTO, the same
DLL, same SHA-pinned public files, and bench/cabi_borrowed_win.c
compare the existing opened path handle against a read-only OS
mapping borrowed by the new API. File open/mapping and shape query
are outside timing for both; each timed decode includes fresh
demand-zero output allocation. The borrowed decode validates metadata
during the call. Seven rotating pairs of seven warm runs, all 98
process rows exact on geometry and every u16 LE FNV-1a. Use
bench/run_bounded_ljpeg.ps1 -BorrowedInput -Corpus CR2 or DenseDNG
with the same current CLI and same borrowed runner in both executable
arguments. Whole-process peak working set and private commit are MiB.

| Public camera | Owned / borrowed ms | Paired borrowed / owned | WS owned / borrowed MiB | Private owned / borrowed MiB |
| --- | ---: | ---: | ---: | ---: |
| EOS 5DS CR2 | 73.24 / 72.71 | 1.0103 | 172.13 / 167.00 | 211.48 / 153.43 |
| EOS-1D X Mark II CR2 | 28.79 / 28.95 | 1.0062 | 77.06 / 74.10 | 115.55 / 92.14 |
| Leica M10-R DNG | 56.20 / 63.49 | 1.0244 | 144.14 / 139.85 | 183.28 / 131.00 |
| Pentax 645Z DNG | 94.83 / 94.87 | 0.9998 | 180.82 / 174.21 | 221.36 / 151.80 |
| Pentax K-5 II s DNG | 24.55 / 24.19 | 0.9862 | 62.62 / 61.45 | 101.20 / 83.54 |
| Apple iPhone 6s Plus DNG | 6.09 / 5.92 | 0.9962 | 40.21 / 40.03 | 58.58 / 49.39 |
| DJI FC6310 DNG | 4.23 / 4.92 | 1.1651 | 83.34 / 83.08 | 102.37 / 64.04 |

The 5DS private commit drops 58.05 MiB, 645Z drops 69.56 MiB and FC6310
drops 38.33 MiB. Paired decode timing is close to the existing owned
path on six of seven; the fast uncompressed DJI case incurs a 16.51%
paired time tradeoff for its lower commit. The API is opt-in and is
not claimed to improve every decode's speed or reduce physical working
set by the same amount as private commit. It does not replace the
owned-file metadata, preview and strided/ROI APIs or establish application
integration. No change in physical camera coverage.

[28 exact CR2 process rows](evidence/cr2-borrowed-input-windows-2027-01-01.csv);
[70 exact DNG process rows](evidence/dng-borrowed-input-windows-2027-01-01.csv).

Exact-source final regression 6bfed613944db7d2d3805205ccf3ff4bb08daeb7:
101/101 Windows release Blood tests, 38 required ABI exports, all C/C++
consumers including borrowed CR2/DNG and strict restart shape/negative
checks, 2,647 full-suite mutations without findings, 62 edge tests,
12 serial/parallel properties and 299 edge mutations. Android API 28 arm64
cross-build, 43 ABI exports, 16 KiB ELF alignment and DNG/CR2 consumer
linkage; SHA-256 e5a41bef0b3fad773635d827e6bf6c4c2bbe95588c559d85478b626fe6595359.
No Android device execution claimed.

## Expanded six-file Canon CR3 reference benchmark (2027-01-01)

Merged decoder `26f26deb0d4024942c407d45d41b7f978a66d722`, Windows x64,
Blood 0.0.28 native release opt 3 thin LTO. Five rotating process groups,
each with seven warm-run medians; all 150 timing rows matched dimensions,
sample count and the consensus FNV hash. The same pinned LibRaw 0.22.3
(OpenMP), RAWmakase 0.1.0 and rawler 0.8.0 reference binaries were used.
RawSpeed develop-f04002f does not decode these files and has no timing
comparison. The run exhibited substantial time variability, particularly
for the larger CRAW files; the medians are an observed run, not a claimed
code speedup or an idle-machine best case. [Raw measurements](evidence/canon-cr3-six-windows-2027-01-01.csv).

| Mode | Vec ms | Mapped ms | LibRaw ms | RAWmakase ms | rawler ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| EOS R10 CRAW | 66.47 | 68.27 | 74.53 | 196.96 | 207.57 |
| EOS R10 RAW | 62.49 | 52.46 | 65.58 | 178.90 | 203.94 |
| EOS R5 CRAW | 299.93 | 258.55 | 186.65 | 647.29 | 647.26 |
| EOS R5 RAW | 105.38 | 97.24 | 126.77 | 338.10 | 656.44 |
| EOS R7 CRAW | 138.75 | 135.20 | 104.60 | 354.46 | 244.34 |
| EOS R7 RAW | 73.10 | 67.92 | 78.68 | 227.77 | 228.30 |

LamaRaw's mapped or Vec path was fastest on four of these six files. LibRaw
was faster on two CRAW cases (R5 and R7); these are explicit optimization
targets. Peak working set and private memory (MiB), medians of the same
five process measurements:

| Mode | Peak WS Vec / mapped / LibRaw / RAWmakase / rawler | Peak private Vec / mapped / LibRaw / RAWmakase / rawler |
| --- | --- | --- |
| EOS R10 CRAW | 80.03 / 80.11 / 84.47 / 229.60 / 270.92 | 57.05 / 60.78 / 81.52 / 227.27 / 276.72 |
| EOS R10 RAW | 87.49 / 87.44 / 94.55 / 239.57 / 290.97 | 56.95 / 60.85 / 91.70 / 237.14 / 296.89 |
| EOS R5 CRAW | 114.09 / 114.38 / 120.55 / 649.28 / 410.42 | 109.78 / 109.89 / 117.84 / 708.97 / 408.18 |
| EOS R5 RAW | 128.75 / 128.74 / 134.73 / 401.35 / 449.12 | 97.80 / 101.57 / 131.80 / 523.02 / 446.89 |
| EOS R7 CRAW | 86.25 / 86.45 / 91.17 / 474.40 / 307.28 | 83.32 / 83.77 / 88.39 / 541.92 / 313.81 |
| EOS R7 RAW | 97.49 / 97.61 / 102.18 / 297.16 / 337.91 | 73.30 / 77.26 / 99.21 / 434.25 / 344.62 |

`bench/run_cr3_public.ps1 -Sha256` selects consensus-backed CC0 CR3
manifest entries by exact input hash; the original two-file default remains
available. Supply the same release candidate/reference binaries, five
pairs, and the external sample root. The script does not retain local
input paths in its measurements.

### Rejected CR3 output-row fusion experiment

A separate experimental comparison fused signed clamp and Bayer scatter,
removed the temporary u16 row in the wavelet path and swapped predictor
row buffers rather than copying the prior lossless row. The original and
experimental binaries were tested in rotating groups with seven warm runs
for each mode and five pairs, against the same six SHA-pinned inputs. The
experimental focused CR3 tests passed (5/5) and all 120 timed rows had exact
sample hashes. Nevertheless, performance was mixed:

| Mode | Vec before / experiment ms | Mapped before / experiment ms |
| --- | --- | --- |
| EOS R10 CRAW | 56.65 / 53.04 | 49.00 / 50.48 |
| EOS R10 RAW | 57.32 / 52.25 | 52.61 / 48.88 |
| EOS R5 CRAW | 178.52 / 195.44 | 173.08 / 174.34 |
| EOS R5 RAW | 97.46 / 97.77 | 89.37 / 88.50 |
| EOS R7 CRAW | 131.27 / 131.80 | 123.04 / 125.03 |
| EOS R7 RAW | 72.60 / 71.90 | 60.26 / 66.32 |

Peak working set and private memory remained comparable; the row-level
scratch reduction did not materially reduce process memory. Because this
experiment regressed multiple cases, it was **rejected and is not included
in the decoder**. The baseline above is still the measured shipped source.
The experimental patch was retained only in the local ignored build
directory (SHA-256
`b36877eb55a95db6c3bc3050730ba5120b3dc93b7dde9ed7e15bd91a0dc3b8d3`).
[Before/after raw measurements](evidence/canon-cr3-fused-experiment-rejected-2027-01-01.csv).
The runner's optional `-BeforeCandidate` mode rotates both Vec and mapped
builds for future experiments. No improvement claim is made for this code.

## Legacy Canon TIFF normal-path control (2027-01-01)

Paired Windows x64 native release `26f26de` (before) versus integrated
`7fc8363` (after), five process groups alternating order with seven warm
decode runs each. Same SHA-pinned inputs, dimensions and exact FNV on all
30 measurements. [Raw observations](evidence/canon-legacy-unaffected-paired-2027-01-01.csv).

| Unaffected existing mode | Before median ms | After median ms |
| --- | ---: | ---: |
| Leica Q2 DNG | 27.87 | 27.52 |
| EOS RP CR3 CRAW | 52.86 | 52.83 |
| EOS 5DS CR2 | 123.39 | 129.93 |

The first 5DS result suggested a slowdown, so the control was repeated
in eleven alternating groups. Before/after separate medians were
119.59/121.71 ms; the median of within-pair after/before ratios was 0.996.
[Repeat observations](evidence/canon-legacy-unaffected-5ds-repeat-2027-01-01.csv).
The two runs do not establish a consistent normal-path regression or a
speed improvement; measurement variability prevents a universal 1%
guarantee. No speed claim is made for the new synthetic-only TIFF decoder.

### Per-sample independent reference update

Historical Rawler 0.8.0 baseline entries are unchanged except the native
Canon PowerShot Pro70 manifest row, SHA-256
3e583286dd5e63b03aca3de6671b7921fc9fd814a7f4cbed50a20c028728c802.
That specific row's original Rawler 0.8.0 status was error (no hash).
A live independent Rawler 0.9.0 release build at exact upstream commit
1da3b50034e37aa57b6d15a16d9567ae15234d50 now decodes the native integer
sensor raster; all little-endian bytes equal LamaRaw and LibRaw, FNV
c7be7fecfd68339f. The same physical raster also matched official FlashRaw
0.7.3. See the pinned consumer probes and full SHA/byte comparison
[evidence](evidence/pro70-independent-native-linux-2027-01-01.tsv).
The original RAWmakase and RawSpeed unsuccessful statuses remain
unchanged. No Rawler performance comparison or blanket version upgrade
is implied; existing consensus requirements are unchanged.
