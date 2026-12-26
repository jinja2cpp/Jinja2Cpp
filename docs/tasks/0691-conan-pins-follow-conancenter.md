---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1160
priority: medium
area: ci
depends: [0690]
touches: [conanfile.txt, README.md, THIRD-PARTY-NOTICES.txt, docs/dependencies.md, .github/workflows/bindings.yml, .github/workflows/linux-build.yml, .github/workflows/conan-build.yml, scripts/check_conan_pins.py, thirdparty/internal_deps.cmake, thirdparty/thirdparty-internal.cmake, thirdparty/CMakeLists.txt, thirdparty/boost_context/, sbom/components.json]
---
# Move the pins ConanCenter is ahead on: fmt 12.2.1, fast_float 9.0.1, Boost 1.93.0

**Problem.** 0690 made the `--online` pin check weekly but left the three pins it named where they were, so
`conan-pins-online.yml` stayed red: ConanCenter has boost 1.93.0 (the allowance said 1.91.0, internal mode 1.92.0),
fast_float 9.0.1 (8.2.10 pinned) and fmt 12.2.1 (12.2.0 pinned).

**Resolution.** Internal mode follows ConanCenter, so both modes use one version and no allowance is needed.
`thirdparty/internal_deps.cmake` (fmt, fast_float), `thirdparty/thirdparty-internal.cmake` and
`thirdparty/CMakeLists.txt` (the Boost release archive and the two standalone Multiprecision/Config archives) carry
the new versions and `URL_HASH` values (GitHub archives by `git archive | gzip -n -6`, the Boost release asset
by download); `conanfile.txt`, `sbom/components.json` and its generated documents, `THIRD-PARTY-NOTICES.txt`,
`docs/dependencies.md` and the two CI jobs that clone fmt and fast_float by tag move with them. The Boost allowance
is deleted from `scripts/check_conan_pins.py` (only expected-lite 0.9.0 remains), and the vendored `libs/context`
assembly (`thirdparty/boost_context/`) is copied again from 1.93.0: three of the eight files changed, all arm64.

**Limits.** The arm64 assembly and the `boost_json` and `bigint=boost` rows were checked by CI, not locally.
