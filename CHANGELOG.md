# Changelog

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
