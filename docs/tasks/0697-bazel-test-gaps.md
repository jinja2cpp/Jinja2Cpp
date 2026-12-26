---
status: open
priority: low
area: build
depends: [0245]
touches: [BUILD.bazel, MODULE.bazel, test/filesystem_handler_test.cpp, test/includes_test.cpp]
---
# Bazel: the test cases and targets the first module leaves out

**Problem.** The Bazel build of 0245 runs `jinja2cpp_tests` without what needs more than the library, the nlohmann_json
binding and gtest, so `bazel test //...` is green while CMake runs more:

- `FilesystemHandlerTest.RealFS_*`, the `*RFS*` caching cases and `IncludeTest.RealFileSystemNameRules` read and write
  `test_data/` in the working directory. CMake copies the directory beside the binary; in Bazel the working directory is the
  runfiles tree, where a write would reach the source file through its link. They are filtered out in `BUILD.bazel`.
- `test/big_int_test.cpp` needs the Boost.Multiprecision adapter (`bindings/boost_multiprecision`), so Boost's modules from the
  Registry.
- `test/suspendable_render_test.cpp` needs the fiber switch (`python/src/fiber`, assembly from `thirdparty/boost_context`),
  `test/allocation_failure_test.cpp` replaces the global `operator new` and is its own binary.
- The command-line tool (`tools/cli`, with yaml-cpp), the C API (`src/c_api`) and the benchmarks have no Bazel targets.
- The Parity and ChatTemplate suites run in the same binary as the rest; CMake gives them their own test names.

**Proposal.** Give the file-system cases a writable copy of `test_data` (a `genrule` that copies it and a wrapper that
`chdir`s into it, or an `--env` the tests read), add the Boost adapter and fiber targets, move the allocation tests to their own
`cc_test`, and add `jinja2cpp_c` and `jinja2cpp_cli` as `cc_library` / `cc_binary` with their pins from the Registry. Split the
suites by `--gtest_filter` the way `add_test` does. Keep `scripts/check_bazel_module.py` covering every new pin.

**Done when.** `bazel test //...` runs every test source `CMakeLists.txt` lists for a default build, and nothing in
`BUILD.bazel` filters a case out for a build reason.
