# RawSpeed baseline

`rawspeed_baseline.cpp` calls RawSpeed's public API only (RawSpeed is LGPL-2.1; no RawSpeed code is copied, and the RawSpeed source is not stored in this repository).

Build (MSYS2 mingw64 with gcc, cmake, ninja, `mingw-w64-x86_64-pugixml`, `mingw-w64-x86_64-zlib`, `mingw-w64-x86_64-libjpeg-turbo`):

    bench\baselines\rawspeed\build.bat

`build.sh` clones darktable-org/rawspeed at commit `f04002f5e698dd81e994959dfb88806e345901b3` into `%LOCALAPPDATA%\Temp\lamaraw-setup\src\rawspeed` (override with `RAWSPEED_SRC` / `RAWSPEED_REV`), builds it Release with OpenMP and `-march=native`, builds the tool and copies `cameras.xml` and the MinGW runtime DLLs into `bin/`.

Run:

    bench\baselines\rawspeed\bin\rawspeed_baseline.exe [--runs N] [--cameras cameras.xml] [--dump out.raw] <file>...

By default `cameras.xml` is read from the current directory; `run_baselines.ps1` passes `bin\cameras.xml`. RawSpeed has no CR3 decoder.

The tool reads the file into memory (`read_ms`), then times parse + `decodeRaw` + `decodeMetaData` (`decode_ms`), and prints dimensions, black/white, CFA (rows separated by `/`) and the FNV-1a 64-bit hash of the raw u16 buffer.
