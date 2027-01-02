# Actual encoding-3 QP and signed-plane stage diagnostic

This supplements the [physical all-frame native proof](CANON_CR3_BURST_TABLE_AUDIT.md)
with a deliberately instrumented **diagnostic**, not a production codec
or performance measurement. Frozen LamaRaw native code commit
`79ed427ba46d416105e355f78fc2e29484233937` and public LibRaw snapshot
`42f89c165763272a5482a254c446337f8048e0df` were copied separately, then
small proof-only observers added with the patches below. The unmodified
production and independent reference binaries were left unchanged. Both
instrumented copies were run in separate single-worker processes on the
same exact SHA-pinned public licensed R8 burst input for each of its 11
frames. Every resulting final native output also matches the unmodified
independent reference output SHA-256 from the physical proof.

The QP observer writes actual signed i32 QP values (+4, before QStep
level conversion), 387×1030, in little-endian row order. The coefficient
observer captures each post-wavelet signed i32 coefficient **before**
16-bit intermediate narrowing or cross-plane reconstruction. Each plane
is 3094×2060. The reference emits ascending rows while the pipelined
candidate may emit the even row before the preceding odd row; a sequential
emission hash is not a same-stage raster comparison. Instead each observer
writes the row at its canonical plane and row offset in a temporary local
file. Native stage files from the two observers are compared with `cmp`.
The ordinary final output is separately verified by full native SHA.
All temporary intermediate/output buffers are deleted after each frame;
only aggregate min/max/count and canonical SHA-256 values are retained.

Results: **11/11 complete QP map buffers** and **44/44 complete signed
coefficient plane buffers** compare byte-for-byte, and all 11 final native
mosaics remain exact. No raw image or intermediate buffer is committed.
The actual QP bounds are 18..25 in each frame. Across all 11 frames, signed
coefficients per plane span:

| Plane | Coefficients per frame | Minimum | Maximum | Actual values outside i16 |
| --- | ---: | ---: | ---: | ---: |
| P0 | 6,373,640 | -7359 | 7711 | 0 |
| P1 | 6,373,640 | -4526 | 735 | 0 |
| P2 | 6,373,640 | -2086 | 14180 | 0 |
| P3 | 6,373,640 | -4253 | 7532 | 0 |

There are zero observed out-of-i16 coefficients across all 280,440,160
actual samples. The explicit low-16-bit representation is defined and
extrema-tested as the reference intermediate representation, **not an
observed physical wrap**. An earlier incorrect unsigned quantization base
made the initial draft exceed i16; that was a rejected intermediate
implementation, not a feature of this physical input. The canonical
coefficient comparison isolates the quantization/entropy/wavelet result
from the final CFA reconstruction, which also compares exactly.

## Reproduction (temporary proof-only copies)

- Apply [the LamaRaw observer patch](../bench/probes/cr3-encoding3-lama-stage-only.patch)
  with `git apply --unidiff-zero` to a temporary checkout of the exact tested code, build generic release
  cdylib and `bench/canon_cr3_frame_compare.c`. The observer is intentionally
  single-process/single-worker, uses temporary file paths supplied by the
  test, and is not included in production source. It has static diagnostic
  counters and must not be used concurrently.
- Apply [the LibRaw observer patch](../bench/probes/cr3-encoding3-libraw-stage-only.patch)
  with `git apply --unidiff-zero` to a separate temporary checkout of the exact public snapshot (normalize
  that diagnostic source to LF if the checkout uses CRLF). Recompile only
  `src/decoders/crx.cpp` with the same `-O3 -DLIBRAW_NOTHREADS -DUSE_ZLIB`
  flags and update the separate diagnostic archive; link
  `bench/canon_cr3_index_reference.cpp` against it. Do not replace the
  untouched live oracle library used for the standard physical proof.
- Verify original input SHA and size against the licensed manifest. Run
  each binary once per index 0..10 in its own process with distinct
  `CRX_QP_PATH` and `CRX_STAGE_PATH` temporary output paths and
  `BLOOD_THREADS=1`. Both binaries also write their native output to a
  separate temporary file. Compare each corresponding raw buffer exactly,
  compute canonical SHA-256 for the complete QP table and each contiguous
  signed coefficient plane, verify final native SHA against the unmodified
  reference evidence, then delete all temporary payloads. Stage coefficient
  files are signed i32 little-endian in plane-major, row-major order.

[55 canonical intermediate stage observations](../bench/evidence/canon-cr3-r8-encoding3-intermediate-stage-proof-2027-01-01.tsv).
