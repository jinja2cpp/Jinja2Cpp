# Using Jinja2C++ with Bazel

Jinja2C++ is a Bzlmod module (docs/tasks/0245). CMake is still the reference build; the Bazel build covers the library, the
nlohmann_json binding and the unit tests.

## As a dependency

Until the module is published to the Bazel Central Registry (docs/tasks/0698), take it from a checkout:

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
| `//:jinja2cpp_tests` | the unit tests, the parity corpus and the chat-template corpus |

Dependencies: `fmt`, `nlohmann_json` and `googletest` from the Registry; expected-lite and fast_float as archives with the
pins of `thirdparty/internal_deps.cmake` (`bazel/*.BUILD`). The library takes the options of a default CMake build: the
chat-template preset on, Unicode names on, parse-tree and contract checks FULL in `-c dbg` and ON otherwise. The C API, the
command-line tool, the benchmarks and the Python module have no Bazel targets yet (docs/tasks/0697).

## Developing

```sh
bazel test //...                       # the library and the tests
cd examples/bazel && bazel test //...  # the downstream example
python3 scripts/check_bazel_module.py  # the version, pins and sources agree with CMake
```

Machine-local flags (a registry mirror, a proxy) go in `user.bazelrc`, which `.bazelrc` imports and git ignores.
Changing `project(VERSION)` or a pin in `thirdparty/internal_deps.cmake` means changing `MODULE.bazel` and `BUILD.bazel` with
it; the script says which.
