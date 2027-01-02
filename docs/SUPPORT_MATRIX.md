# Tested camera and format coverage

See the [camera and RAW-mode backlog](CAMERA_BACKLOG.md) for the version-controlled inventory, priorities and per-sample evidence.

LamaRaw's camera database and decoder coverage are separate. Metadata does not imply a proprietary RAW decoder or all shooting modes work.

Generate a fresh tested support matrix from the repository root (PowerShell 5.1 or PowerShell 7+):

```powershell
powershell -File scripts/support_matrix.ps1
```

On Linux/macOS with PowerShell 7 use `pwsh -File scripts/support_matrix.ps1`. The script builds developer tools, generates known DNG pixels and a libtiff reference corpus, runs the release suite and writes `build/support-matrix/support.md` (ignored by Git). Follow [TESTING.md](TESTING.md) for dependencies. Passing synthetic rows are emitted only if tests pass.

The report separates DNG pixel-truth modes, generated cases tested by the separate TIFF decoder, camera metadata counts, default-field presence and per-origin counts (LibRaw, RAWmakase and measured), and third-party public reference counts. Default-field counts exclude aliases and per-mode overrides and do not measure upstream completeness. Tool availability can change the TIFF case set; the report shows exactly those exercised.

## Verify physical-camera modes

Optionally verify downloaded **public** corpus files from [TEST_DATA.md](TEST_DATA.md), kept outside the repository. The command does not download or publish images:

```powershell
powershell -File scripts/support_matrix.ps1 -SamplesRoot "$env:LAMARAW_SAMPLES" -Tier ci -Formats dng
```

Choose `standard` or `full` for broader coverage and the relevant formats when landing a decoder. The matrix retains camera, format and compression/bit-depth information from the public manifest, without printing sample filenames. Before decoding, the script requires the manifest's exact size and SHA-256. Pixel hash and dimensions must match the agreed LibRaw and RAWmakase reference. Disputed or missing references are not passes. Unsupported and unavailable rows remain visible; reference mismatches or execution/decode errors fail the command.

Each verified physical-camera row is evidence for one exact sample and mode, not a compatibility guarantee for every file from that camera. Do not promote features from other branches into main's matrix until their decoder and truth checks land. RawSpeed XML is not imported or needed for this report; see [cameras.md](cameras.md).

The Canon CR2 mosaic subset is exercised through the same support-matrix
command with `-Formats cr2`. Keep full mosaic modes distinct from sRAW/mRAW,
row-aligned restart intervals (synthetic-reference-tested), unsupported mid-row restarts and legacy CRW. [CR2.md](CR2.md) records sixty-four
public reference-verified files, and distinguishes native metadata values
from LibRaw's derived calibration and crop. Do not infer broader compatibility.

