# Canon CR2 mosaic decoder (limited scope)

The decoder in `src/decoder/formats/cr2.blood` ports LamaRaw's earlier
LGPL-2.1-or-later CR2 implementation, retaining the LibRaw, RawSpeed and
RAWmakase notices. It recognizes little-endian CR2, lossless JPEG SOF3 with
predictor 1 and mosaic sampling (2 or 4 interleaved components), with no
point transform. Row-aligned restart intervals are synthetically verified
as a separate subset below. A separate [native reduced RAW contract](CANON_NATIVE_STAGE_EVIDENCE.md)
proves all 31 selected sRAW/mRAW packed native stages; it deliberately does
not perform RGB conversion or equate that stage with rendered references.
No claim covers every Canon body or full LibRaw metadata parity.

## Architecture

- Validate bounded IFD traversal, strip ranges, JPEG headers and checked
  dimensions/slice geometry before allocating pixels; the dispatcher, probe,
  memory, path and region/strided C API use the same mosaic implementation.
- Equal-width slices are transposed in place by block cycles; only two
  slice-row scratch buffers and one byte per block are needed. Packed caller
  u16 output is the stream-order decode buffer, eliminating the second
  full-frame allocation for this subset.
- Unequal-width slices use temporary stream-order storage followed by packed
  placement. The current byte-oriented C ABI uses its established endian-safe
  u16 staging buffer; eliminating it without breaking unaligned input/output
  contracts is a follow-up. Region copies go directly into the caller's stride.
- Speculative Huffman work is released in bounded batches, rather than
  retaining the whole frame's speculative values. A finite memory budget
  takes the bounded serial entropy path and checks conservative input,
  frame and scratch allocations before decoding.

## Reference scope

The initial two separately downloaded CC0 files in the SHA-256-pinned public corpus
were decoded, with exact agreed pixel FNV-1a (u16 LE) in the Windows CLI
and actual C ABI consumer:

| Camera / mode | Dimensions | SHA-256 input | Agreed raw FNV-1a |
| --- | --- | --- | --- |
| EOS 5DS full mosaic RAW | 8896x5920 | `3fdb8b7ada3b4a69ed5756fa814bee9bd51c1c22b40e70252a46890e2855df07` | `3e2e5ff44f538920` |
| EOS-1D X Mark II full mosaic RAW | 5568x3708 | `2e372710d546c9b8903a343696af4e7fd245794571f64258ab607a89dfa6aa97` | `f3cb78658c90f41f` |

Use the manifest for exact source URLs and SHA-256 verification; no RAW
file or pixel dump belongs in Git. The raw hashes agree with LibRaw 0.22.3
and pinned RawSpeed develop-f04002f on these inputs.

## Sensor metadata semantics

ColorData v8 lengths/subversions 1560/12 and 1592/13 are explicitly checked. The expanded, separately verified layouts are listed below.
Observed native RGGB coefficients, black levels and specular white are
file values, not invented camera defaults. SensorInfo crop is in full
sensor coordinates; LibRaw's effective visible area and post-unpack
maximum differ on these two files.

| Public sample | Native RGGB black | Native specular white | Native WB RGGB | Native crop (left,top,w,h) | LibRaw effective maximum / visible crop |
| --- | --- | --- | --- | --- | --- |
| EOS 5DS | 2048/2048/2047/2047 | 15181 | 2068/1024/1024/2265 | 196,100,8688,5792 | 15510 / 160,64,8736,5856 |
| EOS-1D X II | 2048/2048/2048/2048 | 14888 | 1900/1024/1024/1594 | 84,50,5472,3648 | 15438 / 72,38,5496,3670 |

The ColorData offsets are from LibRaw 0.22.3's Canon maker-note parser
(LGPL-2.1, copyright LibRaw LLC). The local consumer verifies these
native fields; version layouts not recognized remain absent. Matrix
lookup remains the existing provenance-tagged camera database, not a
new claim of reference calibration parity. Canon-specific effective
black and white policies, alternative crop semantics, older ColorData
layouts, preview and conversion modes require further testing.

## Reproduction

