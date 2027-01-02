# Native packed Pro70 independent probes

These small consumer programs call public independent reference libraries;
they are not part of LamaRaw and copy no decoder implementation. Use the
public CC0 corpus identity in the manifest (SHA-256
3e583286dd5e63b03aca3de6671b7921fc9fd814a7f4cbed50a20c028728c802).
No raw file or native pixel dump is included in this repository.

* FlashRaw 0.7.3 upstream commit af1b02729e56823e36b496992b598f2aad2c8833
  (https://github.com/ybouane/flashraw), Cargo.lock SHA-256
  8400fac641680e170fedd87a0082f9b0ab77bac0f6a04a5334bdd17bc28bb89d.
  Clone/checkout that commit, copy flashraw_probe.rs to
  crates/flashraw/examples/pro70_native_probe.rs, and run from the clone:
  `cargo run -p flashraw --no-default-features --example pro70_native_probe --release --locked -- "$fixture" "$out"`.
  The program requests CPU, RawU16, verifies sensor source (no preview
  fallback), full 1552x1024x1 dimensions, all values <=1023 and writes each
  integer as two little-endian bytes in row-major order.
* Rawler 0.9.0 upstream commit 1da3b50034e37aa57b6d15a16d9567ae15234d50
  (https://github.com/dnglab/dnglab), Cargo.lock SHA-256
  4d989e3d2d708a1acf62850d5cc6d03363499829a52817c0eac4e109b6d67249.
  Clone/checkout, copy rawler_probe.rs to rawler/examples/pro70_native_probe.rs
  and run `cargo run -p rawler --example pro70_native_probe --release --locked -- "$fixture" "$out"`.
  The consumer demands native integer data (no float or developed output),
  exact full geometry and 10-bit range, and writes the same LE sample stage.

The test host used official rustc 1.98.0 (88d9e12ae 2026-08-18), cargo
1.98.0 (797e8a9bc 2026-08-05), x86_64 Linux. Preserve independent reference
commit/version/lockfile identity rather than replacing older historical
reference results silently.
