# Second group of eight physical CR2 reduced-mode native proofs

This is an extension of [the first expansion](CR2_REDUCED_EXPANSION.md),
not a new decoder implementation. Eight additional public CC0 corpus
inputs were retrieved at their manifest-pinned sizes and SHA-256 values.
Verified on the rebuilt combined runtime source
`d9fd44cba279a64be294392ef3bb6a1ec564149b`, release Linux x86_64 library
SHA-256 `74e494cafb4a55c685163325397eddc1dd2933e7005ec43d7202a733200cc967`.
The portable C++ test executable, rebuilt after test-only shared fixture
extraction, has SHA-256
`902c045d5ab83d636e40500e2dcb4ec1669a8db9746e2c87f153352eaa8e8bfe`.
Blood 0.0.28 (#de7e0ab5), Debian Clang/Lld 19.1.7, BLOOD_CPU=native,
BLOOD_THREADS=8.

Every full packed array matched direct Rawler 0.9.0 native entropy strip
(commit `1da3b50034e37aa57b6d15a16d9567ae15234d50`), and both pinned
LibRaw direct NO_INTERPOLATE references (0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a`, 0.23 snapshot
`42f89c165763272a5482a254c446337f8048e0df`). The combined caller-owned
native C ABI checked every word, exact independently derived shape,
finite-memory path, untouched caller guards and concurrent two independent
contexts. The ordinary mosaic query rejected every reduced input. No
full-width compatibility override was needed for these eight.

| Camera and mode | Native raster | SOF scan | Packed words | Native FNV-1a | LibRaw active + left/top |
| --- | --- | --- | ---: | --- | --- |
| EOS 7D sRAW | 2592x1728 | 2592x1728 | 8957952 | `2ebc347eb7de0241` | 2592x1728 (0,0) |
| EOS 5D Mark II sRAW | 2808x1872 | 2808x1872 | 10513152 | `32060ae7397a3b4b` | 2808x1872 (0,0) |
| EOS 6D sRAW | 2736x1824 | 2736x1824 | 9980928 | `dca6df82de988293` | 2736x1824 (0,0) |
| EOS 60D sRAW | 2592x1728 | 2592x1728 | 8957952 | `ebb543c2e2c88d9d` | 2592x1728 (0,0) |
| EOS 70D sRAW | 2736x1824 | 2736x1824 | 9980928 | `08ddfe1b2ee53dbf` | 2736x1824 (0,0) |
| EOS-1D X Mark II sRAW | 2736x1824 | 2736x1824 | 9980928 | `4423e1f1ff17a0b8` | 2736x1824 (0,0) |
| EOS 5D Mark III mRAW | 3960x2640 | 3960x2640 | 15681600 | `1fcaf3943a67b2a0` | 3960x2640 (0,0) |
| EOS 7D mRAW | 3888x2592 | 3888x2592 | 15116544 | `d655aa4249a5b1b8` | 3888x2592 (0,0) |

The six sRAW files use 15-bit lossless SOF3, three components, Y sampling
2:1; the two mRAW files use Y sampling 2:2. Both use Cb/Cr 1:1, predictor
1 and point transform 0. Packed native groups are
`[Y0,Y1,Cb,Cr]` (4:2:2) or `[Y00,Y01,Y10,Y11,Cb,Cr]` (4:2:0), in
row-major order, serialized u16 LE only for the reference dumps.

The EOS 6D, 70D and 1D X Mark II sRAW raw IFDs explicitly record their
full raster dimensions. The other five omit recorded dimensions; native
shape is independently derived from the measured SOF group count and
C640 slice widths. For example, the 5D Mark II sRAW has three 720px
slices plus a 648px final slice, while the 7D mRAW uses nine 432px
slices. All eight independent LibRaw storage and reference active
dimensions happen to equal the full native raster with zero active
margins. The API's diagnostic compatibility-width field is zero for all
eight, meaning not established in the explicit compatibility map,
not a crop or calibration value.

The [same-stage evidence TSV](../bench/evidence/cr2-reduced-combined-expansion2-linux-2027-01-01.tsv)
records exact input SHA-256 and size, geometry, bounded raw IFD and strip
offsets, C640 counts and slice widths, packed word count and bytes,
native serialized FNV-1a and SHA-256, test commit, reference storage
and active margins separately. Use the documented
[reference probes](../bench/baselines/cr2-native-reference/README.md)
and the exact geometry from that row to reproduce native output. Run
`test_cr2_reduced file.CR2 reference.u16le native_w native_h SOF_w SOF_h
group_h recorded_w recorded_h 0` from the rebuilt C++ test consumer.
No raw photos or reference pixel data belong in Git.

Together with the prior twelve, **twenty** actual native reduced cases
have direct same-stage exact evidence. The separate rendered color4_image
disagreements in the existing 31-file manifest are untouched: eleven
remaining physical reduced rows still need same-stage native validation.
No RGB conversion, effective crop, demosaicing, camera metadata parity,
performance, platform-runtime or all-camera support claim is implied.
