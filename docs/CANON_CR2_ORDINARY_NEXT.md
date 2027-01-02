# Canon ordinary CR2 additional physical proof

The next eight previously unverified, agreeing, single-component ordinary
CR2 manifest samples were planned with exact SHA-256, size and CC0 1.0
license. All eight physical files were fetched, SHA-verified, decoded and independently compared. A cloud reset erased the prior disposable corpus,
so references and candidate were rebuilt and the actual new physical files
were independently SHA-verified before testing.

Tested public source `e8c6f3f5ea05fea9d74b18598150551c449e7958`, Linux
x86-64, Blood 0.0.28 `BLOOD_CPU=native --release --opt 3 --lto thin`,
Clang/Lld 19.1.7. Live LibRaw sources were freshly rebuilt from exact public
commits `cf02d66eb5c19d4e46df7aee0582e47a4918509a` (0.22.3) and
`42f89c165763272a5482a254c446337f8048e0df` (0.23 snapshot), `make -f
Makefile.dist -j4 lib/libraw.a`, GCC 14.2.0-19, `-DLIBRAW_NOTHREADS -O3
-DUSE_ZLIB`, without OpenMP. The restored static archives had SHA-256
`3b7db6368c1147441a66a45e912c7d68350623a5408be9f86c8762c6aeca88ef` and
`5012b3bf43997c333795ee6a32da0f74db72c79f22da80ec5c435ef6f0241b82` respectively.
No older binary measurements were reused. Restored synthetic TIFF/DNG
corpus release suite passed 101/101, ABI check found 40 symbols, and the
reconstructed independent CR2 shape/guard harness was first verified on
an independently generated synthetic fixture.

| Camera | raw W×H×cpp | bits | raw FNV-1a |
|---|---|---:|---|
| EOS Rebel T100 | 5344×3516×1 | 14 | `d9f5124c84277de3` |
| EOS Rebel T1i | 4832×3204×1 | 14 | `74e653f0acd1e3e8` |
| PowerShot G3 X | 5632×3710×1 | 14 | `8a1e46e03d781879` |
| EOS Rebel T5 | 5344×3516×1 | 14 | `bd119ab9f3226e55` |
| EOS Rebel T6 | 5344×3516×1 | 14 | `b226e4aa8bf0aea4` |
| EOS Rebel T4i | 5280×3528×1 | 14 | `f3e24be670499fac` |
| EOS Rebel T2i | 5344×3516×1 | 14 | `6d23609e06ade589` |
| EOS-1D Mark IV | 5120×3318×1 | 14 | `da978f13a35b978f` |

All eight full u16 LE rasters matched both live LibRaw versions, manifest hashes,
CLI Vec and finite output, packed-byte, typed-path, borrowed, full-strided,
finite borrowed, cropped-strided typed and cropped-strided byte C ABI
outputs; shape query, output canaries, short buffer and zero runtime traps
checked. The independent physical tags and source-specific metadata are in
[`canon-cr2-ordinary-batch-next-e8-linux-2027-01-01.tsv`](../bench/evidence/canon-cr2-ordinary-batch-next-e8-linux-2027-01-01.tsv).
Source RAWs and output dumps remain outside Git. Only native raster and
selected native/effective metadata are proven, not full reference metadata
or all shooting modes. Single-pass correctness runs are not used as speed evidence.

The existing native T100 ColorData type 3/count1353/subversion14 reports
exact recorded black 2045/2046/2046/2046, WB2175/1024/1024/1427, specular
white12279, crop152/56/5184/3456. LibRaw effective max16383 and effective
crop142/52/5202/3464 are distinct from native fields.

Historical e8 T1i (ColorData type3/count1251/subversion7) has a specific
native calibration gap despite exact raster. Independent file-word matches
and both live MakerNote outputs establish WB at word63
(2180/1024/1024/1389), black words715–718 (1023/1023/1024/1024), normal white
word719 (14000), and specular word720 (14512). e8 returns absent WB/black and
its coded-white fallback16383; native crop72/31/4752/3168 is already exact.
LibRaw effective maximum13433, crop62/26/4770/3178, and effective black
estimate are separate semantics. This is a demonstrated old-public-source
gap, not a statement about later local code.

G3 X existing type7/count5120/subversion65533 native black2048×4,
WB1838/875/875/1531 and crop132/40/5472/3648 exact. No recorded specular
white; the ABI coded fallback16383 is not native data. LibRaw effective
black2047 and crop96/18/5536/3692 differ from recorded fields; no optical mask.

Rebel T5 also exposes a proven native calibration gap on historical e8:
ColorData type3/count1275/subversion10, independently observed WB word63
2060/1024/1024/1531, black words479–482 2046/2046/2049/2049, normal white
word483 14582, specular word484 15094. e8 returns absent black/WB and coded
white fallback 16383; native crop152/56/5184/3456 is already exact. Effective
LibRaw max14274/crop142/52/5202/3464 are distinct from native fields.

Rebel T6 existing 1353/14 native fields exact: black2045/2045/2046/2046,
WB1990/1024/1024/1736, normal and specular white both recorded16383, native
crop152/56/5184/3456. This native recorded white equals the coded maximum
coincidentally; the direct physical word pair proves it is present rather
than an inferred fallback. LibRaw effective max14274/crop142/52/5202/3464;
no optical mask.

Rebel T4i existing 1312/10 native black2047/2047/2047/2048,
WB2028/1024/1024/1657, normal11765/specular12277, crop84/64/5184/3456 exact.
LibRaw effective maximum13645 and crop72/52/5208/3476 are separate.