Run `scripts/test_all.ps1` on Windows or `scripts/test_all.sh` on Unix.
The C consumer tests generated CR2 fixture bytes independently, including
unequal, equal and unsliced layouts, metadata, truncated inputs,
region/stride, narrow memory limits and bounded serial output. A standalone C++ consumer decodes both synthetic layouts concurrently via separate contexts (16 exact decodes). A dedicated
mutation smoke uses only the generated CR2 fixture. Tests for small
permutation geometry exercise independent indexing.

For a reference file stored outside the repository, use the public
corpus manifest to verify SHA-256 first, then the C consumer:

```text
build/test_cr2 <public-file> --reference <width> <height> <expected-fnv1a>
```

On Windows the executable is `build/test_cr2.exe`. Report precise
reference agreement, unsupported cases and untested platforms. See
[Engineering standards](ENGINEERING_STANDARDS.md); a successful raw
hash does not establish all metadata or camera-mode compatibility.

Performance and memory evidence for the selected one-wave implementation is in [BASELINE.md](../bench/BASELINE.md#cr2-mosaic-integration-public-reference-subset-2026-12-31).


## Expanded physical-camera evidence (2026-12-31)

The nine additional CR2 inputs below are CC0 RawDB files identified by the
manifest. All were size/SHA-256 checked, then decoded via the Windows x64
release CLI and actual C ABI path/memory consumer with matching dimensions and
agreed u16 LE FNV-1a. The two original files were retested too (11/11 total).
The CR2 header at byte 12 selects the primary raw IFD ([LibOpenRaw format notes](https://libopenraw.freedesktop.org/formats/cr2/)); this corrected two
observed failures: EOS 20D previously selected a preview and rejected its DHT;
the EOS 5D Mark IV Dual Pixel sample previously selected the secondary raw
plane (wrong hash 01cd172c138c0a11). The new result matches the agreed primary
mosaic hash; the additional Dual Pixel plane itself is not exposed or verified.

| Camera / mode | Dimensions | SHA-256 | Agreed FNV-1a |
| --- | --- | --- | --- |
| EOS 2000D | 6096x4051 | 84015493df96c877c0387071a627d6940187d75695b0598694901ac0ff83876a | e687d928d4e7821e |
| EOS 20D | 3596x2360 | db78660d48589130d99e0bc621424851eb0f84df052634fb5bc89c7a02fe7033 | 20bfcfd03ec37915 |
| EOS 40D | 3944x2622 | 775c806358fedddec7622113a5e399a3330bd5a65e35e37ae1108d8bf58067be | d5467de0da70ff47 |
| EOS 5D Mark II | 5792x3804 | 81c5ee6da45c4e22584c5344807ac32e2c9ba82ad274486ba64745ef8dd4f69c | eaa7bd3df70be4c4 |
| EOS 5D Mark III | 5920x3950 | ec069b178b9383d80c72f8cdc1b79bd54ca451e7c20793b109d8ad73bef6bdf6 | 21cca83cb3ed0815 |
| EOS 5D Mark IV, primary mosaic of Dual Pixel RAW | 6880x4544 | 85bfec149261ffbae90797e45caae5e204e1e61ac62b92783925b5ee0f267d76 | f62ee9b96976b2cf |
| EOS 7D | 5360x3516 | b303a596a7d8888b56a265d3b9ec78ae4f3fa3dd68c20c8276a50250393fdb39 | 9f4e80435526b44a |
| PowerShot G7 X | 5632x3710 | e4b0a64df6f43252ab96b4789f698ca334e86586ab151d1e9f5616b80172abcd | e47b2d8a25669a60 |
| PowerShot G9 | 4104x3048 | ad27a4d751984cd709380e3be274a4a5243d36ca89c5fc711736ba8a9f5c932f | ee20d24464ec8952 |

ColorData layouts are restricted to the observed type, length and first
word. The older layout offset reference is the pinned LibRaw 0.22.3
Canon parser (LGPL-2.1, Copyright LibRaw LLC); native word values and
SensorInfo bounds were independently read directly from the TIFF maker-note
bytes and asserted through the C ABI. CFA tag 3 is GBRG; previous mapping
said GRBG and disagreed with the reference for the 2000D, 5D Mark II and
7D. The swapped tag 4 mapping follows the CR2CFAPattern tag definition
([ExifTool Exif.pm](https://github.com/exiftool/exiftool/blob/master/lib/Image/ExifTool/Exif.pm)); only tags 1 and 3 have physical-file evidence here.

| Camera | ColorData TIFF type/count/first word | CFA | Native RGGB black | ABI white | Native WB RGGB | Sensor crop (x/y/w/h) |
| --- | --- | --- | --- | --- | --- | --- |
| EOS 2000D | 3/1353/14 | GBRG | 2047/2048/2047/2047 | 15092 | 2356/1024/1024/1917 | 88/47/6000/4000 |
| EOS 20D | 3/582/1164 | RGGB | 128/128/128/127 | 4095* | 1774/1144/1144/2487 | 84/19/3504/2336 |
| EOS 40D | 3/692/3 | RGGB | 1023/1023/1023/1023 | 16383* | 1921/1171/1171/2241 | 40/23/3888/2592 |
| EOS 5D Mark II | 3/1250/6 | GBRG | 1023/1023/1023/1023 | 15312 | 2485/1024/1024/1589 | 168/56/5616/3744 |
| EOS 5D Mark III | 3/1312/10 | RGGB | 2047/2047/2047/2048 | 15321 | 1689/1024/1024/2217 | 140/96/5760/3840 |
| EOS 5D Mark IV | 3/1592/13 | RGGB | 511/512/511/512 | 14008 | 2013/1024/1024/1524 | 148/54/6720/4480 |
| EOS 7D | 3/1337/7 | GBRG | 2047/2047/2048/2048 | 12279 | 2427/1024/1024/1339 | 168/56/5184/3456 |
| PowerShot G7 X | 7/5120/65533 | RGGB | 512/512/512/512 | 4095* | 1853/878/878/1506 | 132/40/5472/3648 |

* Coded precision fallback, not measured or file-recorded white. G9 pixel
truth passed; its maker-note WB and calibration were initially unavailable (see the subsequent legacy correction below).
The 5DS and 1D X II rows above remain unchanged. The native levels are
not necessarily LibRaw effective post-unpack calibration values. This is
partial metadata coverage, not parity for lens, EXIF, previews or every
shooting mode.

The synthetic C suite now asserts primary-vs-secondary IFD selection,
invalid pointer rejection, both CFA tag orientations, all seven new
ColorData record layouts and wrong subversions. For a public sample,
the C consumer optionally asserts native metadata independently of the
pixel test:

```text
build/test_cr2 <file> --reference <width> <height> <fnv> <CFA> <b0/b1/b2/b3> <white> <w0/w1/w2/w3> <x/y/w/h>
```

With only width, height and hash, the consumer still verifies path/memory
and strided pixel output; unsupported optional WB is not falsely marked as
metadata parity. See [CAMERA_BACKLOG.md](CAMERA_BACKLOG.md) for the per-sample
proof ledger and remaining known Canon modes.

## Legacy EOS and PowerShot metadata expansion (2026-12-31)

Ten more CC0 physical CR2 mosaic samples were size/SHA-256 checked. The release CLI and real C ABI path/memory decoder matched the same dimensions and u16 LE FNV-1a as actual LibRaw 0.22.3 and RawSpeed develop-f04002f executions for all 21 samples, including the previous eleven. Maker-note WB, native channel black, native specular white (or explicitly coded-precision fallback), CFA and sensor crop were checked separately against independent LibRaw API metadata and bounded direct file-tag inspection.

| Camera | Size | SHA-256 | Raw FNV-1a |
| --- | --- | --- | --- |
| EOS 30D | 3596x2360 | fb216f8df8d7abca4eb9d9f8dc594c1d2b69d0a6369fb8b4107743343c37144f | 5f49abf53c512fc9 |
| EOS 350D | 3516x2328 | 99e7cecc704429ba18c80f9a7b2db9e0463912b80716ef54a2e0e72950d41dba | cf338c0930902f65 |
| EOS 450D | 4312x2876 | e975f71429b939701dd618a7bac4709c1409f4bb6aa1c3607ceeaa86031c1c4a | 47adc3fe76a6bd06 |
| EOS 50D | 4832x3228 | ce460cf2b6762c8c22ebeb00e9e1edccd728edcb7c4e82c78f3bce61d21fa88d | d4c161bac2f1a492 |
| EOS 600D | 5344x3516 | 1b0892df5ba5fa418e945f0519d490aeecaaf7e74860a08b5dc47e3e9976a288 | e96286a6f187091e |
| EOS 7D Mark II | 5568x3708 | b9f71c56adb6e2861e6653efb312fb5cc88ba4aa17fa809c6a18b8db044360c3 | 45446618a1694540 |
| EOS 800D | 6288x4056 | b87a0d727fa61b7da012e3ea738be6c05a24561656cba9265f5e1e6463f6478e | 27f8aba3298f7d90 |
| PowerShot G11 | 3744x2784 | 50ef4d6712c7add1c65ef4c48c74ac5017f24ff1789f1d8a8d5d9accd3aab0fa | 785b5b63ad8eb78a |
| PowerShot G7 X Mark II | 5632x3710 | b81acebf5ac49b0389c354942d128d9423fdd59ff92217554f232f94e3e87ef5 | 9d719788df4e38d8 |
| PowerShot G9 X Mark II | 5632x3710 | f91f1a3b6fa66b2e15fd26c1bd78e1eb19dfa7e6a3886aff36e7ab96fd1c319c | fe91af24c438f82a |

| Camera | ColorData type/count/version | CFA | Native RGGB black | ABI white | Native RGGB WB | Recorded crop x/y/w/h |
| --- | --- | --- | --- | --- | --- | --- |
| EOS 30D | 3/796/1 | RGGB | 128/128/128/128 | 4095* | 2009/1024/1024/1783 | 84/19/3504/2336 |
| EOS 350D | 3/582/1164 | RGGB | 256/257/256/257 | 4095* | 2250/1020/1018/1494 | 52/19/3456/2304 |
| EOS 450D | 3/1227/5 | RGGB | 1024/1023/1025/1025 | 15319 | 2114/1024/1024/1515 | 32/23/4272/2848 |
| EOS 50D | 3/1250/6 | GBRG | 1023/1023/1024/1024 | 14512 | 2005/1024/1024/1577 | 72/56/4752/3168 |
| EOS 600D | 3/1273/10 | GBRG | 2047/2047/2048/2048 | 15094 | 2123/1024/1024/1708 | 152/56/5184/3456 |
| EOS 7D Mark II | 3/1506/11 | RGGB | 2047/2047/2047/2047 | 12277 | 2158/1024/1024/1606 | 84/50/5472/3648 |
| EOS 800D | 3/1602/15 | RGGB | 511/511/511/511 | 11892 | 1993/1024/1024/1567 | 276/48/6000/4000 |
| PowerShot G11 | 7/5120/65533 | RGGB | 128/128/128/128 | 4095* | 1536/872/872/1838 | 24/28/3648/2736 |
| PowerShot G7 X Mark II | 7/5120/65532 | RGGB | 2048/2048/2048/2048 | 12631 | 2181/1024/1024/1716 | 132/40/5472/3648 |
| PowerShot G9 X Mark II | 7/5120/65532 | RGGB | 2048/2048/2048/2048 | 12631 | 2198/1024/1024/1754 | 132/40/5472/3648 |

* white is the coded-precision fallback, not a recorded saturation word.

### PowerShot G9: older WB and measured optical black

The public G9 input (SHA-256 ad27a4d751984cd709380e3be274a4a5243d36ca89c5fc711736ba8a9f5c932f; FNV ee20d24464ec8952) records ShotInfo type 3/count 34 and WB mode index 15 (Custom1). Maker-note 0x0029 is a type 1/count 2048 byte table with an 8-byte header and 32-byte preset rows. The pinned LibRaw 0.22.3 Canon parser and WB mapping in src/tables/wblists.cpp identify row 8 and GRBG word order. The decoded RGGB words 1747/848/848/1676 match the actual LibRaw API. Other recognized preset entries are bounded; unsupported/malformed tags stay absent. This does not infer values from a different camera's table.

LibRaw open reports no native channel-black or specular-white words for this G9. LibRaw unpack derives effective black 128 and white 4095. SensorInfo records the optical-black rectangle 38/24/4/3000 (left/top/width/height); an independent sum over LibRaw's exact raw mosaic yields means 127.9263/127.8317/127.9227/127.9290 at TL/TR/BL/BR. LamaRaw's opt-in packed-frame measurement returns 128/128/128/128; no second decode or full-frame allocation. The G11 has a right-side recorded optical-black rectangle 3732/28/4/2736; independent means 127.9415/128.1265/127.9251/128.1246 round to the same four 128s. Both are asserted through the actual C ABI; recorded black levels remain separate from measured means. The G9's recorded crop is 64/24/4000/3000, CFA RGGB, and coded white 4095; native black remains absent rather than fabricated.

Synthetic tests assert G9 preset selection, incorrect model, unsupported WB mode, truncated table and wrong marker; six added ColorData layouts plus wrong subversions; recorded mask bounds, overlap rejection, absent/short buffers, exact integer means, untouched padding and raw pixel bytes. Public consumers optionally append expected mask and means (x/y/w/h and TL/TR/BL/BR) to the existing reference metadata argument list. This is partial metadata verification on every one of the 21 exact files, not full metadata or coverage of all Canon camera modes.


## Full-corpus verification follow-up (2027-01-01)

The reusable Windows PowerShell 7 harness
`bench/run_camera_truth.ps1` verifies manifest SHA-256/byte length, full raw
geometry, samples-per-pixel and FNV against the agreed manifest and live
LibRaw, RAWmakase, RawSpeed and rawler wherever the manifest records support.
It checks both byte and typed C ABI outputs when supplied those consumer
binaries. It never promotes disputed or missing inputs to exact evidence.
The local CSV is ignored; the ledger remains an explicit proof record.

On the previously verified 21 CR2 physical samples, the new harness obtained
21/21 exact candidate outputs and both ABI variants. Every expected live
reference agreed (Rawler was not expected on some older files). The pinned
Canon CR2 inventory contains 125 physical samples. The remaining 104 were
not available locally on this run because the public RawDB object storage
download connection was reset or timed out. No additional camera/mode is
marked verified on the basis of that run. The agreed full-RAW backlog and
disputed full/reduced-RAW modes remain separate; no sRAW/mRAW parity claim.

### Additional full-RAW Linux proof (2027-01-01)

The local Windows download failed, so the public RawDB files were recovered
in an isolated Linux x64 environment (no application sources or private
photos). The exact public main `961071185c23bb6a1ce70f1f9671a1f6bcc57b0c`,
Blood 0.0.28 generic release, was built and used to verify 40 additional
SHA-pinned full-mosaic samples. Their dimensions, sample counts and FNV matched
the agreed manifest, live LibRaw 0.22.3 raw_image, and a Linux C ABI consumer
that independently hashes byte and typed output. The LibRaw reference was
built from official tag 0.22.3 with GCC, not a timing comparison; no new
metadata or performance claim follows. See the per-sample evidence ledger
for tested commit, platform and exact hash.

- EOS 1000D (3948x2622): `7de9a9006ae5ccb6`
- EOS 100D (5280x3528): `5b7499baa4e1b9de`
- EOS 1100D (4352x2874): `fcd2debbd036fdd6`
- EOS 1200D (5344x3516): `88727ef1e62d896c`
- EOS 1300D (5344x3516): `8b983dae1fa108bd`
- EOS 200D (6288x4056): `f4e0171aededbfce`
- EOS 4000D (5344x3516): `4f629ac537ce9b8e`
- EOS 400D (3948x2622): `3b423e9ae59f3558`
- EOS 500D (4832x3204): `bb880e017f8b8f36`
- EOS 550D (5344x3516): `7f6706f84d7756bd`
- EOS 5D (4476x2954): `f0b62f3e39717785`
- EOS 5DS R (8896x5920): `2681acc872496b6a`
- EOS 60D (5344x3516): `6b471bd48f4e3aca`
- EOS 650D (5280x3528): `7d260b544db74f2b`
- EOS 6D Mark II (6384x4224): `c9f608ad6cf86969`
- EOS 6D (5568x3708): `7222b50ed6f36098`
- EOS 700D (5280x3528): `e00a02c4d603b9a1`
- EOS 70D (5568x3708): `1dba52ca716c8594`
- EOS 750D (6096x4056): `a8d287ba7428bfd6`
- EOS 760D (6096x4056): `c9d1a2a0455577c8`
- EOS 77D (6288x4056): `3bf3dffdd20266e8`
- EOS 80D (6288x4056): `19eb06df8feca05f`
- EOS Digital Rebel XSi (4312x2876): `96bd51269f17da26`
- EOS Digital Rebel XT (3516x2328): `5f55c21f1b9469ad`
- EOS Digital Rebel XTi (3948x2622): `bbbfeb5e9ce6d167`
- EOS Kiss Digital N (3516x2328): `1cc014a64e5df2a6`
- EOS Kiss X3 (4832x3204): `aabc409bee8988e3`
- EOS Kiss X4 (5344x3516): `9addca866647e9d9`
- EOS Kiss X80 (5344x3516): `7d128887a0bc8544`
- EOS Kiss X9 (6288x4056): `3a83f9601d45854d`
- EOS M (5280x3528): `845dbcda107b1161`
- EOS M10 (5280x3528): `312a47092c94f887`
- EOS M100 (6288x4056): `4bde865a2037f121`
- EOS M2 (5280x3528): `2ed7e8c439d77f15`
- EOS M3 (6096x4056): `958d834a3e39fc1c`
- EOS M5 (6288x4056): `39af0b9f4570e9f5`
- EOS M6 (6288x4056): `f4c836b3205769f3`
- EOS REBEL T7i (6288x4056): `55b78ba5eea0c86b`
- EOS Rebel SL1 (5280x3528): `bcea0c6b0df24b7d`
- EOS Rebel SL2 (6288x4056): `d3db5f1cb383c319`

### Three more public full-mosaic CR2 proofs (1 Jan 2027)

After the public corpus resumed, three additional CC0 SHA-pinned files were tested on Linux x64 using exact public main 961071185c23bb6a1ce70f1f9671a1f6bcc57b0c (Blood 0.0.28 generic release), live LibRaw 0.22.3 and both actual C ABI byte and typed paths. Dimensions, cpp=1 and complete u16 FNV agree with the consensus manifest. Metadata and performance were not measured. The full-mosaic CR2 evidence count is 64.

| Camera | Geometry | FNV |
| --- | --- | --- |
| EOS-1D Mark II N | 3596x2360 | bfbfbebad32cefdf |
| PowerShot G12 | 3744x2784 | d5e2266bd0665db0 |
| PowerShot S95 | 3744x2784 | 85a73f8907207856 |

## Row-aligned SOF3 restart intervals (synthetic evidence only)

The strict predictor-1, unit-sampling, zero-point-transform subset accepts
nonzero restart intervals that are whole JPEG rows. The SOS must be one
interleaved scan in frame-component order with explicitly defined,
non-oversubscribed DC Huffman tables. Each boundary must contain at most
seven one-padding bits and exactly the next RST0..RST7 marker; only FF fill
bytes at the boundary are allowed. The final scan must end in EOI. No
zero-padded entropy or marker searching is allowed by this path. Mid-row,
non-unit and other predictor/point-transform restart variants remain
unsupported, including reduced Canon RAW.

Both CR2 and DNG share the strict entropy path, writing directly into the
destination rectangle with just two four-component predictor arrays
(no row or tile scratch). CR2 retains its established slice placement:
unequal widths still need a stream-order staging frame. Full-frame
single-strip restarted DNG is also eligible for demand-zero mapped
output without a duplicate pixel buffer.

Three independently encoded CR2 fixtures cover 2/4 components, two
distinct DC tables, 1/2-row intervals, RST wrap, stuffed FF, equal, unequal
and unsliced geometry. Exact expected pixels match both C ABI output
forms under finite and unlimited memory; the separate C CR2 consumer
checks metadata, crop/stride and finite-memory decoding. The same JPEG
streams in DNG are independently reassembled from the CR2 expected
slice-order arrays and also match both ABI outputs, Vec and mapped CLI.
Direct pinned RawSpeed f04002f5e698dd81e994959dfb88806e345901b3
LJpegDecoder (bench/restart_synthetic_reference.cpp) matches every
stream-order u16 sample:

| Geometry | Components / rows | CR2 FNV-1a | DNG / RawSpeed FNV-1a |
| --- | --- | --- | --- |
| 64x20 equal | 2 / 1 | a4c4e7d93311e795 | b313d6e92793f67d |
| 64x20 unequal | 2 / 2 | abd611b41be41f3c | 23ed9142af60ec6c |
| 60x20 unsliced | 4 / 1 | efaf5347aa4f8633 | efaf5347aa4f8633 |

Wrong/replaced/missing markers, bad one-padding bit, missing EOI,
mid-row interval and short declared strip are rejected; legal FF marker
fill is accepted. 1,800 deterministic mutated entropy inputs preserve
canaries and return without traps. A Blood unit test covers one through
four components at 16 bits, long and category-16 codes, signed magnitudes,
cropped/strided curve output and real EOI truncation. No new physical
camera evidence row, performance or full-format parity is claimed here.

Regression on exact source aca440064a41a57d8738437ad1010322533986b0:
100/100 Windows release Blood tests, 36 ABI exports, all C/C++ consumers,
2,669 full-suite fuzz cases without findings, 62 edge cases, 12
serial/parallel properties and 298 edge mutations. Android API 28 arm64
cross-build passed 41 exports, 16 KiB ELF alignment and DNG/CR2 consumer
linkage; SHA-256 f3ce966533c8d4a3313713887c339fd3dc979de8c14e20b7a99527e13e0cb872.
No Android device execution claimed.

The current normal large nonrestart parallel path keeps one reusable ~2 MiB
entropy window, preserving bit offset/table phase across windows and
falling back to the established full-input route if speculative alignment
cannot be proved. Finite serial budgets retain their prior path. See
[paired CR2 and dense DNG evidence](../bench/BASELINE.md#bounded-cr2-and-compact-dense-lj92-lookup-2027-01-01)
for both exact physical comparisons and process memory tradeoffs.

## Legacy EOS-1D / EOS-1Ds TIFF RAW (synthetic reference scope, 2027-01-01)

These early cameras do not use the CR2 signature. Their classic TIFF is a
thumbnail container: the Canon MakerNote's absolute `RawDataOffset` (0x0081)
locates a single unsliced lossless-JPEG SOF3 frame. The implemented experimental
subset requires a classic TIFF in either byte order, exact Canon EOS-1D or
EOS-1Ds make/model (including the recorded `EOS-1DS` spelling), a unique
scalar LONG RawDataOffset, strictly bounded directory and JPEG header, two
unit-sampled components, predictor 1, coded precision 12, no point transform
or restart, and raw geometry 2496x1662 or 4082x2718 respectively. JPEG frame
width is raw width; each JPEG line represents two successive raster rows.
This layout and GRBG phase are described by LibRaw 0.22.3
(`src/metadata/canon.cpp`, tag 0x0081; `lossless_jpeg_load_raw`) and
[RAWmakase's published format notes](https://github.com/pch/rawmakase/blob/main/docs/raw-decoding.md).
The TIFF thumbnail geometry is not the raw geometry. DNG takes dispatch
precedence; a rendered TIFF with the same model but no private RAW offset is
not claimed. Other Canon TIFF variants, including Kodak-built bodies, are
outside scope.

The strict entropy path writes interleaved samples directly into the final
packed raster, within a conservative 16 MiB scratch budget plus the owned
output only (a borrowed C ABI context also accounts for the input and
caller-owned output as documented). It verifies actual prefix/residual bits,
range, the final one-padding bits and EOI. No second full-frame copy is
needed for packed borrowed u16 output. File orientation and the documented
CFA are exposed; unverified native crop, WB and optical black remain absent.
White falls back to coded precision (4095), not the camera's derived saturation
or full calibration. The existing CR2-family `Format.Cr2` identifier is reused
for the ABI's legacy JPEG mosaic path; probe's human-readable name is Canon
TIFF RAW. Mapped output is not implemented.

### Independent proof and reproduction

Implementation source `092213453bd9e301a80e9de72304f7e985b0459b`, Linux x64,
Blood 0.0.28, Clang 19.1.7. CLI built with `BLOOD_CPU=native`, `--release
--opt 3 --lto thin`. Independently generated TIFF envelopes and predictor-1
entropy contain entirely synthetic samples. Both full-size fixtures passed
all sample comparisons against the independent generator and direct
LibRaw 0.22.3 `lossless_jpeg_load_raw` oracle:

| Fixture | Order | Raw dimensions | Samples | FNV-1a |
| --- | --- | --- | ---: | --- |
| EOS-1D synthetic | BE | 2496x1662 | 4,148,352 | `c50149c477bc80a3` |
| EOS-1Ds synthetic | LE | 4082x2718 | 11,094,876 | `64179ee0f3211e54` |

See the [synthetic evidence TSV](../bench/evidence/canon-legacy-tif-linux-2027-01-01.tsv).
The independent LibRaw harness explicitly invokes its existing lossless JPEG
loader directly on the generated scan and checks every output sample. Whole
synthetic TIFF opening through LibRaw's camera identification returned
unsupported (-2), so this is not a LibRaw container-parity test and is not
physical-camera evidence. Both SHA-pinned physical EOS TIFF rows remain
`not_run`: the original public CC0 catalog was unavailable (HTTP 503) in this
run, and no alternate exact licensed bytes were acquired. Do not increment
Canon camera coverage for either synthetic success.

```sh
# Includes the two synthetic legacy TIFF generators and C ABI tests;
# works after building the shared library.
scripts/test_c.sh
scripts/check_abi.sh build/liblamaraw.so
# Optional independent direct reference; use separately built pinned LibRaw 0.22.3.
clang++ -std=c++17 -O2 -I "$LIBRAW_ROOT" \
  bench/baselines/libraw/canon_tif_synthetic.cpp "$LIBRAW_ROOT/lib/libraw.a" \
  -lz -pthread -o build/canon_tif_synthetic_ref
build/canon_tif_synthetic_ref build/canon-1d-synth.tif 2496 1662
build/canon_tif_synthetic_ref build/canon-1ds-synth.tif 4082 2718
build/lamaraw bench --runs 1 build/canon-1d-synth.tif
build/lamaraw bench --runs 1 build/canon-1ds-synth.tif
```

Both generated fixtures passed byte/u16 file output, borrowed typed output,
shape, orientation, CFA, unavailable metadata semantics, crop/stride,
finite budget and insufficient-budget rejection, and canaries. Negative
controls included missing RAW offset, wrong model, pointer outside image or
into the thumbnail, invalid precision/width/table selector, truncated entropy
and bad/missing EOI. The two ABI tests exercised 256 deterministic header and
container mutations with no trap or canary violation. The full Linux C/C++
consumer suite passed (40 required exports), including the existing restarted
CR2/DNG regression (1,800 deterministic mutations) and new TIFF tests. Both
legacy synthetic fixtures replayed through the public fuzzer; seeded general
and CR2 runs recorded 12,817 and 11,344 cases respectively, zero findings.
All ten locally available SHA-pinned physical CR2/CR3 samples also matched
manifest dimensions and hashes ([regression TSV](../bench/evidence/canon-legacy-tif-regression-linux-2027-01-01.tsv)).
`blood check` passed and 100/101 release workspace tests passed; the sole
regular-TIFF corpus test failed because libtiff development headers were
missing (`tiffio.h`), preventing corpus generation. No full test-suite pass
is claimed. Windows/macOS/Android CI and physical native metadata parity
remain unverified. No speed or peak-memory comparison is claimed.

### Combined Windows and Android regression evidence

The integrated decoder commit `7fc8363dfd2e5b263f66fea4efb14135f18e6f7f`
passed Windows x64 Blood 0.0.28 `scripts/test_all.ps1 -FuzzSeconds 5`:
101/101 release unit tests, 40 required C ABI exports, all C/C++ consumers,
both full-size legacy TIFF fixtures with 256 total deterministic mutations,
and 1,199 short fuzz cases without findings. All 29 available SHA-pinned
Canon physical files (21 CR2 and 8 CR3) matched dimensions and pixel hashes
on the integrated CLI ([Windows proof](../bench/evidence/canon-legacy-tif-regression-windows-2027-01-01.csv)).
The six CR3 native calibration proofs also reproduced byte-for-byte.

The same integrated decoder cross-built Android API 28/AArch64 under NDK
r28c with 45 required ABI/runtime exports, verified 16 KiB ELF load
alignment, and linked the legacy TIFF generator/consumer as well as DNG,
CR2 and indexed CR3 consumers. Library SHA-256
`3ef40ee13038cc34faf066c6855df3e67c605ead45698dd02c0401e0a2a9cdb0`.
Android device execution and integrated macOS CI remain unverified. The
two physical legacy TIFF test rows remain not_run. A normal-format
performance control is recorded in [BASELINE.md](../bench/BASELINE.md#legacy-canon-tiff-normal-path-control-2027-01-01).