Legacy EOS-1D/EOS-1Ds TIFF RAW has a separate, strictly scoped experimental
path with two full-size synthetic ABI and direct LibRaw SOF3 entropy-reference
comparisons. Neither physical TIFF file has been independently retrieved and
decoded; both camera evidence rows remain not_run. See [CR2.md](CR2.md#legacy-eos-1d--eos-1ds-tiff-raw-synthetic-reference-scope-2027-01-01).

The current camera evidence ledger includes six public DNG pixel-exact comparisons with live LibRaw and RawSpeed and separate CLI/typed C ABI performance measurements. See [combined DNG benchmark results](../bench/BASELINE.md#demand-zero-owned-dng-output-and-direct-rectangles-2026-12-31) and the earlier typed-output ABI measurements. All six tested public DNGs are faster than RawSpeed on the specified standalone mapped or Vec path. These optimizations do not expand camera or compression coverage. No complete DNG metadata or mode-parity claim follows.

The Canon CR3 RAW/CRAW subset is now covered by [CR3.md](CR3.md): 103/103 selected public primary mosaics exact, scoped parallel decoding, mapped output and typed C ABI; additional indexed full-resolution tracks and 103 distinct selected burst frames independently exact. See [joint physical evidence](CANON_LEGACY_CLOUD_INTEGRATION.md#joint-selected-canon-burst-and-calibration-closure). Do not infer all possible modes, metadata or platform runtime.

Canon CRW has 26/29 selected exact physical samples, including separate explicit-profile headerless layouts; see [CRW.md](CRW.md) and [coverage ledger](CAMERA_BACKLOG.md). Fujifilm RAF adds one exact native X-T50 lossless X-Trans physical sample, with partial native calibration and crop metadata evidence; see [RAF.md](RAF.md). Sony ARW/SR2 remains synthetic-tested only. Nikon NEF/NRW now has eighteen selected physical native-exact samples and four distinct compressed native-stage proofs ([joint proof](NEF.md#combined-physical-verification)); other modes and metadata gaps remain. Do not infer all camera support.

One native Panasonic DMC-GX85 12-bit V4 RW2 is exact to LibRaw, RAWmakase and
RawSpeed with bad-pixel interpolation explicitly disabled. Default RawSpeed
and rawler hashes differ. See [RW2.md](RW2.md); the manifest disagreement remains
and this sample does not increment the agreed coverage count. No Leica physical
file or other Panasonic layout is proven.

Panasonic V5 (12/14-bit), V6 (12/14-bit) and V7 (14-bit) have five
independent synthetic ABI and direct RawSpeed reference comparisons;
they do not add physical camera coverage. See [RW2.md](RW2.md).

Pentax PEF compression 65535 has legacy and modern canonical Huffman
synthetic ABI and live RawSpeed direct-decoder evidence (eight layouts),
not physical camera verification. See [PEF.md](PEF.md).

Olympus ORF / OM System has a strictly scoped 12-bit adaptive single-strip
prototype, six synthetic ABI and direct RawSpeed entropy comparisons only.
See [ORF.md](ORF.md); no physical model is promoted.

## Final combined Windows regression (2027-01-01)

Exact implementation source 6bfed613944db7d2d3805205ccf3ff4bb08daeb7.
The final source was rechecked on the locally available, SHA-verified
public corpus: 21 CR2 and two CR3 full mosaic files with live LibRaw,
RAWmakase and available RawSpeed/rawler reference checks and exact
byte/typed ABI, plus separately exact borrowed-input typed ABI output.
[CR2 consensus rows](../bench/evidence/final-cr2-regression-windows-2027-01-01.csv);
[CR3 consensus rows](../bench/evidence/final-cr3-regression-windows-2027-01-01.csv).

Ten DNG inputs (six native and four derived) matched Vec, byte, typed and
borrowed output, all seven mapped-eligible inputs, and live LibRaw and
RawSpeed. Native X-T50 RAF matched five candidate paths and four live
references; its recorded crop, native black grid, X-Trans CFA and white
balance were rechecked. Native GX85 RW2 matched five candidate paths,
LibRaw, RAWmakase and RawSpeed preserve-zero, and native metadata recheck;
the existing default-reference disagreement is not resolved or promoted.
[107 separate exact path/reference rows](../bench/evidence/final-public-paths-windows-2027-01-01.csv)
include the 23 additional Canon borrowed-input checks. This regression
does not add physical evidence rows: the ledger remains 100 agreed native
samples plus the explicitly disputed GX85 policy-specific proof. Derived
DNGs do not increase native camera coverage. No raw file or pixel dump is
included. Single-run regression timings are not a speed claim.

Windows release 101/101, 38 required C ABI symbols and all C/C++ consumers,
2,647 full-suite mutations without findings, 62 edge cases, 12 properties,
299 edge mutations. Android arm64 API 28 cross-build and DNG/CR2 consumer
linkage with 43 required ABI exports and 16 KiB ELF alignment. SHA-256
e5a41bef0b3fad773635d827e6bf6c4c2bbe95588c559d85478b626fe6595359.
Android device runtime, iOS, every camera/shooting mode and complete
metadata parity are not established by this evidence.
