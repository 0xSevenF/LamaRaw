## Change

What changed, why, and what is still outside scope?

## Evidence (required)

| Check | Result | Command, input, expected and actual result |
| --- | --- | --- |
| Toolchain, OS and commit | | |
| Typecheck and release unit tests | | |
| Synthetic decode and metadata assertions | | |
| Public C/C++ consumers and ABI exports | | |
| Malformed input, edge cases and fuzz | | |
| Reference-library agreement (affected formats) | | |
| Platform cross-build and actual device/runtime execution | | |
| Privacy gate | | |
| Before/after speed and peak memory (if relevant) | | |

Use PASS, FAIL, SKIPPED or NOT RUN, with a reason for each skipped item.
For a new decoder, include dimensions, samples per pixel and matching sample
hashes from the agreed independent reference. Report disputed hashes separately.
Imported camera records are not verified camera-format support.

## Remaining gaps and CI

- [ ] No unverified completion, platform support or improvement claims.
- [ ] Public API, documentation and support matrix reflect verified scope.
- [ ] No private samples, identifying paths or personal commit metadata.
- [ ] Required checks pass on the exact PR head before merge.
