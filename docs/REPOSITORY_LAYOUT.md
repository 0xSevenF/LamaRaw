# Repository layout

Organize by responsibility rather than one root directory per Blood package.
Package names, namespaces, public header path, library names, and supported
`scripts/` entry points remain stable. The layout change itself makes no
decoder, performance, ABI, or device-support claim.

```text
src/
  decoder/      RAW parsing, decoding, metadata, memory
  tiff/         regular TIFF/BigTIFF
  cabi/         shared-library ABI and support/ (C helper, pkg-config, ELF map)
  native/       native SIMD package
include/        installed public C header
tools/
  cli/          RAW inspection/benchmark CLI
  tiffcli/      TIFF CLI
  dev/          generators, camera import/compiler, reference tools
tests/
  c/            public ABI consumer and generators
  synthetic/    exact synthetic pixel truth
  edge/         malformed and bounded inputs
  fmt_edge/     format-specific edge cases
  fuzz/         mutation executable
  fuzz-crashes/ minimized synthetic reproductions
  importer/     importer golden and synthetic upstream fixtures
  threadcheck/  threaded checks
bench/
  lab/          performance experiments
  baselines/    external decoder comparison harnesses
cameras/        provenance-tagged camera records, compiled database and coverage evidence
corpus/         public corpus manifest; samples stay outside Git
docs/           reference, engineering, testing and platform guidance
examples/       public API usage
scripts/        stable build, test, packaging and tooling entry points
.github/        CI, release and pull-request metadata
workspace.blood all Blood package paths
```

## Source path migration

| Previous | New |
| --- | --- |
| `decoder/` | `src/decoder/` |
| `tiff/` | `src/tiff/` |
| `cabi/` | `src/cabi/` |
| `capi/` | `src/cabi/support/` |
| `cli/` | `tools/cli/` |
| `tiffcli/` | `tools/tiffcli/` |
| `fuzz/` | `tests/fuzz/` |
| `threadcheck/` | `tests/threadcheck/` |
| `lab/` | `bench/lab/` |

Keep package-local unit tests near code. Put application-level and cross-package
tests under `tests/`. Add large new formats under `src/decoder/formats/` or in
a separate package beneath `src/`; register package paths in `workspace.blood`.
Keep shared compression kernels independent of individual camera containers:
the dense lossless JPEG entropy and predictor code is in
src/decoder/ljpeg_parallel.blood, used by CR2 and DNG. Contiguous word and packed12 kernels are in src/decoder/packing.blood, shared by Sony and Fujifilm.
Preserve supported consumer commands and output paths when moving source.
Generated files should remain ignored and never contain private photos or
paths in the public repository. Keep historical benchmark measurements unchanged.

Before merging a layout migration, build from a fresh checkout, run the full
synthetic suite, test the public C and C++ links, check the exported ABI,
cross-build supported targets, and verify the privacy gate.
