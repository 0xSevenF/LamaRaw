# Contributing to LamaRaw

LamaRaw is a decode-only camera RAW library, with TIFF/BigTIFF and JPEG decoding, written in [Blood](https://blood-lang.org/). Contributions are welcome at [0xSevenF/LamaRaw](https://github.com/0xSevenF/LamaRaw). New code is licensed **LGPL-2.1-or-later** ([LICENSE](LICENSE)).

Read [Engineering standards](docs/ENGINEERING_STANDARDS.md), [Testing](docs/TESTING.md) and [Test data](docs/TEST_DATA.md) before opening a pull request. The project does not accept demosaicing, rendering or output image encoding. HEIC/HEIF is on hold.

## Set up

Use Blood **0.0.28**, Clang 16+ and LLD. Language help: `blood guide`, `blood guide std`, `blood guide list`.

**Linux** (macOS targets are described in [docs/PLATFORMS.md](docs/PLATFORMS.md)):

```sh
scripts/install_blood.sh
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test
BLOOD_CPU=native blood build lamaraw_cli.main -o lamaraw --release --opt 3 --lto thin
blood build lamaraw_dev.main --release -o lamaraw-dev
```

**Native Windows** (experimental Blood support): install Visual Studio Build Tools with the C++ desktop workload and a Windows SDK, plus Clang and `lld-link.exe`.

```powershell
powershell -File scripts/install_blood.ps1
blood check
blood test
$env:BLOOD_CPU = "native"
blood build lamaraw_cli.main -o lamaraw.exe --release --opt 3 --lto thin
blood build lamaraw_dev.main --release -o lamaraw-dev
```

Run all commands from the repository root. `scripts/install_blood.*` add Blood to the current script's environment only; add the install directory to your shell's `PATH` if `blood` is not found.

## Layout

| Path | Contents |
| --- | --- |
| `src/decoder/` | Library: TIFF parser, lossless JPEG, uncompressed unpack, DNG, camera loader, Blood API |
| `src/cabi/`, `include/lamaraw.h` | C ABI (`lamaraw_*`) |
| `src/native/` | Portable SIMD kernels |
| `src/tiff/`, `tools/tiffcli/` | Regular TIFF/BigTIFF decoder and its CLI |
| `tools/cli/`, `tools/dev/` | `lamaraw` and `lamaraw-dev` |
| `cameras/` | Unified camera database |
| `tests/`, `scripts/`, `bench/` | Tests (including fuzzer and thread checks), local runners, benchmarks |
| `corpus/` | Public test corpus manifest and download scripts ([docs/TEST_DATA.md](docs/TEST_DATA.md)) |
| `.github/` | CI and release workflows, code owners |

See [Repository layout](docs/REPOSITORY_LAYOUT.md) for package grouping and the path migration.

## Workflow

1. Fork the repository, or create a branch if you have write access. Branch from current `main`, one branch per change: `fmt/raf`, `perf/dng-alloc`, `fix/<topic>`, `camera/<topic>`.
2. Make a focused change with tests and documentation. Separate new decoders, camera data and optimizations unless they must land together.
3. Rebase onto current `main` and run the local tests.
4. Open a pull request against `main` of `0xSevenF/LamaRaw`.

`main` is protected. Nobody pushes to it directly. Every change needs a pull request and **passing CI checks**; no approval count is required, so the owner merges their own pull requests and reviews outside pull requests personally (see [branch protection](docs/BRANCH_PROTECTION.md)). Force pushes and deletion of `main` are blocked, and `main` keeps a linear history.

Maintainers **squash-merge** each pull request to keep a linear history. If your PR is a shared branch and you need to update it, prefer adding commits; if you rebase, coordinate with anyone else using that branch.

### CI and releases

- [`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on every pull request and on pushes to `main`. On Linux x64, Windows x64 and macOS Apple Silicon it runs the build, unit tests, truth and edge-case tests, a short fuzz smoke test and the privacy gate. An independent Android ARM64 (API 28) cross-build job checks ELF format, alignment, ABI exports and consumer linking. These checks must pass before merging; device runtime is not implied.
- [`.github/workflows/release.yml`](.github/workflows/release.yml) builds shared-library releases for Linux x64, Linux arm64, Windows x64 and macOS Apple Silicon. Intel macOS is not supported. A maintainer creates a release by pushing a `vX.Y.Z` tag.
- Benchmarks, long fuzzing and validation against the public camera corpus run **locally**. CI uses synthetic fixtures only.

## What a pull request must include

Describe what changed and why, and include the evidence below. Use the PR template and label checks as passed, failed, skipped, or not run. Write "not applicable" with a reason where an item does not apply.

- **Local test results:** OS, Blood version, commands run and pass/fail counts. List skipped tests, especially tests for missing samples.
- **Bit-exactness proof**, for any change that can affect decoded output: a table of generic sample ids, dimensions, LamaRaw hash, reference hash and reference library. Include every affected decode variant. A disputed reference result is not a pass.
- **Benchmarks**, for decoder, optimization or other performance-relevant changes: before and after, compared with LibRaw, RawSpeed and RAWmakase-raw where those libraries support the format.
- **Peak memory**, before and after, for changes to decoding, parsing or memory handling.
- Updated docs and, for public API changes, [CHANGELOG.md](CHANGELOG.md).

Report formats are in [Testing](docs/TESTING.md). The repository is public: remove personal information from the PR description, logs, commits and attachments. Identify samples by labels such as `dng-sample-01`.

## Commit messages

- Use an imperative subject line: `Add Fujifilm RAF compressed decoder`. Add a short body when the reason or the verification needs explaining.
- For correctness changes, say how the change was checked, for example `Bit-exact against LibRaw and RAWmakase-raw on 3 synthetic and 2 public corpus samples`.
- Never include personal information in the subject, body or trailers: no local or personal paths, email addresses, original photo filenames, machine or host names, usernames, private agent links, or camera serial numbers. Use generic labels and `$LAMARAW_SAMPLES`.
- Use a GitHub noreply address for the author and committer identity, and check both before pushing. Git metadata is public.
- Do not claim a speedup without measurements in the PR.
- Since pull requests are squashed, check the final squash message as well. Review every commit before pushing, because every pushed commit becomes public.

## Adding a camera

All camera data has one source: `cameras/src/*.toml`, one file per make, with a single standardized schema. Do not put camera tables in decoder code.

### Import from upstream

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
./lamaraw-dev import-cameras --fetch
./lamaraw-dev compile-cameras
scripts/test_importer.sh
```

Windows:

```powershell
blood build lamaraw_dev.main --release -o lamaraw-dev
.\lamaraw-dev.exe import-cameras --fetch
.\lamaraw-dev.exe compile-cameras
powershell -File scripts/test_importer.ps1
```

1. The importer (`tools/dev/import.blood`) reads pinned LibRaw and RAWmakase-raw sources. The pins are recorded in `cameras/pins.toml`. Without existing checkouts it clones into `cameras/.cache/`. Use `--libraw DIR --rawmakase DIR` for existing checkouts, and `--out DIR` to write a trial import elsewhere.
2. It merges camera names, aliases, levels, CFA patterns, crops, matrices and modes, tagging each value with origin `libraw`, `rawmakase` or `measured`.
3. It preserves `measured` values for cameras that also exist upstream, unless `--overwrite-measured` is passed. It then rewrites the TOML files in the output directory.
4. When writing to `cameras/src/`, it updates `cameras/sync-state.toml` and reports the number of new cameras.

**Review the diff carefully.** The importer deletes the existing TOML files in its output directory and writes back only the cameras it found upstream. A manually added camera that upstream does not know is therefore not carried over; restore it from Git if needed.

The upstream revisions are currently also hard-coded in `tools/dev/import.blood`. When moving to newer upstream data, update both `cameras/pins.toml` and those constants.

### Add or correct a camera by hand

1. Check that the camera is not already present under an alias. Edit `cameras/src/<make>.toml`, or create a new make file by copying the header and license notices of an existing one.
2. Add a `[[camera]]` entry with `model`, optional `aliases`, and the decode fields you know: `supported`, `black`, `white`, `cfa`, `cfa_rows`, `cfa_cols`, `crop`, `matrix`, `hints`. Use `[[camera.mode]]` for variants that depend on format, size, bit depth or ISO. Tag hand-measured values with `*_origin = "measured"`. See [docs/cameras.md](docs/cameras.md).
3. Run `lamaraw-dev compile-cameras`. It combines all make files into `cameras/cameras.rbcd` and checks that every model and alias can be looked up. Commit both the TOML and the compiled table; never edit the binary by hand.
4. Optionally cross-check: `lamaraw-dev crosscheck-rawspeed <rawspeed-cameras.xml>`. This only prints differences. RawSpeed `cameras.xml` is CC-BY-SA 3.0 and must never be copied into the database or source.
5. Add a lookup test for the model and its aliases in `src/decoder/cameras_tests.blood`.
6. If you have a real file, keep it in `$LAMARAW_SAMPLES` outside the repository and verify the decode. Record only the public corpus path, camera model and hashes if you add it to the public corpus ([docs/TEST_DATA.md](docs/TEST_DATA.md)).

If the new camera changes the importer itself, run the importer golden tests on both platforms when possible.

Values stored in the RAW file override camera tables. Then comes a runtime overlay, the built-in table, and decoder fallbacks. A camera whose format is already supported can ship as a data-only update without rebuilding the library; see [docs/CAMERA-UPDATES.md](docs/CAMERA-UPDATES.md).

## Adding a format decoder

1. Study the container with a hex dump and compare against LibRaw, RawSpeed and RAWmakase-raw.
2. Add `src/decoder/formats/<fmt>.blood`, or a sibling package for a large format. Reuse `src/decoder/tiff.blood`, `src/decoder/bits.blood`, `src/decoder/ljpeg.blood` and `src/decoder/uncompressed.blood`. Register new packages in `workspace.blood`.
3. Return `lamaraw.RawImage`. Detect the format from file contents in `src/decoder/lib.blood`, and keep the serial, `decode_into` and C ABI paths in sync, along with `format_from_name`.
4. Add the tests described in [Testing](docs/TESTING.md) and register the decoder in `tests/fuzz/main.blood`.
5. Update the supported-format list in the README.

## Licensing

Keep upstream copyright and license notices in ported files. LibRaw (LGPL-2.1 or CDDL-1.0), RawSpeed (LGPL-2.1), rawler (LGPL-2.1) and RAWmakase-raw (MIT) code may be ported with their notices. Do not commit third-party source trees or the RawSpeed camera XML.

## Reporting bugs

Open a GitHub issue with the LamaRaw commit, OS, `blood --version`, command, and expected and actual result. Attach a synthetic or minimized input rather than a personal photo. Treat crashes, hangs and excessive allocation on malformed files as security issues.

## AI coding agents

- Follow the same process as human contributors: branch, test locally, open a PR, and wait for CI to pass and for review. Never push to `main` or merge your own PR. Also read [AGENTS.md](AGENTS.md).
- Check syntax with `blood guide` and state of the code itself; do not assume undocumented language features.
- Write project code and developer tools in Blood, C/C++, Rust or shell/PowerShell. Do not add Python.
- Run only the test commands needed on local machines. Never upload personal samples, dumps or unredacted logs.
- Scan every file, commit message, branch name and PR text for personal data before pushing. Do not add agent session links to commits or PRs.
- Report actual results. Mark anything you did not run or verify as not run or TODO. Never change an expected hash just to make a test pass.
- Describe unmerged work as in progress. Do not overwrite shared decoder files with older copies when rebasing; resolve conflicts deliberately.
