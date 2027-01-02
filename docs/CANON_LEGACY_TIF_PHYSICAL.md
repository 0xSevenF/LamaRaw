# Physical Canon EOS-1D / EOS-1Ds TIFF RAW evidence

Both licensed CC0 physical files from the pinned public manifest were acquired
through their documented RawDB URLs and checked for exact byte size and SHA-256.
The existing decoder at source commit
`e8c6f3f5ea05fea9d74b18598150551c449e7958` was built without feature or
decoder changes. Blood 0.0.28, Linux x64, `BLOOD_CPU=generic`, release
C ABI; all 40 required symbols verified. The independent public LibRaw
0.22.3 release (`cf02d66eb5c19d4e46df7aee0582e47a4918509a`) and official
0.23.0-Snapshot202611 (`42f89c165763272a5482a254c446337f8048e0df`) were
built from unmodified source, GCC 14.2.0, `-O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB`,
no external decoder SDKs. Library archive SHA-256 values:
`3b7db6368c1147441a66a45e912c7d68350623a5408be9f86c8762c6aeca88ef`
and `407e529b82fea434efd29534c7c3ab72da1888a84397a0698c68a5ad3c142a5a`.

| Camera/mode | Full native dimensions | Packed u16 LE FNV-1a |
| --- | --- | --- |
| EOS-1D ISO 200 | 2496x1662 | `5e19221f20458a48` |
| EOS-1Ds ISO 100 | 4082x2718 | `940e3226b062aab5` |

For each input, packed byte, typed u16 and borrowed caller-owned C ABI
outputs agreed at every sample; all three engines' output buffers compared
byte-for-byte via `cmp`, with SHA-256 also recorded in the
[physical proof table](../bench/evidence/canon-legacy-tif-physical-linux-2027-01-01.tsv).
Both native geometries and hashes also match all four manifest consensus
references. This advances only those two physical samples, not every
possible shooting mode or all metadata.

### Metadata scope

Both recorded C ABI cases report coded precision 12, GRBG and orientation 1,
rather than treating a reference Buffer16 container label as coded precision.
The C ABI returns coded white 4095 and absent recorded crop, white balance
and optical-black mask. The two LibRaw versions both expose effective
white 3616 and effective black 0, with active rectangle equal to the full
mosaic and flip 0. These effective values are not proof of native recorded
calibration, and are deliberately not substituted for the coded ceiling.
The additive capture EXIF accessor is absent in the tested public base;
capture data was not queried and full metadata parity is not claimed.

### Paired timed reference on actual physical files

Fresh processes pinned to logical CPU 0, one thread;
all file bytes pre-read and context/LibRaw object created before timing.
LamaRaw times `memory_info_v1`, allocating caller-owned output, and
`decode_memory_u16_v1`; LibRaw times `open_buffer` and `unpack`,
including allocation of native output. Full native FNV checked outside
timing and `getrusage(RUSAGE_SELF).ru_maxrss` records process peak KiB.
One unrecorded warmup per engine, then seven sequential trials per engine
rotating order each group (no raw file I/O timed). Shared cloud, not
guaranteed idle; the sample results are observational, not universal speed
guarantees. Both independent LibRaw versions used the same compiler flags
as above; no RawSpeed runtime or performance comparison was performed.

| Camera | LamaRaw median ms / RSS KiB | LibRaw 0.22.3 | LibRaw 0.23 snapshot |
| --- | ---: | ---: | ---: |
| EOS-1D | 37.063 / 15448 | 65.306 / 15708 | 65.335 / 15792 |
| EOS-1Ds | 82.512 / 34456 | 166.723 / 34780 | 162.840 / 34816 |

[All 42 timed rows and separate exact hashes](../bench/evidence/canon-legacy-tif-physical-benchmark-2027-01-01.tsv)
are included for reproducibility. Median time speedups vs fastest live
LibRaw reference in this sample are 1.76x and 1.97x, respectively. Peak
RSS is similar; no large memory reduction is inferred.

### Reproduce

Obtain the two exact public manifest input files locally, validate input hashes
and sizes; do not commit RAW bytes. Build the public library with Blood
0.0.28 generic and the two public LibRaw source checkouts as described above.
For each reference, set `LR` to its root path; compile both oracle programs
separately so each links its own exact archive:

```sh
export BLOOD_CPU=generic
sh scripts/build_lib.sh
cc -std=c11 -O3 -I include bench/canon_legacy_tif_compare.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/tif_lama
cc -std=c11 -O3 -I include bench/canon_legacy_tif_bench.c \
  src/cabi/support/lamaraw_util.c -L build -llamaraw -Wl,-rpath,"$PWD/build" -o build/tif_lama_bench
c++ -O3 -I "$LR" bench/canon_legacy_tif_reference.cpp "$LR/lib/libraw.a" -lz -lm -pthread -o build/tif_lr
c++ -O3 -I "$LR" bench/canon_legacy_tif_bench.cpp "$LR/lib/libraw.a" -lz -lm -pthread -o build/tif_lr_bench
build/tif_lama public.TIF /tmp/lama.u16le
build/tif_lr public.TIF /tmp/ref.u16le
cmp /tmp/lama.u16le /tmp/ref.u16le
sha256sum /tmp/lama.u16le /tmp/ref.u16le
taskset -c 0 build/tif_lama_bench public.TIF
taskset -c 0 build/tif_lr_bench public.TIF
```

These proof-only harnesses read and emit native sensor mosaics; no
demosaicing, photo export, app integration or private metadata is involved.
