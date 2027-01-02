# CR3 frame ABI raw-range hardening (2027-01-01)

Source tested: `0d344cd2602e425022bb2032bfad23cfe9cb3b15`, Linux x86-64,
Blood 0.0.28, LLVM 19.1.7, `BLOOD_CPU=generic`, release cdylib.

The two existing public frame ABI names, C argument order and 49 required
exports are unchanged. Raw nullable pointers enter the public exports, and
`frame_borrow.c` checks nonzero length/count, null, natural output alignment,
`PTRDIFF_MAX` and `SIZE_MAX` arithmetic, address wrap and range overlap
before invoking the internal slice roots. Adjacent disjoint ranges remain
accepted; callers remain responsible for actual allocation/access validity.
No decoder or pixel transform change is involved.

Evidence:

- `blood check`, the actual `scripts/build_lib.sh` Linux shared build,
  `scripts/check_abi.sh` (49 required), and `blood test --release --timeout 20`
  with shared generated TIFF/DNG fixtures: **117/117**, no skipped/refused.
- `tests/c/test_cr3_tracks.c`, linked as an ordinary C consumer: synthetic
  invalid pointers/counts/alignment/wrap/alias cases returned invalid argument,
  without a Blood trap or modified canary; valid adjacency in both directions
  exact, finite budget clean limit, existing track/burst and primary tests exact.
- Physical R8 CC0 SHA `4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d`
  all 11 frames with `BLOOD_THREADS=4`, and frames 0, 5, 10 with
  `BLOOD_THREADS=1`, full native output SHA-256 equal to every applicable value
  in `bench/evidence/canon-cr3-r8-burst-native-frames-2027-01-01.tsv`. The table
  records independent LibRaw 0.22.3 and 0.23 snapshot reference outputs from the
  prior physical proof. This recheck is correctness, not a speed benchmark.
- `nm -D --defined-only build/liblamaraw.so` has zero gateway or internal borrow
  names. Both shell and PowerShell filters passed exact LF/CRLF, duplicate and
  missing-header self-tests; applied to separate copies of the actual compiler
  header, outputs byte-identical and differ from the original solely by the
  two private declarations. Original SHA-256
  `5b401453d5948403280a0dfc8adac095cbe15ebb94aaca6d575c173424b533e0`, filtered
  SHA-256 `e48e5ed5277c134b472482b3223051a5482aa86d3f569386b9c1d77d1ecd94a3`.
- Filtering connected to Unix/Windows build, unified CI and release,
  Android, iOS static build/link probe, ARM64 QEMU and all-target generated
  header paths. Shell syntax, PowerShell AST, workflow YAML, privacy and diff
  checks passed. Stable supported public header is `include/lamaraw.h`.
- Cross-target Blood IR-only attempts were rejected because the parameterized
  exported function is not a no-argument program entry; package-level IR
  likewise requires one entry. No Windows, macOS, Android or iOS linker or
  runtime visibility is claimed from this Linux proof. Those target CI builds
  are required to establish their own evidence. No comparative speed or memory
  improvement is claimed.

Combined-root source `f5be0c10ce04205ec95d17f68c01a7cdec240280`
repeated both generated-header filter self-tests, Blood check, 117/117
release tests, full C/C++ ABI 49 exports, 160/160 mixed contexts and
synthetic pointer/alias/canary/adjacency/limit tests. The built Linux
shared library dynamically exports neither gateway nor internal borrow
names, and neither internal declaration remains in the generated header.
All 11 actual R8 frames at four workers and frames 0, 5 and 10 at one
worker were rechecked with exact full native SHA-256 against both prior
pinned reference outputs; see [combined pointer-hardening physical
recheck](../bench/evidence/canon-cr3-r8-frame-pointer-combined-linux-2027-01-01.tsv).
Actual finite 256 MiB returns Limit untouched and 512 MiB remains exact
for three frames. These are Linux observations, not proof of Apple,
Windows or Android toolchain visibility/link behavior. Separate malformed
container selection guard and calibration work remain in progress.