Rebel T2i reveals the third specific historical e8 calibration gap:
ColorData type3/count1338/subversion7, independently observed WB word63
1886/1024/1024/2162, black words715–718 2046/2046/2050/2050, normal white
word719 14582, specular word720 15094. e8 returns absent WB/black and coded
white fallback16383 despite exact pixels; native crop152/56/5184/3456 exact.
LibRaw effective maximum15831/crop142/52/5202/3464 distinct from native.

EOS-1D Mark IV existing 1337/7 native black2048/2048/2047/2047,
WB2180/1024/1024/1667, normal14520/specular15032, crop152/50/4896/3264 exact;
effective LibRaw maximum15280/crop142/46/4916/3272. No optical mask in any
of the eight: all observed SensorInfo optical bounds are all-zero and the
ABI appropriately abstains. The five recognized layouts' native values
are independent observations; three exact count/version additions are
handled separately. Do not copy effective values in place of recorded
normal/specular white or native black/WB.

All eight real containers have four agreeing recorded manifest reference
hashes. The two LibRaw versions above are fresh live full-byte comparisons;
RawSpeed, RAWmakase and rawler are recorded manifest reference evidence,
not additional live runs. The selected file's SOF3 precision, predictor 1,
point transform 0, component count, slice words and SensorInfo dimensions
were independently read from the exact source file. Each ordinary image
matched raw width, height, cpp=1 and source bits, and 56 C ABI output paths
were exercised, with shape query and independent output guards. Native
calibration coverage remains partial overall; no claim of matrix/ICC,
full EXIF, all camera modes or a later local build. Paired timing evidence below is separately captured, not inferred from the single-pass correctness runs.

## Paired performance and calibration regression controls

Three sequential rotating/alternating rounds of seven warm runs per mode,
with the same verified public input, release toolchain and exact output FNV
after every run. Compare e8 and independently proven metadata-corrected
candidate `8a2369ea31149b19c36ca946816bdc57df0847cd` to pinned LibRaw 0.22.3
without OpenMP. LibRaw time is `unpack()` including its output allocation
after open_buffer, excluding input read and hashing. LamaRaw ordinary CLI
time includes parse/decode/owned allocation; mapping/read/hash are outside
the timer. Finite ordinary mode uses 256 MiB budget and serial decode.
Whole-process peak RSS was separately measured using `wait4`. All 120
process summaries are recorded in
[`canon-cr2-ordinary-next-paired-linux-2027-01-01.tsv`](../bench/evidence/canon-cr2-ordinary-next-paired-linux-2027-01-01.tsv).
No competing decoder benchmarks or builds were scheduled during this
capture; ongoing paced corpus network transfers and shared cloud scheduling
are not a stable-machine performance gate.

Ordinary CR2 entries, median of three seven-run medians:

| Camera | base Vec ms | calibrated Vec ms | base finite ms | calibrated finite ms | LibRaw ms | calibrated Vec factor |
|---|---:|---:|---:|---:|---:|---:|
| T100 | 68.90 | 66.03 | 153.53 | 144.84 | 318.821 | 4.83× |
| T1i | 45.49 | 52.97 | 136.27 | 134.09 | 299.749 | 5.66× |
| G3 X | 50.33 | 49.71 | 151.45 | 144.18 | 340.303 | 6.85× |
| T5 | 78.43 | 91.96 | 146.39 | 147.05 | 370.004 | 4.02× |
| T6 | 59.96 | 58.95 | 149.79 | 168.32 | 302.460 | 5.13× |
| T4i | 56.83 | 69.05 | 154.21 | 144.30 | 344.343 | 4.99× |
| T2i | 65.52 | 56.95 | 152.26 | 152.27 | 361.699 | 6.35× |
| 1D Mark IV | 64.61 | 65.93 | 136.80 | 139.84 | 317.234 | 4.81× |

Max observed peak RSS in KiB across three processes:

| Camera | base Vec | calibrated Vec | base finite | calibrated finite | LibRaw |
|---|---:|---:|---:|---:|---:|
| T100 | 102544 | 102136 | 115492 | 115476 | 62648 |
| T1i | 89976 | 89560 | 102524 | 102448 | 56536 |
| G3 X | 73152 | 72808 | 84824 | 84808 | 67176 |
| T5 | 102352 | 104056 | 117320 | 117368 | 63360 |
| T6 | 101384 | 102060 | 115580 | 115552 | 63632 |
| T4i | 66916 | 68548 | 78768 | 78752 | 63748 |
| T2i | 102012 | 101552 | 117032 | 116936 | 64124 |
| 1D Mark IV | 94904 | 94656 | 109204 | 109184 | 60760 |

Calibrated Vec was faster than the pinned single-thread reference on all
eight identical native raw outputs in this setting; whole-process RSS was
usually higher. This is not a universal speed or memory claim, nor a new
live RawSpeed comparison. The strict ≤1% ordinary-decode regression gate
is **not certified** by this noisy cloud capture: changed T1i Vec +16.44%,
finite −1.60%; changed T5 Vec +17.25%, finite +0.45%; changed T2i Vec
−13.08%, finite +0.01%. Unaffected T4i Vec +21.50% and T6 finite +12.37%
illustrate substantial drift, and several unaffected paths go in the other
direction. Source changes are only explicit type/length/subversion
recognition and existing metadata word reads; the raw decode kernel is
unchanged. No causality or no-regression assertion follows. Re-run paired
controls on a stable target before certification; do not overwrite existing
benchmark baseline claims based on these results.
