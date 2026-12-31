# `blood profile --asm` on Windows

**Observed:**

```
UNSUPPORTED_TARGET: --asm symbol scanning for 'x86_64-pc-windows-msvc' is not supported yet (only ELF and Mach-O objects are supported)
```

`--static` works via `llvm-objdump.exe`.

**Ask:** teach the asm scanner to read COFF symbols (the same
`llvm-objdump` path `--static` already uses) and accept PE executables.

**LamaRaw workaround:** `scripts/profile_windows.ps1` emits IR, builds
with `--symbols`, and runs `llvm-objdump -d` on the `.exe`. Optional
AMD uProf / WPR command lines are printed for sampling.
