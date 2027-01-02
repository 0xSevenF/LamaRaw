# PowerShot V1 CR3 version-65 native calibration proof

Linux x86-64, release Blood 0.0.28/LLVM 19.1.7, generic CPU; source
`b43e9f4b24d68786214d4f86060e95165a7a7125`. Two independently acquired
public CC0 actual PowerShot V1 modes:

| Mode | Input SHA-256 | Bytes |
| --- | --- | ---: |
| CRAW dual | `ebb2489d16517ba41f974e6f0db6c4fe4ec1e747ff0f60ee66855fa3344d4eeb` | 29329144 |
| RAW dual | `687e03beed13b61e87828d71f2031f154fe054253cfaa1bead27d68f77140bd8` | 50312104 |

Both direct bounded physical `bench/canon_cr3_colordata_probe.cpp` runs
confirmed ColorData 3778 SHORTs version 65, WB words 0x69..0x6c
1780/1024/1024/1654, primary black 0x290..0x293 512/512/512/512,
alternate black 0x17f..0x182 also 512 each, normal white 0x294 12535,
specular white 0x295 13036. LibRaw 0.23 snapshot `42f89c165763272a5482a254c446337f8048e0df`
native fields corroborate direct bytes; LibRaw 0.22.3
`cf02d66eb5c19d4e46df7aee0582e47a4918509a` parses a different older layout,
so its *effective* calibration values do not define native bytes here.
The existing LamaRaw generic metadata ABI now returns black 512/512/512/512,
WB 1780/1024/1024/1654, recorded specular white 13036, coded bits14;
normal white is observed but not separately exported by this older ABI.

All four indexed-native plane arrays are bytewise equal to the existing
independent pinned references (5928 x 3944):

| Mode/index | FNV | Native SHA-256 |
| --- | --- | --- |
| CRAW 0 | 40eb6b79db787548 | e096970def9cf243a1009c6818ee4848291bd9a2c20d4c3d4df33dbe20e246d4 |
| CRAW 1 | 14c39cdc58850fc5 | 0dca84c759ba5729a7c4d1bafb72f06efdf53e6bd663e3994af5f5bd7ff8894c |
| RAW 0 | 7f552f6a265054ee | 5e7476484c6aad671d32cb575600e6e49aab071f977dfa771592783de210b5e0 |
| RAW 1 | 358544c76f27c9f1 | 32aa054d6557e906257f734aaa99fc5c4a40ebe035c50cf896ec6a12647ab471 |

Actual C50 v66 control `c4735dc8d23c64bb2e7da6d9a9a459ea0a8d5d8237174dafce22b9e8fa156062`
retains native WB 2118/1024/1024/1638, black2048x4, normal13535/spec14351.
Synthetic exact known-layout test includes v65 values, reversed normal/spec
white preserving WB only, old v66 guards and unknown count/version; full
release 117/117, ABI 49. No native capture, effective crop, new camera mode
or performance claim arises from this narrowly scoped metadata fix.

Joint source `d8cabda5a9a19d1350fbee03b1f36e8fec5450a6` passed Blood check,
119/119 release tests, full C/C++ ABI 49 exports and 160/160 mixed contexts.
Both physical RAW/CRAW V1 samples again exposed native black 512/512/512/512,
WB 1780/1024/1024/1654 and specular scalar white 13036, with both generic
primary byte/typed/borrowed and all four indexed native planes full SHA
exact. The physically confirmed v66 C50 native color control remains exact.
Both V1 ordinary ledger metadata statuses can now be partial, not mismatch,
with the newly confirmed native fields; unrelated effective/capture/preview
fields remain separate. See [joint physical recheck](../bench/evidence/canon-cr3-v65-v1-combined-recheck-linux-2027-01-01.tsv).
