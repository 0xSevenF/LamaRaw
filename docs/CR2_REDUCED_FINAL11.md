# Complete physical native evidence for the 31 reduced CR2 manifest inputs

This is the final eleven-file expansion of the existing explicit reduced
CR2 native mode API, following the
[first eight](CR2_REDUCED_EXPANSION.md),
[second eight](CR2_REDUCED_EXPANSION_2.md) and four preceding
[native proof cases](CR2_REDUCED_NATIVE.md). No decoder code was changed
for these eleven. All public CC0 corpus inputs were verified at their
manifest-pinned sizes and SHA-256 values before checking every packed
word against the two independent native-stage references.

Current joint source tested
`426e33fbc8ce325af6e8c3566c70100ecf64640a`, release Linux x86_64
shared library SHA-256
`ae8f81a006ca35f531b8a5b6a228883a9cdbdf4b5cccc4a0e28121a0f7c25f7d`.
The previously rebuilt portable C++ consumer (no source change to the ABI
contract; test-only fixture extraction) has executable SHA-256
`902c045d5ab83d636e40500e2dcb4ec1669a8db9746e2c87f153352eaa8e8bfe`;
its actual dynamic library path was checked with ldd before testing. All
eight synthetic layouts, alias/null/alignment/overflow, 1024 deterministic
mutations and guarded bounded outputs passed the joint-runtime preflight.
Blood 0.0.28, Clang/Lld 19.1.7, BLOOD_CPU=native, BLOOD_THREADS=8.

Each independently inspected raw IFD and lossless JPEG SOF/SOS/C640
provides the measured native geometry. Rawler 0.9.0 direct native
entropy strip (commit `1da3b50034e37aa57b6d15a16d9567ae15234d50`)
and both pinned LibRaw direct NO_INTERPOLATE references (0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a`, 0.23 snapshot
`42f89c165763272a5482a254c446337f8048e0df`) emitted identical
packed u16 LE reference bytes. The joint C ABI matched every word,
independently derived exact shape, finite-memory path, caller guards,
and two distinct concurrent host contexts on each eleven file.
Ordinary Bayer/mosaic query rejected every reduced stream.

| Camera and mode | Full native raster | SOF scan | Packed words | Native FNV | LibRaw active + left/top |
| --- | --- | --- | ---: | --- | --- |
| EOS 5D Mark IV sRAW | 3360x2240 | 3360x2240 | 15052800 | `da0f14c50704bd26` | 3360x2240 (0,0) |
| EOS 6D mRAW | 4104x2736 | 2736x4104 | 16842816 | `63517e39abe72ca5` | 4104x2736 (0,0) |
| EOS-1D Mark IV mRAW | 3672x2448 | 3672x2448 | 13483584 | `7e7f696e4b3cb24a` | 3672x2448 (0,0) |
| EOS 60D mRAW | 3888x2592 | 3888x2592 | 15116544 | `86f3837e03c0430d` | 3888x2592 (0,0) |
| EOS 70D mRAW | 4104x2736 | 2736x4104 | 16842816 | `08a7931fa76a87d5` | 4104x2736 (0,0) |
| EOS-1D X Mark II mRAW | 4104x2736 | 2736x4104 | 16842816 | `94190d148183e918` | 4104x2736 (0,0) |
| EOS 80D sRAW | 3000x2000 | 3000x2000 | 12000000 | `73bada265c4b2f63` | 3000x2000 (0,0) |
| EOS 6D Mark II sRAW | 3120x2082 | 3120x2082 | 12991680 | `fdcdbc0e7dffe657` | 3120x2082 (0,0) |
| EOS 5DS sRAW | 4320x2880 | 4320x2880 | 24883200 | `08bfa2ee5503e662` | 4320x2880 (0,0) |
| EOS 5DS R sRAW | 4320x2880 | 4320x2880 | 24883200 | `8c32a1b048ca32fd` | 4320x2880 (0,0) |
| EOS 5DS R mRAW | 6480x4320 | 3888x7200 | 41990400 | `7dbdf4e2312ce6f6` | 6480x4320 (0,0) |

The 5 sRAW and 6 mRAW layouts are selected from the measured SOF. Both
reduced layouts use 15-bit lossless SOF3, three components, Y sampling 2:1 or
2:2, Cb/Cr 1:1, predictor 1 and point transform 0.
The exact native sample packing is [Y0,Y1,Cb,Cr] for 4:2:2 and
[Y00,Y01,Y10,Y11,Cb,Cr] for 4:2:0, row-major groups. The EOS-1D Mark
IV and EOS 60D mRAW raw IFDs omit recorded width/height (reported zero);
the remaining nine explicitly record dimensions matching independently
derived native shape. The 6D/70D/1D X Mark II mRAW scan is 2736x4104
but full native raster is 4104x2736. The EOS 5DS R mRAW is more than
a transpose: SOF 3888x7200, native 6480x4320, 41,990,400 packed words,
83,980,800 serialized bytes. All eleven independently observed LibRaw
storage and active dimensions equal full native raster with zero margins.
The explicit API's diagnostic compatibility width is zero (not mapped)
for all eleven; no implicit crop or calibration is inferred.

The [machine-readable proof](../bench/evidence/cr2-reduced-combined-final11-linux-2027-01-01.tsv)
records full sample SHA and byte size, exact native FNV and SHA, SOF and
native group geometry, measured raw IFD/strip bounds and C640 slices,
separate recorded/native/reference storage and active dimensions,
and source commit. Reproduce through the existing
[reference probes](../bench/baselines/cr2-native-reference/README.md)
with exact input verified, container probe then reduced_geometry.awk,
direct Rawler native strip and both direct LibRaw reference exports.
Compare every byte, then invoke C++ `test_cr2_reduced file.CR2
reference.u16le native_w native_h SOF_w SOF_h group_h recorded_w
recorded_h 0` against the named joint release library.

**All 31 of the existing Canon CR2 color4_image-disputed manifest inputs
now have actual exact native packed Y/chroma evidence** at their pinned
input SHA. This is specifically the 31 listed physical inputs, not all
possible Canon models, firmware, malformed inputs or reduced encodings.
The standard rendered color4_image disagreements and normal consensus
gate remain unchanged. This is not an RGB output, demosaic, metadata
parity, effective crop, all-camera support or speed claim. No raw photos
or reference pixel dumps are included in Git.
