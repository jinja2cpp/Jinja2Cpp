# Submitting Jinja2C++ 2.0 to the registries

**Nothing here has been submitted.** Submission follows the 2.0 tag, and each one needs Ruslan's approval
([0742](../docs/tasks/0742-package-managers-ready-for-the-tag.md)). The submissions themselves stay with their
tasks: [0397](../docs/tasks/0397-conancenter-license-metadata.md) and [0488](../docs/tasks/0488-upstream-reports-and-recipe-updates.md)
(ConanCenter, vcpkg), [0622](../docs/tasks/0622-more-package-managers.md) (Homebrew, xrepo, Spack, conda-forge, MSYS2),
[0698](../docs/tasks/0698-bazel-central-registry.md) (Bazel) and [0712](../docs/tasks/0712-pypi-publish-job.md) (PyPI).

## Tag day

1. Tag `v2.0.0` and publish the draft release that `release.yml` makes.
2. `python3 packaging/prepare.py --release` downloads the tag's archive and writes its hashes into the seven
   recipes; `--check` then passes. Commit the result. (The Bazel entry takes the release asset instead: the
   Publish to BCR app fills its hash in.)
3. Rehearse on any time before: `python3 packaging/prepare.py --release 1.3.2 --out /tmp/rehearsal`.
4. For each row below: read the registry's rules again, send the pull request after approval, and record its link and state.

## The sheet

Every pull request is sent from, or approved by, Ruslan's own GitHub account (`rmorozov`).

