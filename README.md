<div align="center">
  <img width="140" alt="Jinja2Cpp logo: a shrine gate standing on two curly braces" src="docs/images/logo.svg">

# Jinja2Cpp

Python's Jinja2 templates in C++

[Documentation](https://jinja2cpp.github.io) ·
[Try it in the browser](https://jinja2cpp.github.io/playground/) ·
[Comparison](docs/comparison.md) ·
[Roadmap](docs/roadmap.md) ·
[Moving from 1.x](MIGRATION.md)

  <a href="https://github.com/jinja2cpp/Jinja2Cpp/actions/workflows/linux-build.yml"><img alt="Linux build" src="https://github.com/jinja2cpp/Jinja2Cpp/actions/workflows/linux-build.yml/badge.svg?branch=master"></a>
  <a href="https://github.com/jinja2cpp/Jinja2Cpp/actions/workflows/macos-build.yml"><img alt="macOS build" src="https://github.com/jinja2cpp/Jinja2Cpp/actions/workflows/macos-build.yml/badge.svg?branch=master"></a>
  <a href="https://github.com/jinja2cpp/Jinja2Cpp/actions/workflows/windows-build.yml"><img alt="Windows build" src="https://github.com/jinja2cpp/Jinja2Cpp/actions/workflows/windows-build.yml/badge.svg?branch=master"></a>
  <a href="https://codecov.io/gh/jinja2cpp/Jinja2Cpp"><img alt="Coverage" src="https://codecov.io/gh/jinja2cpp/Jinja2Cpp/branch/master/graph/badge.svg"></a>
  <a href="https://scorecard.dev/viewer/?uri=github.com/jinja2cpp/Jinja2Cpp"><img alt="OpenSSF Scorecard" src="https://api.scorecard.dev/projects/github.com/jinja2cpp/Jinja2Cpp/badge"></a>
  <a href="https://github.com/jinja2cpp/Jinja2Cpp/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/jinja2cpp/Jinja2Cpp"></a>
  <a href="LICENSE"><img alt="License: MPL-2.0" src="https://img.shields.io/badge/license-MPL--2.0-blue.svg"></a>

</div>

Jinja2Cpp renders [Jinja2](https://jinja.palletsprojects.com/) templates from C++17 and later, with Python Jinja2 3.1
as the reference for every result. Use it for generated code, reports, web pages and LLM chat templates.

> **2.0 is in development on `master`**, and this page describes it. The latest release is 1.3.2, with its own
> [documentation](https://jinja2cpp.github.io/1.x/).

## Why Jinja2Cpp

- **Checked against Python.** Over 4,500 test templates are compared with Python Jinja2 on every pull request, and
  [each remaining difference](docs/parity.md) is listed.
- **LLM chat templates.** The 500 most downloaded text models on Hugging Face carry 118 different chat templates, and all
  of them rendered byte for byte as in `transformers`. A weekly job repeats the check. You can also turn on
  [protection against special-token injection](docs/llm-runtimes.md).
- **Limits for untrusted templates.** Time, memory and recursion limits, a confined file loader and an optional sandbox
  policy. [The trust model](docs/security.md) says what is promised and what is not.
- **Your data as it is.** Standard containers, nlohmann/json, Boost.JSON and your own types. Narrow and wide strings.
- **Not only C++.** A [Python module](docs/python.md), a [C API](docs/building.md#from-c-and-other-languages) with a
  [Go sample](bindings/go/README.md), and a [command-line tool](docs/cli.md).

## Quick start

Add the library to your CMake project:

```cmake
include(FetchContent)
FetchContent_Declare(jinja2cpp
  GIT_REPOSITORY https://github.com/jinja2cpp/Jinja2Cpp.git
  GIT_TAG master) # a 2.x tag once released
FetchContent_MakeAvailable(jinja2cpp)
target_link_libraries(my_app PRIVATE jinja2cpp::jinja2cpp)
```

Then load a template and render it. This program:

```c++
#include <jinja2cpp/template.h>

#include <iostream>

int main()
{
    jinja2::Template tpl;
    auto loaded = tpl.Load(R"(
enum class {{ name }} {
{%- for item in items %}
    {{ item | upper }} = {{ loop.index0 }},
{%- endfor %}
};
)");
    if (!loaded)
    {
        std::cerr << loaded.error() << std::endl;
        return 1;
    }

    auto text = tpl.RenderAsString({
        { "name", "Color" },
        { "items", jinja2::ValuesList{ "red", "green", "blue" } },
    });
    if (!text)
    {
        std::cerr << text.error() << std::endl;
        return 1;
    }
    std::cout << *text << std::endl;
}
```

prints:

```
enum class Color {
    RED = 0,
    GREEN = 1,
    BLUE = 2,
};
```

`Load` and the render calls return a `jinja2::Result`, which holds either the value or an error with its place in the
template. It is `[[nodiscard]]`, so the compiler warns when a result is dropped.

## Passing values to a template

The context is a `jinja2::ValuesMap`: a map from names to `jinja2::Value`, which holds strings,
numbers, booleans, lists (`jinja2::ValuesList`) and nested maps. `jinja2::Reflect` turns a
standard container, a JSON document or a type you describe into a value the template can read:

```c++
#include <jinja2cpp/template.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/binding/nlohmann_json.h> // optional: the jinja2cpp::nlohmann_json component

jinja2::Template tpl;
auto loaded = tpl.Load("{{ user.name }} has {{ tags|length }} tags: {{ tags|join(', ') }}. "
                       "{% for k, v in config.items() %}{{ k }}={{ v }} {% endfor %}");

std::vector<std::string> tags{"a", "b"};
jinja2::ValuesMap params{
    {"user", jinja2::ValuesMap{{"name", "Ann"}, {"age", 42}}},
    {"tags", jinja2::Reflect(tags)},                     // copies tags; Reflect(std::as_const(tags)) borrows
    {"config", jinja2::Reflect(nlohmann::json{{"debug", true}})},
};
std::cout << tpl.RenderAsString(params).value() << std::endl;
// Ann has 2 tags: a, b. debug=True
```

Your own types (a `QVariantMap`, a struct) are exposed by specializing `jinja2::TypeReflection`
(see `include/jinja2cpp/reflected_value.h`) or, for objects with behaviour, by implementing
`jinja2::IHostObject` (`include/jinja2cpp/host_object.h`).

The [documentation](https://jinja2cpp.github.io/docs/usage) goes on from here: loading templates from files, inheritance,
macros, your own functions and error reporting.

## What it costs

Worth knowing before you choose it:

- **Size.** It is a compiled library and adds about 6 MB to a static program, where header-only engines that implement
  part of Jinja2 add 0.3 to 0.6 MB. A clean build takes minutes, not seconds.
- **Dependencies.** expected-lite, fmt and fast_float, downloaded at configure time or taken from your system. The core
  library needs no Boost ([docs/dependencies.md](docs/dependencies.md)).
- **License.** MPL-2.0. You can use it in closed-source products; changes to the library's own files stay open when you
  ship them ([docs/licensing.md](docs/licensing.md)).

[docs/comparison.md](docs/comparison.md) measures it against Python Jinja2, inja, minja, llama.cpp's engine, jinja.cpp,
MiniJinja and Tera: speed, parity, robustness and size, including the cases where another engine is faster.

## Supported standards and compilers

Jinja2Cpp requires C++17. C++17, C++20 and C++23 are supported and tested; C++26 is built
in CI as a forward-compatibility check. The CMake target requires `cxx_std_17` publicly, so
CMake consumers get at least C++17 automatically; others need `-std=c++17` (GCC up to 10,
Clang up to 15) or `/std:c++17` (MSVC, whose default is still C++14). Version 1.x was the
last to support C++14.

Every pull request is built and tested with:
-  Linux GCC 12 and 14, Clang 18 and 20: C++17, C++20, C++23 (C++26: GCC 14, Clang 20); GCC 15: C++17, C++23
-  macOS 15 and 26, Apple Clang: C++17, C++20, C++23
-  Windows, MSVC 2022 x64: C++17, C++20, C++23 (`/std:c++latest` until MSVC ships `/std:c++23`)

## Build and install

You need CMake 3.23 or newer, Ninja or another CMake generator, and a C++17 compiler.

```sh
git clone https://github.com/jinja2cpp/Jinja2Cpp.git
cmake -S Jinja2Cpp -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_TESTS=OFF
cmake --build build --parallel
cmake --install build --prefix <install folder>
```

Point `CMAKE_PREFIX_PATH` at the install folder and link the package:

```cmake
find_package(jinja2cpp 2 REQUIRED)
target_link_libraries(my_app PRIVATE jinja2cpp::jinja2cpp)
```

2.0 is not in any package manager yet: ConanCenter has 1.3.2, and the recipes for the others are submitted after the
release. [docs/building.md](docs/building.md) has the rest: pkg-config, Conan for the dependencies, Bazel, shared
libraries, JSON components, big integers and every build flag.

## Before you ship it

- **Threads.** A loaded template can be rendered from several threads at once. Do not call `Load` on it at the same time.
- **Memory.** Parameters are read in place, not copied. [docs/memory.md](docs/memory.md) says what is allocated, what is
  kept and how to write into your own buffer.
- **Errors.** Template errors come back as a `Result`. Running out of memory throws `std::bad_alloc`.
- **Templates from users.** The default settings are for templates you wrote yourself. For anyone else's, start with
  `UntrustedSettings()` and read [docs/security.md](docs/security.md). Report a vulnerability as
  [SECURITY.md](SECURITY.md) asks.

## Compatibility and versioning

2.x and 1.x cannot be mixed by accident: a program compiled against 1.x headers does not link with a 2.x library. Within
2.x, the shared library's version number changes whenever its ABI does; with a static library, rebuild your program after
a minor upgrade. The 1.x names that 2.0 keeps are deprecated and go away in 3.0. Details:
[docs/versioning.md](docs/versioning.md). Coming from 1.x: [MIGRATION.md](MIGRATION.md).

## Contributing and project status

Report bugs and parity differences in the [issues](https://github.com/jinja2cpp/Jinja2Cpp/issues), and see
[CONTRIBUTING.md](CONTRIBUTING.md) to build and test a change. [docs/roadmap.md](docs/roadmap.md) says what is left before
2.0, and [CHANGELOG.md](CHANGELOG.md) has the release notes.

## Acknowledgments
Thanks to **@flexferrum** for creating this library, for being one of the brightest minds in software engineering community. Rest in peace, friend.

Thanks to **@manu343726** for CMake scripts improvement, bug hunting, and fixing and conan.io packaging.

Thanks to **@martinmoene** for the perfectly implemented xxx-lite libraries.

Thanks to **@vitaut** for the amazing text formatting library.

Thanks to **@martinus** for the fast hash maps implementation.
