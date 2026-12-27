---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1174
priority: low
area: build
depends: [0245]
touches: [BUILD.bazel, MODULE.bazel, test/bazel_writable_cwd_main.cpp, docs/bazel.md, scripts/check_bazel_module.py, sbom/components.json, .github/workflows/bazel.yml]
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

**Result.** Done in batch 31 T. The file-system cases run in `//:fs_tests` from a writable copy of `test_data`; `big_int_test` and
`suspendable_render_test` are in the main suites (`boost.multiprecision` from the Registry, the fiber switch as `//:fiber`);
`//:alloc_tests*` and `//:c_api_alloc_test*` are their own binaries; `//:c_api`, `//:libjinja2cpp_c.so`, `//:jinja2cpp_cli` and
`//:boost_multiprecision` are the new targets; the suites carry CMake's names. Left out on purpose: the benchmarks (they need
Google Benchmark and the Python reference driver), the Python module, and the CMake scripts that inspect built artifacts
(`jinja2cpp_c_api_symbols`, ABI, migration, `jinja2cpp_cli_binary`). `scripts/check_bazel_module.py` covers the yaml-cpp and
boost.multiprecision pins and that every `test/*.cpp` is a CMake test source too.