| Registry | Where it goes | What goes first | Account | Rules of the registry (read 2026-12-31; read again before sending) | Text |
|---|---|---|---|---|---|
| ConanCenter | `conan-io/conan-center-index`, `recipes/jinja2cpp` | nothing: `expected-lite` 0.9.0, `fmt`, `fast_float` are there | GitHub, with the ConanCenter CLA signed | [CONTRIBUTING.md](https://github.com/conan-io/conan-center-index/blob/master/CONTRIBUTING.md): CLA required; test with a recent Conan 2 | [A](#a-conancenter) |
| vcpkg | `microsoft/vcpkg`, `ports/jinja2cpp` | nothing: `expected-lite` 0.10.0, `fmt`, `fast-float` are there | GitHub, with Microsoft's CLA | [maintainer guide](https://github.com/microsoft/vcpkg-docs/blob/main/vcpkg/contributing/maintainer-guide.md): one port per pull request; a mature project; version database updated | [B](#b-vcpkg) |
| Bazel Central Registry | `bazelbuild/bazel-central-registry`, `modules/jinja2cpp` | nothing: `fmt` is there; `expected-lite` and `fast_float` 9.0.1 are archives the module declares | GitHub, with Google's CLA | [docs](https://github.com/bazelbuild/bazel-central-registry/blob/main/docs/README.md): presubmit passes; stable source archive; a BCR maintainer reviews a new module | [C](#c-bazel-central-registry) |
| Homebrew | `Homebrew/homebrew-core` | `expected-lite`, a pull request of its own | GitHub | [Acceptable formulae](https://docs.brew.sh/Acceptable-Formulae): a self-submission needs 90 forks, 90 watchers or 225 stars (we had 115 forks, 607 stars); if declined, a `jinja2cpp/homebrew-tap` takes both | [D](#d-homebrew) |
| xrepo | `xmake-io/xmake-repo`, branch `dev` | the change to the existing `expected-lite` (install with CMake) | GitHub | [CONTRIBUTING.md](https://github.com/xmake-io/xmake-repo/blob/dev/CONTRIBUTING.md): target `dev`; its CI builds the package | [E](#e-xrepo) |
| Spack | `spack/spack-packages` | `expected_lite`, in the same pull request | GitHub | [packaging guide](https://spack.readthedocs.io/en/latest/contribution_guide.html): `spack style` passes; a maintainer is named | [F](#f-spack) |
| conda-forge | `conda-forge/staged-recipes` | `expected-lite`, in the same pull request | GitHub | [checklist](https://github.com/conda-forge/staged-recipes/blob/main/.github/pull_request_template.md): license files packaged, no static libraries, listed maintainers comment their consent | [G](#g-conda-forge) |
| MSYS2 | `msys2/MINGW-packages` | `mingw-w64-expected-lite`, in the same pull request | GitHub | [CONTRIBUTING.md](https://github.com/msys2/MINGW-packages/blob/master/CONTRIBUTING.md): one logical change per pull request; builds in their CI | [H](#h-msys2) |
| PyPI | pypi.org, project `jinja2cpp` (name free on 2026-12-31) | the pending publisher, environment `pypi`, set up by Ruslan before the tag | Ruslan's pypi.org account | [trusted publishing](https://docs.pypi.org/trusted-publishers/): a `v*` tag publishes after approval | [I](#i-pypi) |

## Pull request texts

### A. ConanCenter

Title: `jinja2cpp: add version 2.0.0`

> Adds Jinja2C++ 2.0.0, a C++ implementation of the Jinja2 template engine. I am the upstream maintainer.
>
> 2.0 is a new major version with other options and dependencies than 1.x: C++17, `fmt` and `expected-lite`
> as its only dependencies, no Boost unless `bigint` or `with_boost_json` asks for it, and components for the
> JSON bindings. The 1.x versions keep their recipe in a folder of their own. The license of every version is
> corrected to MPL-2.0, which the package already ships as `LICENSE`.

Before sending: in `recipes/jinja2cpp`, rename the existing `all/` to `1.x/` (with `license = "MPL-2.0"`), copy
`packaging/conan/all/` to `all/`, and point `config.yml` at both (task 0397).

### B. vcpkg

Title: `[jinja2cpp] add new port`

> Adds Jinja2C++ 2.0.0, a C++ implementation of the Jinja2 template engine. I am the upstream maintainer.
> Features: `nlohmann-json` and `boost-json` (bindings), `bigint-boost` (integers beyond int64).
> Tested on x64-linux, x64-linux-dynamic, arm64-osx, x64-windows and x64-windows-static.

Before sending: copy `packaging/vcpkg/ports/jinja2cpp` to `ports/`, run `./vcpkg x-add-version jinja2cpp`, fill
the new-port checklist of the pull request template.

### C. Bazel Central Registry

Title: `jinja2cpp@2.0.0`

> Adds Jinja2C++ 2.0.0, a C++ implementation of the Jinja2 template engine. I am the upstream maintainer.
> `expected-lite` is not in the Registry and `fast_float` 9.0.1 is not yet: the module declares both as
> `http_archive` with integrity hashes.

The [Publish to BCR](https://github.com/bazel-contrib/publish-to-bcr) app opens this from `.bcr/` once it is
installed on the repository and the release is published.

### D. Homebrew

Titles: `expected-lite 0.10.0 (new formula)`, then `jinja2cpp 2.0.0 (new formula)`

> `expected-lite` is the header-only `nonstd::expected`, which Jinja2C++'s public headers use.
>
> Jinja2C++ is a C++ implementation of the Jinja2 template engine. I am the upstream maintainer.

### E. xrepo

Title: `jinja2cpp: add 2.0.0; expected-lite: install the CMake config`

> Adds Jinja2C++ 2.0.0, a C++ implementation of the Jinja2 template engine (I am the upstream maintainer), and
> makes `expected-lite` install its CMake package, which `jinja2cpp` and other consumers find it by.

### F. Spack

Title: `jinja2cpp, expected-lite: new packages`

> Adds Jinja2C++ 2.0.0, a C++ implementation of the Jinja2 template engine, and `expected-lite`, which its
> public headers use. I am the upstream maintainer and the maintainer of both packages.

### G. conda-forge

Title: `Add expected-lite and jinja2cpp`

> Adds `expected-lite`, `libjinja2cpp` (a C++ implementation of the Jinja2 template engine) and `jinja2cpp`
> (its Python module). I am the upstream maintainer of Jinja2C++ and agree to be listed as the maintainer.
> Windows follows the first review.

`variants-ci.yaml` stays in this repository.

### H. MSYS2

Title: `New packages: expected-lite, jinja2cpp`

> Adds `mingw-w64-expected-lite` and `mingw-w64-jinja2cpp` (a C++ implementation of the Jinja2 template
> engine). I am the upstream maintainer of Jinja2C++.

### I. PyPI

No pull request. Ruslan adds the pending publisher on pypi.org (project `jinja2cpp`, owner `jinja2cpp`,
repository `Jinja2Cpp`, workflow `python-wheels.yml`, environment `pypi`); pushing the `v2.0.0` tag then
publishes the wheels and sdist after approval.
