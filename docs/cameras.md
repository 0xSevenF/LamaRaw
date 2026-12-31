# LamaRaw camera database

LamaRaw keeps one unified camera database. Human editors change the TOML
sources; the importer refreshes them from pinned LibRaw and RAWmakase trees;
the compiler writes a compact binary table that the decoder loads.

## Layout

| Path | Purpose |
| --- | --- |
| `cameras/src/*.toml` | One human-editable file per make |
| `cameras/pins.toml` | Pinned LibRaw and RAWmakase revisions |
| `cameras/sync-state.toml` | Camera keys from the last importer run |
| `cameras/cameras.rbcd` | Compiled binary table |
| `tools/dev` (`lamaraw-dev import-cameras`) | Sync from LibRaw + RAWmakase |
| `tools/dev` (`lamaraw-dev compile-cameras`) | TOML → RBCD |
| `tools/dev` (`lamaraw-dev crosscheck-rawspeed`) | Compare against RawSpeed `cameras.xml` |
| `src/decoder/cameras.blood` | Blood loader and lookup API |

The design note in the README mentioned a single text file. The database is
split one file per make so a Canon edit does not rewrite Nikon, and so diffs
stay reviewable. The compiler concatenates every `cameras/src/*.toml` into
one table.

## Text format

Each make file starts with `make = "Canon"` and a list of `[[camera]]`
tables. Required identity fields are `model` plus optional `aliases`.

Decode fields, each with a matching `*_origin`:

- `supported` — LibRaw camera-list membership
- `black`, `white` — default levels; `black_if_missing` means LibRaw's
  negative `t_black` (apply only when the file reports black 0)
- `cfa`, `cfa_rows`, `cfa_cols` — Bayer letters (`RGGB`) or a 6×6 X-Trans
  default; RAF `XTransLayout` still wins at decode time
- `crop` — `[left, top, width, height]` in sensor coordinates
- `matrix` — XYZ-to-camera coefficients in ten-thousandths (9 or 12 values)
- `hints` — decoder notes (`cfa_layout`, `white_max`, `headerless_file_size`,
  `flip`, `wb_scale`, …)
- `[[camera.mode]]` — per-file variants: `dng`, `raw_width`/`raw_height`,
  `bits`, `iso` or `iso_min`/`iso_max`, and mode-local levels/crop/CFA

Every value carries an origin of `libraw`, `rawmakase`, or `measured`.
RAWmakase `adobe-dng`, `compat-observed`, and `file` rows are tagged
`rawmakase`. RAWmakase `measured` rows stay `measured`. Hand-edited
`measured` values are kept on the next importer run unless
`--overwrite-measured` is passed.

## Decode-time precedence

Values stated in the RAW file override the table:

1. DNG tags and maker notes in the file (black/white, CFA, crop, matrices)
2. A matching `[[camera.mode]]` row (DNG flag, raw size, bit depth, ISO)
3. The camera's default table fields
4. Decoder fallbacks (for example `white = 2^bps - 1`)

`lamaraw.cameras.resolve_u32` implements steps 1, 3, and 4 for a single
level. Mode matching is `lamaraw.cameras.find_mode`.

## Licensing

LamaRaw is LGPL-2.1-or-later. Imported LibRaw data remains under
LGPL-2.1/CDDL; each make file keeps the LibRaw LLC and Dave Coffin notices.
Imported RAWmakase data is MIT; the RAWmakase copyright notice is kept in
the same headers.

RawSpeed `data/cameras.xml` is **CC-BY-SA 3.0**. It is **not** an importer
input and is **never** copied into `cameras/src`, `cameras.rbcd`, or any
other LamaRaw source. `lamaraw-dev crosscheck-rawspeed` reads a `cameras.xml` path
at runtime, prints differences, and writes nothing back into the database.

## Regenerating

```sh
blood build lamaraw_dev.main --release -o lamaraw-dev
./lamaraw-dev import-cameras --fetch
./lamaraw-dev compile-cameras
./lamaraw-dev crosscheck-rawspeed /path/to/rawspeed/data/cameras.xml
```

`--libraw` and `--rawmakase` may point at existing checkouts. The importer
prints cameras that appeared since `cameras/sync-state.toml`.
`scripts/test_importer.sh` regenerates `tests/importer/golden` from the
committed miniature fixture and fails if the TOML drifts.

Pinned inputs (see `cameras/pins.toml`):

- LibRaw 0.22.3 (`cf02d66eb5c19d4e46df7aee0582e47a4918509a`)
- RAWmakase `a007184046fbe5d723e8f3eaa0adf4728fbe96cf`

Runtime updates (built-in table plus optional overlay, RBCD v2 envelope) are
documented in [CAMERA-UPDATES.md](CAMERA-UPDATES.md).

## Binary table (RBCD version 1)

Little-endian header (`RBCD`), then fixed camera records sorted by
lowercase make/model, alias records, mode records, an open-addressing
hash table of lookup keys, and a UTF-8 string blob. Lookup hashes
`lowercase(make) + 0x1f + lowercase(model)` and probes the alias table.
The Blood loader is `lamaraw.cameras.open_file` / `open_mmap` /
`lookup`.

## Loader API

```blood
let db = lamaraw.cameras.open_file("cameras/cameras.rbcd")?
let cam = lamaraw.cameras.lookup(db, "Canon", "EOS 5D Mark IV")?
```

`open_mmap` maps the file read-only, then copies the bytes into the
loader so later lookups do not keep the mapping alive.
