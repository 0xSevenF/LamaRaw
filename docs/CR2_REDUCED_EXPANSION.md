# Eight additional physical native CR2 reduced-mode proofs

Independent same-stage native validation on rebuilt combined source
d9fd44cba279a64be294392ef3bb6a1ec564149b (durable historical cloud
staging; runtime source equivalent to previously tested c41343f).
After restoring public source and official toolchains in a clean
cloud workspace, rebuilt release shared library SHA-256
74e494cafb4a55c685163325397eddc1dd2933e7005ec43d7202a733200cc967.
Its portable C++ test_cr2_reduced executable SHA-256
ee897b86e71da37f76aefd3e2dc959aa31ccbec61a5e7b115554e02eaa740dc6.
Blood 0.0.28 (#de7e0ab5), signed Debian Clang/Lld19.1.7-3+b1,
Linux x86_64, BLOOD_CPU=native, BLOOD_THREADS=8. Required ABI
symbol check47, eight synthetic layouts and 1024 deterministic
mutations, alias/null/alignment/overflow, guards, adjacent disjoint
borrow and separate-context checks passed at rebuilt snapshot.

Eight additional public CC0 corpus files were verified by exact
recorded input size/SHA before use. Each physical raw IFD and
lossless JPEG SOF/SOS was inspected independently; the exact
C640 vertical slice geometry determines the native raster
from the source MCU sequence. No additional decoder code was
required for these eight. Independent public Rawler0.9.0
commit 1da3b50034e37aa57b6d15a16d9567ae15234d50 (Cargo.lock
SHA 4d989e3d2d708a1acf62850d5cc6d03363499829a52817c0eac4e109b6d67249,
official Rust1.98 release locked build) directly decoded the
selected native entropy strip before RGB conversion, and both
pinned LibRaw releases 0.22.3 cf02d66eb5c19d4e46df7aee0582e47a4918509a
and 0.23 snapshot 42f89c165763272a5482a254c446337f8048e0df
direct NO_INTERPOLATE agreed with all full packed native arrays.
The rebuilt combined C++ versioned reduced ABI then matched
every word, independently derived exact shape/group counts,
finite memory context, caller guards and two distinct
concurrent host contexts for each of the eight files. Ordinary
mosaic queries rejected these reduced streams.

| Camera and mode | Full native raster | SOF scan | Pixel slice widths | Packed native FNV |
| --- | --- | --- | --- | --- |
| EOS 40D sRAW 4:2:2 | 1944x1296 | 1944x1296 | 488,488,488,480 | de5617df65e4553a |
| EOS 50D sRAW 4:2:2 | 2376x1584 | 2376x1584 | 720,720,720,216 | d4ebe1a01a7ab0ca |
| EOS-1D Mark IV sRAW 4:2:2 | 2448x1632 | 2448x1632 | 408 x6 | 316e4c1db66aef68 |
| EOS 5D Mark III sRAW 4:2:2 | 2880x1920 | 2880x1920 | 720 x4 | a5880e53cb584d84 |
| EOS 5D Mark IV mRAW 4:2:0 | 5040x3360 | 2520x6720 | 630 x8 | 9c1142c04dafe805 |
| EOS 6D Mark II mRAW 4:2:0 | 4680x3132 | 3888x3770 | 936 x5 | ae64f6d6d360a193 |
| EOS 80D mRAW 4:2:0 | 4536x3024 | 4032x3402 | 504 x9 | 299a10c729c9d894 |
| EOS 5DS mRAW 4:2:0 | 6480x4320 | 3888x7200 | 720 x9 | 5f8062e83702feb0 |

All are 15-bit lossless SOF3, three components, Y sampling
2:1/2:2 for the respective mode, Cb/Cr 1:1, predictor1 and
point transform0. Native packing is [Y0,Y1,Cb,Cr] for 4:2:2,
[Y00,Y01,Y10,Y11,Cb,Cr] for 4:2:0, row-major groups, u16
little-endian for reference dumps. The 50D sRAW's short final
216px slice is much smaller than others. The 5D IV, 6D II,
80D and 5DS mRAW frames prove scan geometry need not be a
simple transpose of the full native raster. In particular
the 5DS yields 41,990,400 packed words (83,980,800 bytes).

The first four raw IFDs have no recorded width/height. Their
native output geometry is established independently by the
SOF scan group count and C640 widths, not inferred active
crop. The last four explicitly record their output raster
dimensions; these agree with the slice group placement.
The combined diagnostic LibRaw-normalized reference width
word reports zero (not established by the current explicit
compatibility map) for all eight. Do not infer calibration
or apply a crop. The independent LibRaw native storage
dimensions match full native output in all eight. However,
LibRaw reports effective active geometry 4680x3120 with
left0/top12 on the 6D II and 4500x3000 with left36/top18 on
the 80D; this is a reference observation, not camera-recorded
crop, and the full native 4680x3132 and 4536x3024 output
remains unchanged. Other six report full effective geometry
and zero margins. No diagnostic forced-width override was
needed for these eight.

The [machine-readable proof](../bench/evidence/cr2-reduced-combined-expansion-linux-2027-01-01.tsv)
records every input and full native SHA, raw strip bounds,
C640, full native/scan/recorded/reference storage and effective
active dimensions separately and combined test source.
Together with four preceding actual native reduced cases,
this establishes twelve physical cases at the native packed
stage. The rendered 31-mode color4_image disagreement manifest
and its exact-consensus gate are untouched. No RGB/demosaicing,
all Canon-mode, new platform or performance claim is made.

Reproduce through the existing
[independent native reference probes](../bench/baselines/cr2-native-reference/README.md).
After verifying input SHA and size, run container_probe then
the optional reduced_geometry.awk parser on its output. The
parser accepts the measured 15-bit native scan and explicit
C640 slice geometry, emitting raw IFD offset, strip offset
and length, SOF width/height, vertical group height, native
width/height, recorded width/height or zero, packed word
count, C640 repeat/first/last, input size and pixel slice
widths. Supply those exact values to the Rawler native strip
probe and the corresponding 422/420 direct LibRaw probe,
compare full arrays and SHA. Build combined source and invoke
test_cr2_reduced with the verified native input, direct
reference word file, native_w/h, SOF_w/h, group_height,
recorded_w/h, diagnostic_reference_w=0. No raw/reference
pixel files are included in Git.
