---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1169
priority: medium
area: release
depends: [0680]
touches: [.github/workflows/conan-build.yml, cmake/public/jinja2cpp-config.cmake.in, test/package/CMakeLists.txt, test/package/check_package.cmake]
---
# Conan rows: the CMake consumers of the installed package do not see expected-lite either

**Problem.** Found while removing the `CPLUS_INCLUDE_PATH` workaround of 0680 from `conan-build.yml` (PR #1160). Without
it all three rows fail in the `Installed package` step, and not only `consumer_pc`: `consumer`, `consumer_compat` and the
component consumers (CMake, `find_package(jinja2cpp)`) die on `fatal error: nonstd/expected.hpp: No such file or
directory` (logs of run 160364153457). The exported `jinja2cpp::jinja2cpp` lists `nonstd::expected-lite` in
`INTERFACE_LINK_LIBRARIES`, and the consumer's configure prints `Conan: Component target declared
'nonstd::expected-lite'`, yet the compile line has no include path for it. The workaround, which applied to every row, hid
this. 0680's statement that the CMake package is fine for conan-build does not hold.

**Proposal.** Inspect the consumer's `nonstd::expected-lite` target in a Conan run (`get_target_property` on
`INTERFACE_INCLUDE_DIRECTORIES` and the Conan generator's per-config data for expected-lite 0.9.0; the consumer is built
with `--config Release`) and find why its include directory is empty: a CMakeDeps component target, the config it was
generated for, or the consumer's toolchain. Then drop the workaround.

**Done when.** The `Installed package` step of the three Conan rows passes without `CPLUS_INCLUDE_PATH`.

**Resolution.** Not a CMakeDeps problem: the consumer's `nonstd::expected-lite` target was right (its include directory
is `$<$<CONFIG:Release>:...>`, and a local Conan simulation with the ConanCenter recipe builds consumers fine). CMake's
compiler detection in the consumer reported expected-lite's Conan directory as a compiler default
(`CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES`, so CMake drops it from `-isystem`). Detection ran through ccache
(`CMAKE_CXX_COMPILER_LAUNCHER=ccache` from the job's environment), and ccache replayed the `-v` output of an earlier run
that had `CPLUS_INCLUDE_PATH` set, which was the 0680 workaround itself: the workaround poisoned the cache that kept
hiding the real fix. `test/package/check_package.cmake` now unsets the launcher variables before it configures a
consumer (an empty `-DCMAKE_CXX_COMPILER_LAUNCHER=` is not enough: detection reads the environment first), and the
workaround is gone from `conan-build.yml`. Checked by `conan-build` dispatched on the branch: all three rows pass.
Trap for later: a package consumer must not configure through ccache; the compiler-detection entry survives in the
shared cache across runs.
