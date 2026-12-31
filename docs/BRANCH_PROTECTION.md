# Branch protection for main

Create this ruleset in **Settings → Rules → Rulesets → New ruleset → New branch ruleset** after the initial commit has been pushed. All normal changes then go through pull requests.

| Setting | Value |
| --- | --- |
| Ruleset name | `Protect main` |
| Enforcement status | **Active** |
| Target branches | Default branch (`main`) |
| Bypass list | **Empty** |
| Restrict deletions | On |
| Require linear history | On |
| Require a pull request before merging | On |
| Required approvals | **0** (the owner merges their own pull requests and reviews outside contributions personally) |
| Dismiss stale pull request approvals when new commits are pushed | Off (no approvals required) |
| Require review from Code Owners | Off (`.github/CODEOWNERS` still lists `@0xSevenF` so they are requested automatically) |
| Block force pushes | On |
| Require status checks to pass | On |
| Required status checks | `test (linux-x64)`, `test (windows-x64)` and `test (macos-arm64)`, and `Android ARM64 (API 28)` in the unified CI workflow. Each job includes the privacy gate. Do not require jobs from `release.yml`. |
| Allowed merge methods | Squash |

CI (`.github/workflows/ci.yml`) builds the project and runs unit, truth and edge-case tests, a short fuzz smoke test and the privacy gate. Benchmarks and private-corpus validation remain local and are reported in the pull request.

Require the three desktop matrix jobs and the independent Android cross-build job of `ci.yml`. If a repository required the old separate Android workflow, update its required check context after the unified CI has run. This document describes the recommended settings, not a verification of repository configuration. `release.yml` runs only on `vX.Y.Z` release tags and is not required.

Under **Settings → General → Pull Requests**, allow squash merging and disable merge commits and rebase merging. No approval count is required: every change still needs a pull request with passing CI, nobody can push directly to `main`, and the owner reviews and merges outside pull requests personally.

Verify the setup by opening a test pull request and confirming that merging is blocked until all required checks pass and a direct push to `main` is rejected.
