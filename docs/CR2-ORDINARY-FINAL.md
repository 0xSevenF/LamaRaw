# Canon ordinary CR2 final agreeing batch (physical proof)

This is scoped to the manifest SHA rows independently tested on Linux x86-64 against the public-base source `e8c6f3f5ea05fea9d74b18598150551c449e7958`, not a claim about a newer owner-local checkout. Actual public fixtures are CC0 1.0, downloaded from the original manifest URLs in a serial paced queue, size and SHA-256 verified before decoding. Neither fixtures nor decoded raster dumps are distributed in this evidence.

## Exact native raster evidence

The [machine-readable table](../bench/evidence/canon-cr2-ordinary-batch-final-e8-linux-2027-01-01.tsv) records each actual fixture's full SHA, manifest line, shape, precision, CFA, all four stored manifest reference FNV values, two live reference decodes, complete native u16 little-endian raster SHA-256, ABI proof and explicit native/effective calibration observations. All eight actual physical files below passed: 56 guarded C ABI paths and 16 CLI paths, each exact. The S100V row is distinct from the ordinary S100 row.

Live reference source: LibRaw 0.22.3 `cf02d66eb5c19d4e46df7aee0582e47a4918509a` and LibRaw 0.23 snapshot `42f89c165763272a5482a254c446337f8048e0df`. Both rebuilt with pinned Git source, `Makefile.dist`, GCC 14.2.0-19, `-DLIBRAW_NOTHREADS -O3 -DUSE_ZLIB`, without OpenMP; restored archive SHA-256 `3b7db6368c1147441a66a45e912c7d68350623a5408be9f86c8762c6aeca88ef` and `5012b3bf43997c333795ee6a32da0f74db72c79f22da80ec5c435ef6f0241b82`. A separately written public API C++ harness opens the in-memory file then unpacks native `raw_image`, serializing every row at the reported native pitch. No crop, correction outside the reference's unpack stage, normalization or demosaic. The four manifest stored hashes are additionally checked; RawSpeed, RAWmakase and Rawler were not rerun live for these agreed rows.

LamaRaw public-base e8 release build: Blood 0.0.28 checksum-pinned official Linux compiler, clang/lld 19.1.7, native CPU, thin LTO, release opt3. Each actual file's complete native decoded raster is compared byte-for-byte to each live unpacked reference with matching shape and FNV, both standard Vec and finite 256 MiB CLI. Seven C ABI modes independently verify exact full raster or exact selected ROI: packed byte, typed path, borrowed memory, full strided typed, finite borrowed, cropped typed and cropped strided byte. Extra output canaries, short buffer rejection without writes, shape query canaries, no Blood traps, full metadata getters, and independently computed rounded optical means (where mask present). Timing here is one-shot diagnostics only; no performance or memory improvement claim.

## Native calibration versus effective reference

Raw TIFF/Canon tags are independently bounds-checked and inspected: SensorInfo shape/crop/optical rectangle, raw CFA tag, slice layout, orientation, SOF3 shape, precision, predictor, point transform, ColorData tag type/count/version, and physical file-word matches for native black, WB and adjacent normal/specular white. The C ABI crop/mask is the file native geometry; the reference effective crop, effective black/white and CFA phase can differ. The exact pixels do not imply exact effective/rendered metadata parity. For type7/5120/version65533 files the listed native black and white balance matches are confirmed; native explicit white is absent, and the ABI precision ceiling is not evidence that native white exists. Optical-mask absent and present are distinct.

### Exact physical cohort

| Sample | Manifest line | Native shape | Bits | Native FNV u16 LE |
|---|---:|---|---:|---|
| PowerShot S100V | 324 | 4160×3124×1 | 12 | `39735bf819c57ffd` |
| PowerShot G9 X | 321 | 5632×3710×1 | 14 | `c91dc1caee963e2a` |
| PowerShot G5 X | 317 | 5632×3710×1 | 14 | `c023524c2998f93d` |
| EOS Rebel T6s | 298 | 6096×4056×1 | 14 | `a1b1490e70c79670` |
| EOS Rebel T6i | 297 | 6096×4056×1 | 14 | `dab66f5ff234e9af` |
| EOS Rebel T7i | 300 | 6288×4056×1 | 14 | `76577d0a911d9c04` |
| PowerShot G1 X Mark III | 310 | 6288×4056×1 | 14 | `7a65598c7df5ef2a` |
| EOS Rebel T7 | 299 | 6096×4051×1 | 14 | `607d94cf6b0b7d9c` |

All eight native black and white balance arrays matched both live open-stage references and independently visible file words. All eight file-native crop/optical mask observations matched; absent optical masks remain absent. Explicit native specular white present in T6s/T6i (`1506/11`), T7i (`1602/15`), G1 X III (`type7/5120/65532`), T7 (`1353/14`) and matches exactly; normal white is a distinct file value. No code change was required for these eight. Three (`type7/5120/65533`: S100V, G9 X, G5 X) had no independently supported explicit native white, so precision-based fallback is recorded separately. Effective reference calibration/crop and complete EXIF/MakerNote parity remain unverified. Accordingly all eight ledger entries are `exact` pixels / `partial` metadata / `not_run` performance until a fair paired benchmark is actually captured.

Only the eight agreeing samples are covered; EOS-1D Mark III has a separately disputed manifest hash and is not included in this cohort. No generic claim of full Canon support.
