# IXY 220F and PowerShot G7 X headerless explicit profile evidence

These two CC0 manifest records were previously blank for geometry and
successful LibRaw/RAWmakase references. Their extension is CRW but both
actual inputs are headerless, not native HEAPCCDR CIFF. The physical
files have been SHA-256/size verified. Both live pinned LibRaw 0.22.3
(cf02d66eb5c19d4e46df7aee0582e47a4918509a) and 0.23.0-Snapshot202611
(42f89c165763272a5482a254c446337f8048e0df) return open error -2
(unsupported file format or not RAW file) on each sample.

The recorded geometry is absent from the files. The explicit caller
geometry for the diagnostic comparison follows published reference
profiles, not automatic model detection. Official
[rawler 0.8.0 naked decoder](https://docs.rs/crate/rawler/0.8.0/source/src/decoders/nkd.rs)
and its [IXY 220F](https://docs.rs/crate/rawler/0.8.0/source/data/cameras/canon/ixy220f.toml)
and [G7 X](https://docs.rs/crate/rawler/0.8.0/source/data/cameras/canon/g7x_crw.toml)
size/shape profiles supply the tested explicit reference geometry;
[RawSpeed's pinned CHDK profile source](https://github.com/darktable-org/rawspeed/blob/f04002f5e698dd81e994959dfb88806e345901b3/data/cameras.xml#L18968-L18987)
and [NakedDecoder](https://github.com/darktable-org/rawspeed/blob/f04002f5e698dd81e994959dfb88806e345901b3/src/librawspeed/decoders/NakedDecoder.cpp#L76-L111)
independently confirm IXY's size and geometry. No camera calibration is
imported from these sources, no size-based identification is added,
and no crop, CFA, black, white, orientation or WB is treated as recorded
native metadata.

| Catalog label | Caller raw raster | Bits | Input size | FNV-1a |
|---|---|---:|---:|---|
| IXY 220F | 4784x3516 | 12 | 25,230,816 | 37ec21cf58ea80c7 |
| PowerShot G7 X | 5632x3710 | 12 | 31,342,080 | f311a73610caacce |

The independent C generic bitstream oracle
`bench/chdk_blank_word_oracle.c` consumes 12-bit codes MSB-first over
little-endian 16-bit words. It agrees with the manifest hashes above
and all four actual explicit CHDK12 C ABI paths (parallel, forced
serial, exact finite budget and strided); every native u16 LE byte
matches. IXY 220F has two successful manifest engines, RawSpeed and
rawler; G7 X has rawler only. This is not a live RawSpeed/rawler rerun
and **neither row is promoted into the current LibRaw-required
exact-agreement ledger**. The proof is explicit profile coverage only,
not native CIFF support, automatic camera identity, or metadata parity.
The ordinary C ABI probe, open and metadata shape also remain
unsupported for both real samples (no inferred dimensions, no trap),
confirmed with `tests/c/test_headerless_absence.c`.

The actual explicit decoder source is
`7430eedcbd4d8bcceea399a10c14d2683c41e098` (the separate CHDK12 worktree),
Linux shared library SHA-256
`6006161eedd5e0fade4424c93d9ae86d75813c155bc63303639048e515089de3`,
Blood 0.0.28, Clang 19.1.7. The evidence records all four FNVs, exact
native output SHA, total byte comparison, and LibRaw negative results.
[Physical comparison TSV](../bench/evidence/chdk12-blank-reference-linux-2027-01-01.tsv).
No comparative timing or platform-wide claim is made.

## Reproduction

Given authorized, SHA-verified input and the explicit 12-bit CHDK ABI
in the corresponding source branch, run:

```sh
cc -std=c11 -O2 bench/chdk_blank_word_oracle.c -o build/chdk_blank_oracle
cc -std=c11 -O2 -I include tests/c/test_headerless_absence.c -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/test_headerless_absence
build/chdk_blank_oracle "$IXY220F" 4784 3516 build/ixy.oracle.u16le
build/test_headerless_absence "$IXY220F"
BLOOD_THREADS=8 build/test_chdk_physical "$IXY220F" 4784 3516 12 parallel 37ec21cf58ea80c7 1 build/ixy.candidate.u16le
cmp build/ixy.oracle.u16le build/ixy.candidate.u16le
```

Repeat for serial, finite, strided, then the G7 X dimensions/hash.
