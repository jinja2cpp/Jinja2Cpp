---
status: open
priority: medium
area: release
depends: [0680]
touches: [.github/workflows/conan-build.yml, cmake/public/jinja2cpp-config.cmake.in, test/package/CMakeLists.txt]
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
