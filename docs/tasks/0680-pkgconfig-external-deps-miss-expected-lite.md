---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1169
priority: medium
area: release
depends: []
touches: [CMakeLists.txt, jinja2cpp.pc.in, test/package/CMakeLists.txt]
---
# jinja2cpp.pc of an external-deps build does not find expected-lite

**Problem.** Found by the shared row of the `conan-build` matrix (task 0006, PR #1139). The public header
`jinja2cpp/template.h` includes `nonstd/expected.hpp`. In the internal deps mode the package carries it; in `conan-build`
(and `external`) mode it does not, and `jinja2cpp.pc` has neither `Requires: expected-lite` nor an include path for it
(`Requires.private` names fmt in internal mode only). A pkg-config consumer of such a package fails to compile with
`fatal error: nonstd/expected.hpp: No such file or directory` unless it adds the include path itself. The CMake package
(`find_package(jinja2cpp)`) is fine: its config finds expected-lite. The static Conan row skips the pkg-config consumer
(`test/package/CMakeLists.txt`: external modes only check it for a shared build), so only the shared row met it.

**Proposal.** Decide the pkg-config route for external deps modes: either `Requires: expected-lite` in `jinja2cpp.pc`
(the `.pc` name differs between Conan's PkgConfigDeps, distribution packages and a source install, so the name has to
come from the mode or an option), or document that a pkg-config consumer supplies the include path and keep the check
doing so. Then drop the `CPLUS_INCLUDE_PATH` workaround from the shared row of `.github/workflows/conan-build.yml`.

**Done when.** A pkg-config consumer of an installed external-deps build, shared or static, compiles with
`pkg-config --cflags jinja2cpp` plus what the docs say, and the Conan shared row needs no extra environment.

**Resolution.** In the external deps modes `jinja2cpp.pc` adds the include directory expected-lite was found in to
`Cflags` (skipped when it is a compiler default such as `/usr/include`), and `-DJINJA2CPP_PC_EXPECTED_LITE_MODULE=<name>`
makes it `Requires: <name>` instead, for a distribution whose expected-lite ships a `.pc` (the name differs between
Conan's PkgConfigDeps, distributions and a source install, so it is an option and not a guess). The `CPLUS_INCLUDE_PATH`
workaround stays in `conan-build.yml`: removing it turned all three Conan rows red because the CMake consumers lack the
include path too (0695), so the Conan row cannot show this fix yet; it was checked locally in `external` mode (a `pkg-config
--cflags jinja2cpp` consumer compiles, a plain `-I<prefix>/include` one does not). Not changed: the static external rows still skip the
pkg-config consumer, since `Requires.private` names fmt in the internal mode only.

**Second resolution (0695).** The `Cflags` code skipped every include directory starting with `$<`, which is how
Conan's CMakeDeps writes it (`$<$<CONFIG:Release>:/path>`), so a Conan build got no `-I` for expected-lite. The per-config
wrapper is now unwrapped. The `CPLUS_INCLUDE_PATH` workaround is gone from `conan-build.yml`; the shared Conan row builds
`consumer_pc` from `pkg-config --cflags jinja2cpp` alone. Still not covered: the static external rows skip the pkg-config
consumer (`Requires.private` names fmt in the internal mode only).
