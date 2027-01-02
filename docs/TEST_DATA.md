# Test data

LamaRaw test images are downloaded from the public collections listed below.
**LamaRaw never stores photos or other test-image downloads in Git.** The repository
contains only the manifest, tier definitions, scripts and documentation. Keep downloaded
images outside the repository. Only use public samples approved for redistribution.

## Sources and credits

| Files | Source | License |
|---|---|---|
| 1,375 camera RAW files | [RawDB](https://rawdb.dnglab.org), provided by the [dnglab](https://github.com/dnglab/dnglab) project and its contributing photographers | CC0 1.0; RawDB sets under other licenses are not included |
| 6 Canon CR3 files | [WeTransfer format_parser CR3 fixtures](https://github.com/WeTransfer/format_parser/tree/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3) | CC0 1.0 |
| 61 TIFF images | [libtiff](https://libtiff.gitlab.io/libtiff/) pics-3.8.0 collection, hosted by OSGeo | libtiff license; the collection's README states that the images have no copyright |
| 37 TIFF images | libtiff test images, pinned to a libtiff commit | libtiff license |
| 91 generated TIFF variants | Rebuilt with libtiff's `tiffcp` from libtiff pics | libtiff license |
| 4 JPEG images | [libjpeg-turbo](https://libjpeg-turbo.org/) test images | libjpeg-turbo and Independent JPEG Group licenses |
| 4 JPEG images | [Independent JPEG Group](https://www.ijg.org/) libjpeg 9f test images | IJG license |
| 25 generated JPEG variants | Derived from libtiff pics; two are optional and currently have no reproducible recipe | libtiff license |
| 32 large JPEG images | [Wikimedia Commons](https://commons.wikimedia.org/) contributors | 27 CC0, 5 public domain |

We thank RawDB/dnglab, WeTransfer and their contributors, the libtiff project, the Independent
JPEG Group, the libjpeg-turbo project and Wikimedia Commons contributors for
making these images available. See [licenses](../corpus/LICENSES.md). The RAW
corpus covers 767 camera models. These third-party images remain under their
own licenses; LamaRaw's LGPL-2.1-or-later license does not change those terms.

## Fetching

Set `LAMARAW_SAMPLES` to a directory outside the repository.

Linux and macOS (Bash, curl, tar, awk and either `sha256sum` or `shasum`):

```bash
export LAMARAW_SAMPLES="$HOME/lamaraw-samples"
corpus/fetch.sh --tier ci -j 4
```

Windows PowerShell (Windows PowerShell 5.1 or PowerShell 7, with the `curl.exe`
and `tar.exe` included in Windows 10 and later):

```powershell
$env:LAMARAW_SAMPLES = Join-Path $HOME 'lamaraw-samples'
.\corpus\fetch.ps1 -Tier ci -Jobs 4
```

An explicit destination overrides `LAMARAW_SAMPLES`:

```bash
corpus/fetch.sh --tier standard --format arw,nef -j 8 ../lamaraw-samples
corpus/fetch.sh --tier full --make Sony
corpus/fetch.sh --tier ci --dry-run
```

```powershell
.\corpus\fetch.ps1 -Tier standard -Format arw,nef -Make Sony,Nikon -Jobs 8 -Output ..\lamaraw-samples
```

Filters are case-insensitive and accept comma-separated values. When both format
and make are given, a file must match both. Selecting generated files also
downloads the source images needed to rebuild them, even if those sources have
a different format or make. The default tier is `standard`.

Both scripts:
- keep interrupted downloads as `.part` files and resume them on the next run;
- skip existing files whose size and SHA-256 already match;
- retry transient errors and replace corrupt files only after verifying a replacement;
- exit with a nonzero status if any required file cannot be obtained or verified.

Sending many parallel requests can trigger rate limits. The default is four
parallel downloads; reduce the number with `-j` / `-Jobs` if a server limits requests.

## Tiers

| Tier | Files | Size | Contents |
|---|---:|---|---|
| `ci` | 255 | 296.1 MB (296,103,454 bytes) | Small representative set for GitHub Actions and quick checks. |
| `standard` | 339 | 3.82 GB (3,820,415,931 bytes) | Includes `ci`, at least one file per format and make, and additional hard cases. |
| `full` | 1,636 | 47.86 GB (47,861,168,750 bytes) | Every file in the manifest. |

The tiers are cumulative: `full` includes `standard`, which includes `ci`.
Each `corpus/tiers/<tier>.txt` lists its files, and the manifest's `tier` column
names the smallest tier containing each file.

`ci` covers the main combinations of compression and bit depth across the major
camera manufacturers, plus the reproducible TIFF and JPEG test suites. A few
formats and modes have no individual file small enough for this tier, such as
Sony ARQ pixel-shift files and Hasselblad medium-format files; these are in
`standard` and `full`.

`standard` is intended for regular local testing and includes BigTIFF,
multi-page and malformed TIFF files, pixel-shift and multi-frame RAW files,
floating-point DNG files and a large Wikimedia JPEG. Use `full` for the final
release test across all camera models.

### GitHub Actions

Cache the `ci` directory outside the checkout, using a cache key based on the
manifest and tier file. Only public corpus files may be uploaded to a cache.

```yaml
- name: Set sample directory
  run: echo "LAMARAW_SAMPLES=$RUNNER_TEMP/lamaraw-samples" >> "$GITHUB_ENV"
  shell: bash

- uses: actions/cache@v4
  with:
    path: ${{ runner.temp }}/lamaraw-samples
    key: lamaraw-ci-corpus-v1-${{ hashFiles('corpus/manifest.tsv', 'corpus/tiers/ci.txt') }}

- name: Fetch and verify test data
  if: runner.os != 'Windows'
  run: corpus/fetch.sh --tier ci -j 4

- name: Fetch and verify test data on Windows
  if: runner.os == 'Windows'
  shell: pwsh
  run: ./corpus/fetch.ps1 -Tier ci -Jobs 4
```

Running the fetch step after restoring the cache verifies the cached files.
Generating variants on a cache miss requires the tools listed below.

## Manifest and reference decodes

[`corpus/manifest.tsv`](../corpus/manifest.tsv) is UTF-8, tab-separated, with one
row per image. All paths are relative to `LAMARAW_SAMPLES` and use forward slashes.

- `size_bytes` and `sha256` identify the original encoded file.
- `license` and `source_url` give the license and public source of that file.
- `fetch_kind` is `direct`, `archive` (extract `archive_member` from a tar.gz),
  `generated` (rebuild from `derived_from`) or `optional` (not currently reproducible).
- For generated files, `source_url` points to the public archive containing the
  source images; entries in `derived_from` are separated by semicolons.
- `width`, `height`, `bps`, `cfa`, `black`, `white` and `libraw_buffer` describe
  the RAW reference output. Empty fields mean the value does not apply.
- One RawDB filename contains `*`, which Windows does not allow. Its stored
  local path replaces that character with `_`; its source URL is unchanged.

Reference decode hashes are 64-bit FNV-1a values written as 16 lowercase
hexadecimal digits (offset basis `14695981039346656037`, prime `1099511628211`).

| Column | Reference |
|---|---|
| `libraw_status`, `libraw_hash` | LibRaw 0.22.3 |
| `rawmakase_status`, `rawmakase_hash` | RAWmakase |
| `rawspeed_status`, `rawspeed_hash` | RawSpeed |
| `rawler_status`, `rawler_hash` | rawler |
| `hash_agreement` | `agree` if all RAW references that returned a hash agree; otherwise `disagree:` followed by the LibRaw, RAWmakase, RawSpeed and rawler hashes. `-` means no hash. |
| `tiff_ref` | libtiff 4.7.0 |
| `jpeg_ref` | libjpeg-turbo 2.1.5 |

RAW hashes cover the decoded sensor buffer before demosaicing, scaling, cropping
or black-level subtraction, in the decoder's output order. Integer samples are
16-bit little-endian; floating-point samples are little-endian 32-bit values.

TIFF references hash every directory in file order, up to 64 directories, stopping
on loops. Rows go from top to bottom; planar images are interleaved by row, with
all planes of one row together. Samples wider than 8 bits are hashed little-endian;
8-bit and sub-byte packed samples retain their stored packing.

JPEG references decode to the native output color space: RGB, grayscale, or CMYK/YCCK
as stored. Samples are 8-bit bytes, or little-endian 16-bit words for 12-bit data.

Disagreements between reference libraries often result from different cropping,
padding or output buffers. Do not treat a disagreement alone as a decoder bug.
The corpus also contains deliberately malformed files that reference libraries
cannot decode. Four JPEG-compressed TIFF files have unstable libtiff output and
are marked `unstable-hash`.

## Generated variants

`corpus/generate.sh` rebuilds 114 of the 116 generated variants using the recipes
in `corpus/generate.tsv`. Both fetch scripts run this generation automatically;
the PowerShell script implements the same recipes itself.

- TIFF: libtiff tools, requiring `tiffcp`.
- JPEG: `tiffcp`, FFmpeg and `cjpeg` from libjpeg-turbo.
- Byte-for-byte reproduction was verified with libtiff 4.7.0 and libjpeg-turbo 2.1.5.
  Other versions may produce different encoded bytes; the scripts reject any mismatch.

```bash
# Install on Debian or Ubuntu
sudo apt-get install libtiff-tools libjpeg-turbo-progs ffmpeg

# Download only the original files, or regenerate after the originals are present
corpus/generate.sh "$LAMARAW_SAMPLES"
```

Two JPEG variants are marked `optional`:
`jpeg/testsuite/generated/quad-gray-from-pgm.jpg` and
`jpeg/testsuite/generated/quad-lzw-source-cmyk.jpg`.
They were derived from libtiff pics, but no byte-exact generation recipe is
available. They are listed only in `full`, and the fetch scripts report and skip
them unless a matching local copy is already present.

## Adding new camera samples

1. Find a publicly downloadable file released under **CC0 1.0**, for example in
   [RawDB](https://rawdb.dnglab.org). Check the license of the individual file and
   its set. Do not add files with noncommercial, share-alike, unknown or other licenses.
2. **Never add personal photos.** New camera samples must come from a stable public
   URL. Even an image you are willing to release can contain location data, camera
   serial numbers or other private information.
3. Download the file into `LAMARAW_SAMPLES`, store it under a descriptive camera
   and format name that works on Windows, macOS and Linux, and inspect its metadata.
4. Keep one file per format, camera make and model, and distinct decode variant
   (compression, bit depth, sensor layout or special capture mode). Files that
   differ only in ISO, exposure or scene are unnecessary.
5. Record the file size, SHA-256, source URL, license and reference decode results
   in `corpus/manifest.tsv`. Add the path to `corpus/tiers/full.txt`, update the
   count in that file's header, and set the manifest's `tier` column to `full`.
   Add it to smaller tiers only if it provides useful new coverage, keeping `ci`
   between about 150 and 300 MB.
6. Open a pull request containing only the manifest and tier changes, with proof
   that the fetch script downloads and verifies the new file.
