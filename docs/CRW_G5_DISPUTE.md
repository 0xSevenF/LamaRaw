# Canon PowerShot G5 native CRW correction dispute

The disagreement is reproducible and explained by one known reference
semantic difference, rather than a random decoder failure. The CC0
physical input SHA-256
`bb084223d714871b99de4f549eaf00513e30a7080feeead700252c2008060196`
(size 4,894,440 bytes) was retrieved and verified. Its full raw raster is
2672x1968x1, precision 12, 5,258,496 native samples.

The existing LamaRaw CRW decode follows the LibRaw/dcraw low-bit
reconstruction convention: after restoring the two low bits, for this
raw width only, values less than 512 are increased by 2.
[LibRaw 0.22.3 source, decoder](https://github.com/LibRaw/LibRaw/blob/cf02d66eb5c19d4e46df7aee0582e47a4918509a/src/decoders/decoders_dcraw.cpp#L256-L265)
and pinned [RAWmakase native CRW source](https://github.com/pch/rawmakase/blob/a007184046fbe5d723e8f3eaa0adf4728fbe96cf/crates/rawmakase-raw/src/codec/crw.rs#L177-L184)
show the difference. The latter restores low bits but does not make the
width-2672 correction.

On source `f4c7bc9a63d537148c83d828636eb9cbb6a4a7cb` (Blood 0.0.28,
Clang 19.1.7, native release -O3 thin LTO), the ordinary corrected CLI
produced FNV `87938c35d6b338c4`. Both live, independently rebuilt
LibRaw versions 0.22.3 commit cf02d66eb5c19d4e46df7aee0582e47a4918509a
and 0.23.0-Snapshot202611 commit 42f89c165763272a5482a254c446337f8048e0df
produced exactly the same 10,516,992 output bytes (full comparison);
all three SHA-256
`73f0c736fde26d076bedd648078d335fb3cef5e125e783af31beb5b65c1ba4a8`.
The manifest RawSpeed and rawler hashes also match that FNV.

A separate temporary diagnostic worktree disabled the following single
existing line and made no other source change:

```blood
if width==2672u64 && value<512i32 {value+=2i32}
```

That diagnostic produced FNV `ea5e2d99c6e96c84`, exactly the pinned
manifest RAWmakase hash, with native output SHA-256
`2ac92517527710fb4ca6b80a3cdb52465f6304dd58a46814ff15256869b27acd`.
An independent bytewise comparator traversed all 5,258,496 samples:
2,685,618 differed; every uncorrected code less than 512 changed by +2,
all other samples remained identical, and there were zero violations of
that relation. The affected uncorrected codes ranged from 99 to 509.
[Machine-readable evidence](../bench/evidence/crw-g5-dispute-linux-2027-01-01.tsv).

The temporary uncorrected decoder was not merged or shipped. The default
corrected behavior is retained (LibRaw, RawSpeed, rawler agree on this
input). The RAWmakase result is a same-file diagnostic reproduction of
its **manifest hash**, not a live rerun of RAWmakase; the genuine
reference disagreement remains recorded, and G5 is not promoted to
the exact-agreement count.
