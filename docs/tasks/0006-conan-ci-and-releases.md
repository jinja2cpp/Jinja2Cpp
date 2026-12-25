---
status: in-progress
priority: high
area: release
touches: [conanfile.txt, thirdparty/thirdparty-conan-build.cmake, .github/workflows/conan-build.yml, scripts/check_conan_pins.py]
shares: [thirdparty/internal_deps.cmake]
---
# Conan package in CI and resumed releases

**Problem.** The `conan-build` dependency mode and `conanfile.txt` exist, but nothing
builds them, so they drift: the last release predates the 2024 dependency bump, the
conan pins differ from `thirdparty/internal_deps.cmake` (e.g. fmt 10.1.1 vs 12.1.0,
variant-lite 2.0.0 vs 3.0.0, Boost 1.85 vs 1.90), and `thirdparty-conan-build.cmake` had a
bug no build would let pass (the Boost.JSON component variable was misspelt; fixed in
PR #291). In conan mode the rapid bindings link a target name only internal mode defines
(`RapidJson`), and nlohmann bindings are only found when tests are on. Users who consume Jinja2C++ through a package
manager get an old version.

**Proposal.**
1. CI job (`.github/workflows/conan-build.yml`, PR #291; ConanCenter is not reachable
   from the cloud sandbox, so CI is the first place it runs): `conan install` + configure with `-DJINJA2CPP_DEPS_MODE=conan-build` + build +
   tests, so the mode stays working.
2. Fix rapid/nlohmann bindings in conan mode and add them to the job.
3. Keep `conanfile.txt` versions aligned with `internal_deps.cmake` (one check script).
   ConanCenter lags upstream, so the check must allow "newest version ConanCenter has":
   after the October 2026 bump internal mode uses Boost 1.92.0 and expected-lite 0.10.0
   while ConanCenter tops out at Boost 1.91.0 and expected-lite 0.9.0.
4. Release process: tag, changelog, update the ConanCenter recipe and vcpkg port.

**Done when.** The Conan CI job is green and a new release is published to ConanCenter.

**2.0 release acceptance (0221).** Building Jinja2Cpp with dependencies resolved by
Conan is not the same as creating and consuming its release package. Validate the
updated recipe with a separate installed-package consumer and record the recipe PR,
candidate version and publication status. Cover advertised static/shared and JSON
binding choices with a representative matrix; the current CI job exercises the
default Boost binding and static linkage only. Implement the planned pin-alignment
check, including explicit allowances for ConanCenter's available versions.

Coordinate source-archive checks with 0225 and license metadata/notices with 0226.
Confirm whether a maintained vcpkg port exists before promising its update; record
the supported package-manager routes in 0227. A PR submission or locally created
package does not satisfy the published-package part of Done when.

**Progress (2026-12-25, batch 28 B).**
- Pin alignment: `scripts/check_conan_pins.py` compares `conanfile.txt` with the internal-mode
  pins (`internal_deps.cmake`, `thirdparty-internal.cmake`). A difference needs an entry in its
  `CONANCENTER_NEWEST` table, which must equal the pin and lie below the internal version; an entry
  whose package is aligned again fails as stale. It runs offline in `format-check.yml` (job `sbom`,
  unit tests in `test/release/test_check_conan_pins.py`) and, weekly and on demand, with
  `--online` in `conan-pins-online.yml` (0690), which asks ConanCenter for the newest versions; a
  red run becomes a `nightly-red` issue. `conan-build.yml` runs the offline check only. The `--online`
  path has not run in the cloud sandbox: ConanCenter is blocked there.
- Installed-package consumer: the `Installed package` step (`test/package/check_package.cmake`,
  the consumer built through the Conan toolchain) exists since 0068; the job is now a matrix of
  static and shared linkage with the nlohmann_json component, and static linkage with
  nlohmann_json and boost_json (compiled Boost, `-o boost/*:header_only=False`). The matrix has
  not run yet; its first run is the PR's CI.
- Found: a pkg-config consumer of the shared Conan package cannot find expected-lite (0680); the shared row passes the include path meanwhile.
- Still open: the 2.0 recipe PR and its publication (postponed past the RC, docs/release-2.0.md
  section 5), the recipe's license (0397), and a vcpkg port (none exists, docs/project-support.md).
