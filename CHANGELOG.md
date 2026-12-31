# Changelog

## Unreleased

- Port the optimized Canon CR2 mosaic subset, with exact public-camera and synthetic tests, bounded entropy batches, packed caller-buffer output and an additive native camera WB accessor. CR2 maker-note metadata coverage is limited; sRAW/mRAW remain unsupported.

- Add `lamaraw_file_as_shot_neutral_v1` for exact DNG AsShotNeutral rational values,
  retaining ABI version 1; missing or malformed values are not synthesized.
- Group decoder, C ABI, native code, CLI, benchmark and test packages by role.
  Preserve public package names, include path, build entry points and output names.
- Consolidate desktop and Android checks into one CI workflow. Android is
  cross-built, not device-tested; iOS feasibility remains blocked.
- Define evidence and completion criteria and add a PR evidence template.

## 0.2.0 — public API and C ABI

- Stable Blood API: context, probe, metadata, open, decode, region decode,
  caller output buffers, safe-mode limits.
- Stable C ABI (`include/lamaraw.h`) with opaque handles and integer errors.
- Runtime camera overlay (RBCD v2: schema version, SHA-256, optional Ed25519).
- Generic TIFF/LJ92 CFA decode when the file carries its own metadata.
- Local C example, C tests, ABI symbol check, and library build scripts.
- Caller row stride and embedded preview extraction.
- ABI check is a shell/PowerShell script; no Python on the public API path.

## 0.1.0

- DNG decoder, camera database, synthetic tests, local fuzz runner.
