---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1192
priority: low
area: release
depends: [0006]
touches: [packaging/, .github/workflows/packaging.yml]
---
# Recipes for more package managers

**Problem.** ConanCenter, vcpkg and the Bazel Central Registry are planned after the tag
(`docs/release-2.0.md` section 5; 0006, 0245, 0397). Many users install only through their
platform's manager: Homebrew on macOS, xmake's xrepo, Spack on HPC clusters, conda-forge for
Python and C++ data stacks (it also carries the Python module's wheel), and MSYS2. None of
these is tracked.

**Proposal.** In `packaging/`, write a recipe for each of Homebrew, xrepo, Spack and
conda-forge (with the module as an output) and MSYS2, together with a consumer check that
builds the installed package in CI (like 0225). Submission to each registry follows the
2.0 tag, like the other registries, and Ruslan approves each external submission.

**Done when.** Each recipe builds and its consumer check passes in CI against the RC
archive, and the submission list is recorded here.

**Progress (2026-12-28, batch 32 F).** The recipes are in `packaging/` ([README](../../packaging/README.md)),
and `.github/workflows/packaging.yml` builds each one from an archive of the commit and runs
`packaging/consumer` against the installed package. conda-forge (all three packages), Spack and xrepo
also passed locally; Homebrew and MSYS2 run in CI only.

**Submission list.** Nothing is submitted before the 2.0 tag, and Ruslan approves each external pull
request. At the tag, replace the placeholder hash in each `jinja2cpp` recipe with the release archive's
and update `prepare.py --check`. Where a registry has no `expected-lite`, it goes first or in the same
pull request.

| Registry | Submit to | What | Status |
|---|---|---|---|
| Homebrew | Homebrew/homebrew-core | `expected-lite`, then `jinja2cpp`. homebrew-core has popularity rules; if it declines, a `jinja2cpp/homebrew-tap` takes both | not submitted |
| xrepo | xmake-io/xmake-repo | `jinja2cpp`; change the existing `expected-lite` to install with CMake | not submitted |
| conda-forge | conda-forge/staged-recipes | `expected-lite` and `jinja2cpp` in one pull request; `variants-ci.yaml` stays here | not submitted |
| Spack | spack/spack-packages | `expected_lite` and `jinja2cpp` | not submitted |
| MSYS2 | msys2/MINGW-packages | `mingw-w64-expected-lite` and `mingw-w64-jinja2cpp` | not submitted |

**Done when** still waits for the RC: the consumer checks have to pass against the RC archive.
