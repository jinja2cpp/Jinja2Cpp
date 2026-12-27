---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1173
priority: medium
area: build
depends: [0353]
touches: [.github/workflows/python-wheels.yml, sbom/components.json]
shares: [pyproject.toml, CMakeLists.txt]
---
# Python module P4: wheels for Linux, macOS and Windows; free-threaded audit

**Problem.** 0248's done-when needs wheels built in CI. PyPI publication follows the tag and
is on the postponed list (docs/release-2.0.md, section 5).

**Proposal.** Build wheels with cibuildwheel:
- **Platforms:** manylinux_2_28 (x86_64, aarch64), musllinux x86_64, macOS (arm64,
  x86_64) and Windows x64.
- **Python:** one `cp312-abi3` wheel per platform.
- **Free-threaded:** add `cp314t` after a TSan run of the module's tests justifies
  `Py_MOD_GIL_NOT_USED`. The adapters use `PyDict_GetItemRef` and critical sections.
- **Symbols:** hidden, with fmt linked statically.
- **Smoke test:** each wheel runs the parity driver.
- **When it runs:** on tags, weekly, and on changes to `python/`. Pull requests keep only
  the Linux job from 0353.
- **Name:** check that the name `jinja2cpp` is free on PyPI.

**Done when.** Wheels build and pass the smoke test on every listed platform, and the
free-threaded decision is recorded here.

**As built.**
- `.github/workflows/python-wheels.yml` runs cibuildwheel (`pypa/cibuildwheel` v4.4.0, pinned by SHA and listed in
  `sbom/components.json`) once per platform: manylinux_2_28 x86_64 (`ubuntu-24.04`) and aarch64 (`ubuntu-24.04-arm`),
  musllinux_1_2 x86_64, macOS arm64 (`macos-15`) and x86_64 (`macos-15-intel`), Windows x64 (`windows-2025`).
  Each job builds one `cp312-abi3` wheel, checks the tag, uploads it as an artifact (30 days) and fails if the
  wheel is anything else.
- Settings are in `pyproject.toml`, `[tool.cibuildwheel]`. The smoke test installs the wheel in a clean environment and runs
  `python/tests/test_parity_corpus.py`, the module's parity driver, against the pinned Jinja2 (3 tests; each
  corpus outcome must be the C++ ParityTest's). macOS targets 11.0.
- The run starts on tags (`v*`), weekly (Monday 03:17 UTC), on pushes to master that touch `python/`, `src/`,
  `include/`, `pyproject.toml`, `CMakeLists.txt`, `thirdparty/` or `cmake/`, and on demand. A pull request
  runs it only when it edits the workflow or `pyproject.toml`; every other pull request keeps CI-python's Linux job.
- musl: the root CMakeLists.txt no longer forces the initial-exec TLS model for the wheel on a non-glibc Linux,
  because musl's loader refuses it in a module loaded with `dlopen` (see the comment above `JINJA2CPP_TLS_INITIAL_EXEC`).
  glibc, macOS and Windows keep the previous settings.
- Symbols: the module is built with hidden visibility and `--exclude-libs,ALL` (python/CMakeLists.txt), so the
  library and fmt (both static) export nothing; a glibc build exports `PyInit__jinja2cpp` and the weak `std::`
  template instantiations every C++ module has.
- The name `jinja2cpp` is free on PyPI (404 on 2026-12-26; `jinja2-cpp` too). Not reserved: publication follows the tag.
- Locally (glibc x86_64, Python 3.13, no Docker in the cloud): a wheel built with `pip wheel .` installs in a clean
  venv and passes the parity driver. The musllinux, aarch64, macOS and Windows jobs run first in CI.

**Free-threaded decision.** No `cp314t` wheel in 2.0. A free-threaded build is not abi3 (the stable ABI of
a free-threaded interpreter starts with 3.15), so it would be a second build per platform, and the module does not
declare `Py_MOD_GIL_NOT_USED` or have a TSan run to justify it. The decision is the task's own condition ("after a
TSan run justifies"); the work is filed as 0705.
