# Camera updates without recompiling

LamaRaw ships a built-in camera table and can load a newer table at runtime.
A new camera does not require a library rebuild when the existing decoder
already understands the container.

## Artifacts

| File | Role |
| --- | --- |
| `cameras/src/*.toml` | Human-editable source, one file per make |
| `cameras/cameras.rbcd` | Compiled RBCD v1 table, loaded as the built-in DB |
| `cameras/cameras.rbcd.v2` | Optional signed/hashed envelope for distribution |
| `src/decoder/cameras.blood` | Strict loader |

## Runtime load

```blood
ctx.load_baked_file("cameras/cameras.rbcd")?
ctx.load_overlay_file("cameras/cameras.rbcd.v2")?
let info = ctx.camera_info()
```

C:

```c
lamaraw_context_load_overlay(ctx, bytes, len);
lamaraw_camera_count(ctx);
lamaraw_camera_db_build(ctx);
lamaraw_camera_format_version(ctx);
```

The C context constructor also tries `cameras/cameras.rbcd` from the process
working directory so local builds pick up the tree table.

## RBCD v2 envelope

Little-endian, 160-byte header, then the v1 payload:

| Offset | Field |
| ---: | --- |
| 0 | magic `RBCD` |
| 4 | format version `2` |
| 8 | schema version `1` |
| 12 | flags (`1` = Ed25519 signature present) |
| 16 | header size `160` |
| 20 | payload offset |
| 24 | payload length |
| 28 | `db_build` monotonic data release number |
| 32 | SHA-256 of the payload |
| 64 | 64-byte Ed25519 signature, or zeros |
| 128 | minimum library version (major, minor, patch) |

Runtime overlays are untrusted input. The loader checks magic, versions,
header size, payload bounds, SHA-256, and every v1 offset, count, alias
index, hash slot, and string range before lookup.

If `FLAG_REQUIRE_CAMERA_SIGNATURE` is set, the overlay must carry a valid
signature for the context public key. Hash-only overlays are accepted when
that flag is off.

Blood 0.0.28 `std.crypto` is pre-alpha and unaudited. Treat signature checks
as a release-engineering control, not a production security boundary, until
that library is audited.

## Precedence

1. File metadata
2. Overlay table (newer cameras and corrected values)
3. Built-in table
4. Decoder fallbacks

A camera missing from both tables still decodes when the file is a
self-describing DNG or generic TIFF/LJ92 CFA layout.

## Release flow for a new camera

1. Add or edit `cameras/src/<make>.toml`. Tag every value `libraw`,
   `rawmakase`, or `measured`. Do not copy RawSpeed `cameras.xml`.
2. `./lamaraw-dev compile-cameras`
3. `cc -O2 -o build/wrap_rbcd_v2 cameras/tools/wrap_rbcd_v2.c && ./build/wrap_rbcd_v2 cameras/cameras.rbcd cameras/cameras.rbcd.v2 N`
4. `blood test` and `scripts/test_c.sh` (synthetic DNGs only)
5. Optional RawSpeed cross-check:
   `./lamaraw-dev crosscheck-rawspeed /path/to/cameras.xml`
6. Publish a **data-only** release: the `.rbcd` / `.rbcd.v2` files, SHA-256,
   and notes. Applications drop the new table in without replacing
   `liblamaraw`.

A library release is required only when the decoder itself must change
(new compression, new container, ABI change).
