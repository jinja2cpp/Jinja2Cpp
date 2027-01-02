# Recipes for package managers

Recipes for Homebrew, xrepo, Spack, conda-forge and MSYS2 (task
[0622](../docs/tasks/0622-more-package-managers.md)), and for ConanCenter and vcpkg (task
[0742](../docs/tasks/0742-package-managers-ready-for-the-tag.md)). The Bazel Central Registry templates are in
[`.bcr/`](../.bcr). **None is published.** Submission follows the 2.0 tag, and the maintainer approves each
external submission: the sheet, the tag-day steps and the pull request texts are in [SUBMISSIONS.md](SUBMISSIONS.md).

| Directory | Package manager | Packages | Notes |
|---|---|---|---|
| `homebrew/` | Homebrew | `expected-lite`, `jinja2cpp` | shared library |
| `xrepo/` | xmake's xrepo | `expected-lite`, `jinja2cpp` | laid out as an xmake repository; `expected-lite` replaces upstream's to install the CMake config |
| `conda-forge/` | conda-forge | `expected-lite`; `libjinja2cpp` and the Python module `jinja2cpp` | no Windows yet |
| `spack/` | Spack | `expected-lite`, `jinja2cpp` | a Spack package repository; `+bigint` turns on big integers |
| `conan/` | ConanCenter (Conan 2) | `jinja2cpp`, laid out as `recipes/jinja2cpp` of conan-center-index | options `shared`, `bigint`, `with_nlohmann_json`, `with_boost_json`; no Boost by default |
| `vcpkg/` | vcpkg | `jinja2cpp`, an overlay port | features `nlohmann-json`, `boost-json`, `bigint-boost` |
| `msys2/` | MSYS2 | `expected-lite`, `jinja2cpp` | UCRT64, Clang64 and ClangARM64; a DLL ([0715](../docs/tasks/0715-mingw-shared-library-exports.md)). CI checks UCRT64 only |

All of them build in the `external` dependencies mode, so fmt, fast_float and expected-lite come from the
package manager. Most of these registries have no `expected-lite` (some have `tl-expected`, which is a
different library), so it has a recipe of its own here. Recipes turn `JINJA2CPP_STRICT_WARNINGS` off:
a newer compiler's warning must not break a user's install.

## Checking them

`.github/workflows/packaging.yml` builds each recipe and runs `consumer/` against the installed package.
There is no release archive before the tag, so the recipes carry a placeholder hash (zeros), and

    python3 packaging/prepare.py --stage /tmp/pk

writes a copy of this directory whose source is an archive of `HEAD`, and a Bazel registry made from `.bcr/`.
Use the copy, for example from a checkout:

    vcpkg install jinja2cpp --overlay-ports=/tmp/pk/vcpkg/ports
    conan create /tmp/pk/conan/all --version=2.0.0 --build=missing -s compiler.cppstd=17
    rattler-build build --recipe-dir /tmp/pk/conda-forge -m /tmp/pk/conda-forge/variants-ci.yaml

`python3 packaging/prepare.py --check` compares the versions and pins in the recipes with
`CMakeLists.txt`, `conanfile.txt`, `thirdparty/internal_deps.cmake` and `pyproject.toml`.
