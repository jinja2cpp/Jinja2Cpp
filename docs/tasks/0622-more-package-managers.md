---
status: open
priority: low
area: release
depends: [0006]
touches: [packaging/]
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
