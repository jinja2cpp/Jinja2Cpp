# Using Jinja2Cpp with Bazel

Jinja2Cpp is a Bzlmod module (docs/tasks/0245, 0697). CMake is still the reference build; the Bazel build covers the library, the
bindings, the C API, the command-line tool and the tests.

## As a dependency

Until the module is published to the Bazel Central Registry (docs/tasks/0698; templates in `.bcr/`), take it from a checkout:

```starlark
# MODULE.bazel
bazel_dep(name = "jinja2cpp", version = "2.0.0")
local_path_override(module_name = "jinja2cpp", path = "../Jinja2Cpp")   # or git_override(...)
```

```starlark
# BUILD.bazel
cc_binary(
    name = "app",
    srcs = ["app.cpp"],
    deps = ["@jinja2cpp", "@jinja2cpp//:nlohmann_json"],   # the binding only if you use it
)
```

`examples/bazel` is a complete consumer; CI builds it. Set the language standard in your `.bazelrc`
(`build --cxxopt=-std=c++17`, or `/std:c++17` on Windows): the library needs C++17 at least.

## What the module builds

| Target | Contents |
|---|---|
| `@jinja2cpp` (`//:jinja2cpp`) | the library, with `jinja2cpp/version.h` and `features.h` generated from `cmake/*.h.in` |
| `@jinja2cpp//:nlohmann_json` | the header-only JSON binding (`jinja2cpp/binding/nlohmann_json.h`) |
| `@jinja2cpp//:boost_multiprecision` | the header-only Boost.Multiprecision adapter (`jinja2cpp/big_int/boost_cpp_int.h`), with `boost.multiprecision` from the Registry |
| `@jinja2cpp//:c_api` | the C API (`jinja2cpp/c/jinja2cpp_c.h`) as a static library; `//:libjinja2cpp_c.so` is the shared library with the exports the header declares and nothing else (not on Windows) |
| `//:jinja2cpp_cli` | the `jinja2cpp` command-line tool (`docs/cli.md`), with `yaml-cpp` from the Registry |
| `//:jinja2cpp_tests`, `//:jinja2cpp_parity`, `//:jinja2cpp_chat_templates` | the unit tests, the parity corpus and the chat-template corpus, named as CMake's `add_test` names them (one set of objects) |
| `//:fs_tests` | the file-system cases that write `test_data`: they run from a writable copy of it |
| `//:alloc_tests`, `//:alloc_tests_exhausted`, `//:c_api_alloc_test*` | the allocation-failure sweeps, each a binary of its own (they replace `operator new`) |
| `//:c_api_test` | the C API's program in plain C89 |

Dependencies: `fmt`, `nlohmann_json`, `yaml-cpp`, `boost.multiprecision` and `googletest` from the Registry; expected-lite and fast_float as archives with the
pins of `thirdparty/internal_deps.cmake` (`bazel/*.BUILD`). The library takes the options of a default CMake build: the
chat-template preset on, Unicode names on, parse-tree and contract checks FULL in `-c dbg` and ON otherwise. The test sources are every
`test/*.cpp` that CMake lists (`scripts/check_bazel_module.py` checks that the two agree), run on the same cases as `ctest`
except the CMake scripts that inspect the built artifacts (`jinja2cpp_c_api_symbols`, the ABI and migration checks) and the
CLI's `--version` smoke test. The benchmarks and the Python module have no Bazel targets.

## Developing

```sh
bazel test //...                       # the library and the tests
cd examples/bazel && bazel test //...  # the downstream example
python3 scripts/check_bazel_module.py  # the version, pins and sources agree with CMake
```

Machine-local flags (a registry mirror, a proxy) go in `user.bazelrc`, which `.bazelrc` imports and git ignores.
Changing `project(VERSION)` or a pin in `thirdparty/internal_deps.cmake` means changing `MODULE.bazel` and `BUILD.bazel` with
it; the script says which.
