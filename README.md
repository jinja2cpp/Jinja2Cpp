<div align="center"><img width="200" src="https://avatars0.githubusercontent.com/u/49841676?s=200&v=4"></div>

# Jinja2С++

[![Language](https://img.shields.io/badge/language-C++-blue.svg)](https://isocpp.org/)
[![Standard](https://img.shields.io/badge/c%2B%2B-17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B#Standardization)
[![Standard](https://img.shields.io/badge/c%2B%2B-20-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B#Standardization)
[![Standard](https://img.shields.io/badge/c%2B%2B-23-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B#Standardization)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/jinja2cpp/Jinja2Cpp/badge)](https://scorecard.dev/viewer/?uri=github.com/jinja2cpp/Jinja2Cpp)
[![Coverage Status](https://codecov.io/gh/jinja2cpp/Jinja2Cpp/branch/master/graph/badge.svg)](https://codecov.io/gh/jinja2cpp/Jinja2Cpp)
[![Github Releases](https://img.shields.io/github/release/jinja2cpp/Jinja2Cpp/all.svg)](https://github.com/jinja2cpp/Jinja2Cpp/releases)
[![Github Issues](https://img.shields.io/github/issues/jinja2cpp/Jinja2Cpp.svg)](http://github.com/jinja2cpp/Jinja2Cpp/issues)
[![GitHub License](https://img.shields.io/badge/license-Mozilla-blue.svg)](https://raw.githubusercontent.com/jinja2cpp/Jinja2Cpp/master/LICENSE)
[![Gitter Chat](https://badges.gitter.im/Join%20Chat.svg)](https://gitter.im/Jinja2Cpp/Lobby)

C++ implementation of the Jinja2 Python template engine. This library brings support of powerful Jinja2 template features into the C++ world, reports  dynamic HTML pages and source code generation.

## Introduction

Main features of Jinja2C++:
-  Easy-to-use public interface. Just load templates and render them.
-  Behaves like Python [Jinja2](https://jinja.palletsprojects.com/) 3.1 ([differences](docs/parity.md))
-  Full support of narrow- and wide-character strings both for templates and parameters.
-  Built-in reflection for the common C++ types, nlohmann JSON and Boost.JSON.
-  Powerful full-featured Jinja2 expressions with filtering (via '|' operator) and 'if'-expressions.
-  Control statements (`set`, `for`, `if`, `filter`, `do`, `with`).
-  Templates extension, including and importing
-  Macros
-  Rich error reporting.
-  Shared template environment with templates cache support

For instance, this simple code:

```c++
#include <jinja2cpp/template.h>

#include <iostream>
#include <string>

int main()
{
    std::string source = R"(
{{ ("Hello", 'world') | join }}!!!
{{ ("Hello", 'world') | join(', ') }}!!!
{{ ("Hello", 'world') | join(d = '; ') }}!!!
{{ ("Hello", 'world') | join(d = '; ') | lower }}!!!
)";

    jinja2::Template tpl;
    if (auto loaded = tpl.Load(source); !loaded)
    {
        std::cerr << loaded.error() << std::endl;
        return 1;
    }
    std::cout << tpl.RenderAsString({}).value();
}
```

prints:

```
Helloworld!!!
Hello, world!!!
Hello; world!!!
hello; world!!!
```

## Getting started

To use Jinja2C++ in your project, build and install it and link `jinja2cpp::jinja2cpp`
([Build and install](#build-and-install)), or add its source tree to your CMake build
([From source with CMake](#from-source-with-cmake)). Coming from 1.x: [MIGRATION.md](MIGRATION.md).

Usage of Jinja2C++ in the code is pretty simple:
1.  Declare the jinja2::Template object:

```c++
jinja2::Template tpl;
```

2.  Populate it with template:

```c++
auto loaded = tpl.Load("{{ 'Hello World' }}!!!");
```

`Load` and `Render` return a `jinja2::Result` that holds the error when they fail, and
they are `[[nodiscard]]`: check the result (`if (!loaded) std::cerr << loaded.error();`)
rather than drop it.

3.  Render the template:

```c++
std::cout << tpl.RenderAsString({}).value() << std::endl;
```

and get:

`
Hello World!!!
`

That's all!

### Passing values to a template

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

More detailed examples and features description can be found in the documentation: [https://jinja2cpp.github.io/docs/usage](https://jinja2cpp.github.io/docs/usage)

## Roadmap
What 2.0 brings, what is left before it is tagged and what comes after: [docs/roadmap.md](docs/roadmap.md).

## Current Jinja2 support
Jinja2C++ aims to render what Python Jinja2 renders, and to reject what it rejects: Python Jinja2
3.1 is the oracle. A differential corpus of over 4000 templates (`test/parity/`) is rendered by
both engines on every pull request; [docs/parity.md](docs/parity.md) has the area-by-area
summary and lists each remaining difference with the task that closes it. Statements, filters,
tests, globals, macros and `call` blocks, template inheritance, `include` and `import`,
autoescape, the sandbox, i18n and the loop and namespace objects are covered. A few filters
exist only in Jinja2C++ ([docs/cpp-only-filters.md](docs/cpp-only-filters.md)).

[docs/comparison.md](docs/comparison.md) sets Jinja2C++ against Python Jinja2, inja, minja, llama.cpp's
engine, jinja.cpp, MiniJinja and Tera: Load and Render time per case, how many corpus cases each
renders as Python does, crashes and hangs under AddressSanitizer, and special-token injection through
chat templates. It is generated by `bench/report.py`, lists the cases where another engine is faster,
and is regenerated for each release.

[jinja2cpp.github.io](https://jinja2cpp.github.io) documents 2.x, with examples its CI compiles
and runs against this repository, and keeps the 1.x documentation under
[/1.x/](https://jinja2cpp.github.io/1.x/). This README, [MIGRATION.md](MIGRATION.md) and
[docs/](docs/) stay the reference ([docs/project-support.md](docs/project-support.md)).

## Supported standards and compilers
Jinja2C++ requires C++17. C++17, C++20 and C++23 are supported and tested; C++26 is built
in CI as a forward-compatibility check. The CMake target requires `cxx_std_17` publicly, so
CMake consumers get at least C++17 automatically; others need `-std=c++17` (GCC up to 10,
Clang up to 15) or `/std:c++17` (MSVC, whose default is still C++14). Version 1.x was the
last to support C++14.

Every pull request is built and tested with:
-  Linux GCC 12 and 14, Clang 18 and 20: C++17, C++20, C++23 (C++26: GCC 14, Clang 20)
-  macOS 15 and 26, Apple Clang: C++17, C++20, C++23
-  Windows, MSVC 2022 x64: C++17, C++20, C++23 (`/std:c++latest` until MSVC ships `/std:c++23`)

### Build status

| Platform | Status  |
|---------|---------:|
| Linux | [![](https://github.com/jinja2cpp/Jinja2Cpp/workflows/CI-linux-build/badge.svg)](https://github.com/jinja2cpp/Jinja2Cpp/actions?query=workflow%3ACI-linux-build) |
| macOS | [![](https://github.com/jinja2cpp/Jinja2Cpp/workflows/CI-macos-build/badge.svg)](https://github.com/jinja2cpp/Jinja2Cpp/actions?query=workflow%3ACI-macos-build) |
| Windows | [![](https://github.com/jinja2cpp/Jinja2Cpp/workflows/CI-windows-build/badge.svg)](https://github.com/jinja2cpp/Jinja2Cpp/actions?query=workflow%3ACI-windows-build) |

## Build and install
Jinja2C++ has three external dependencies:
-  `nonstd::expected-lite` [https://github.com/nonstd-lite/expected-lite](https://github.com/nonstd-lite/expected-lite)
-  `fmtlib::fmt` [https://github.com/fmtlib/fmt](https://github.com/fmtlib/fmt)
-  `fast_float` [https://github.com/fastfloat/fast_float](https://github.com/fastfloat/fast_float) (header-only, used at build time only)

Boost is used only by opt-in pieces: Boost.Multiprecision (with Boost.Config) for
`-DJINJA2CPP_WITH_BIGINT=boost` and the `jinja2cpp/big_int/boost_cpp_int.h` adapter, and
Boost.JSON for the `jinja2cpp/binding/boost_json.h` binding. The tests fetch what they check;
the library links no Boost and its core package never asks for it.

The JSON bindings and the big-integer adapter are header-only components of the package, each
bringing its own library (`find_package(jinja2cpp COMPONENTS nlohmann_json)` and
`jinja2cpp::nlohmann_json`, or `pkg-config jinja2cpp-nlohmann_json`); also `boost_json` and
`boost_multiprecision`. Every component is installed; see [MIGRATION.md](MIGRATION.md).

Why each dependency is needed, which are optional, and the CycloneDX and SPDX SBOMs installed with
the package: [docs/dependencies.md](docs/dependencies.md).

To build and install Jinja2C++ you need CMake 3.23 or newer, Ninja (or another CMake
generator) and a C++17 compiler; see [Supported standards and compilers](#supported-standards-and-compilers).

```sh
git clone https://github.com/jinja2cpp/Jinja2Cpp.git
cmake -S Jinja2Cpp -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_TESTS=OFF
cmake --build build --parallel
cmake --install build --prefix <install folder>
```

The default `internal` dependencies mode downloads the pinned expected-lite, fmt and
fast_float and installs fmt and expected-lite next to the library; `-DJINJA2CPP_DEPS_MODE=external`
takes them from `CMAKE_PREFIX_PATH` instead (see [Additional CMake build flags](#additional-cmake-build-flags)).
Leave out `-DJINJA2CPP_BUILD_TESTS=OFF` to build and run the tests (`ctest --test-dir build`),
which also fetches GoogleTest and nlohmann/json. A release source archive builds the same way
without Git; `scripts/check_release_artifact.py` checks that (docs/tasks/0225).

The install contains the license (MPL-2.0) and the notices of the third-party code the library
carries in `share/doc/Jinja2Cpp/` ([docs/licensing.md](docs/licensing.md)).

Moving from 1.x: [MIGRATION.md](MIGRATION.md) lists every change and `scripts/jinja2cpp_migrate.py`
renames the deprecated 1.x names in your code.

### Using the installed library

The install carries a CMake package and a pkg-config file. With CMake, point
`CMAKE_PREFIX_PATH` (or `jinja2cpp_DIR`) at the install folder and link the namespaced
target:

```cmake
find_package(jinja2cpp 2 REQUIRED)
target_link_libraries(my_app PRIVATE jinja2cpp::jinja2cpp)
```

The target carries everything the library was built with: the include directories, the
C++17 floor, `JINJA2CPP_LINK_AS_SHARED` for a shared build, the `expected-lite` selection
and, for a static build, the library it depends on (fmt, installed next to it in the
default internal dependencies mode). The un-namespaced `jinja2cpp` target of
1.x still works. The install layout changed in 2.0: the package lives in
`lib/cmake/jinja2cpp` (was `lib/jinja2cpp`), the static library in `lib` (was
`lib/static`) and `jinja2cpp.pc` in `lib/pkgconfig` (was `share/pkgconfig`). Without CMake, use `pkg-config --cflags --libs jinja2cpp`
(`--static` for a static build).
In the external dependency modes the file adds the include directory of expected-lite (whose header the public headers include) to the flags, or requires the module named by `-DJINJA2CPP_PC_EXPECTED_LITE_MODULE`.

### Command-line tool
`jinja2cpp render page.j2 --data data.json -o page.html` renders a template from the shell, and
`jinja2cpp check templates/*.j2 --format json` lints templates (syntax errors with locations,
unknown filters, undeclared variables). Binaries are attached to each release; see [docs/cli.md](docs/cli.md).

### From C and other languages
`-DJINJA2CPP_BUILD_C_API=ON` also builds and installs a C API: the header `jinja2cpp/c/jinja2cpp_c.h` (C89, opaque
handles, JSON for data and for the arguments of callbacks) and the shared library `jinja2cpp_c`, which carries its own copy
of the engine and exports nothing else, so its ABI has a version of its own. Link the component `jinja2cpp::c`
(`find_package(jinja2cpp REQUIRED COMPONENTS c)`) or take the flags from `pkg-config jinja2cpp-c`.
[bindings/go](bindings/go/README.md) is a sample binding for Go.

### Compatibility and versioning

- **Names.** The 1.x names that 2.0 could keep still compile, marked `[[deprecated]]`;
  they are removed in 3.0.
- **ABI across majors.** Everything is declared in `jinja2::v2`, an inline namespace: you
  keep writing `jinja2::Value`, but the major version is part of every mangled name, so a
  program compiled against 1.x headers fails to link with a 2.x library (static or shared)
  instead of misbehaving at run time. Never spell `v2` yourself. To declare Jinja2C++ types
  without their definitions, include `<jinja2cpp/fwd.h>`: a hand-written
  `namespace jinja2 { class Value; }` declares a different, undefined class and makes later
  uses ambiguous. `<jinja2cpp/jinja2cpp.h>` includes the whole API except the JSON bindings.
  If your code says `using namespace jinja2;` and has its own namespace-scope `v2`, qualify
  one of them. Specialise the extension points inside `namespace jinja2 { ... }` or with their
  qualified name (`template<> struct jinja2::Reflector<MyType>`). A 1.x-style
  `detail::Reflector` specialisation must use the qualified form
  (`template<> struct jinja2::detail::Reflector<MyType>`): MSVC does not look through the
  inline namespace when `namespace detail` is reopened inside `namespace jinja2`, and declares
  a second `jinja2::detail` instead.
- **ABI within 2.x.** The shared library's SONAME carries the ABI version
  (`libjinja2cpp.so.2`, `libjinja2cpp.2.dylib`). It is bumped by any release that changes the
  layout of a type you allocate (a `Settings` field, a `Value` alternative) or the signature
  of an exported function, so a shared consumer is never loaded against an incompatible
  library. A static consumer has no such guard and rebuilds after a minor upgrade; patch
  releases keep the ABI.

### Memory and threads

- **Allocation.** Jinja2C++ allocates with the global `operator new` and takes no allocator or memory resource in
  2.0. Replacing `operator new` routes or caps those allocations. One exception: destroying a deeply nested value keeps
  its pending work in a small buffer grown with `std::realloc`, which a replaced `operator new` does not see (it exists
  so that a destructor never throws).
- **What is kept where.** `Template::Load` copies the source, builds the parse tree and frees the parser's transient
  memory before it returns; a template keeps its source and tree (1.4 to 30 times its source, see
  [bench/README.md](bench/README.md)), and a failed `Load` keeps the template loaded before. `TemplateEnv` keeps up to
  `Settings::cacheSize` parsed templates, its globals, filters and tests, and drops them when destroyed. A render
  allocates for the values the template creates and frees them before it returns; the params you pass are read in place,
  not copied. The builtin globals and filter tables are built on first use and live until exit.
- **Output.** `RenderAsString` allocates its result. `RenderTo(std::string&)` appends and allocates only when the string
  lacks capacity; on an error it is cut back to its size at the call. `RenderTo(sink)` never holds the output, and chunks
  already written stay written. `ContainerSink` appends to any container with `append` or `insert` (`std::string`,
  `std::vector`, `fmt::memory_buffer`) without exposing its library in a signature. The sink must outlive the `RenderTo`
  call. `Render(std::ostream&)` holds the whole output and writes it only on success.

```c++
std::string out;
auto appended = tpl.RenderTo(out, params);   // appends to out

std::vector<char> bytes;
jinja2::ContainerSink sink(bytes);           // any container with append() or insert()
auto streamed = tpl.RenderTo(sink, params);  // sink must outlive this call

jinja2::ReleaseThreadCaches();               // e.g. before an idle pool thread parks
```

- **Per thread.** A thread that renders keeps reusable frames, parameter tables, an escape buffer and the globals of the
  last environment it rendered with, which keeps them alive after that `TemplateEnv` is destroyed.
  `jinja2::ReleaseThreadCaches()` frees them on the calling thread, for example before an idle pool thread parks or a
  plugin is unloaded. It returns `false`, freeing nothing, while a render runs on that thread.
- **Out of memory and budgets.** A failed allocation throws `std::bad_alloc` out of the call that hit it, and means only
  that the system is out of memory. If your own code enforces a budget (in a callable, a sink or your allocator), signal
  it by throwing `jinja2::Exception` with `ErrorCode::ResourceLimitExceeded`: the call returns it as a `Result` error,
  like the library's own limits. The template, the environment and your output string stay usable; a template that asks
  for an absurd size (`'x' * 10**12`) fails earlier, as a `Result` error.
- **Untrusted templates.** Set `Settings::Limits` (`UntrustedLimits()`) to bound what a template can ask for; see
  [docs/security.md](docs/security.md).
- **Known limits.** When memory stays exhausted, the reference cycles of a failed render leak, and a failed
  `list.sort()` on a module's list handed to the host may leave the list empty.

The full contract is section 3.9 of [docs/api-2.0.md](docs/api-2.0.md).

### Usage with conan.io dependency manager

ConanCenter's `jinja2cpp` package is 1.3.2 at most; a 2.0 package is not published yet
(docs/tasks/0006), and its recipe declares the wrong license (MIT; Jinja2C++ is MPL-2.0, see
[docs/licensing.md](docs/licensing.md)). Until then, Conan 2 can provide Jinja2C++'s
dependencies while you build it from source, as the `conan-build` CI job does:

```sh
conan profile detect   # once, if there is no default profile
conan install . -of .conan --build=missing -s compiler.cppstd=17 -s build_type=Release
cmake -S . -B build-conan -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=.conan/conan_toolchain.cmake -DJINJA2CPP_DEPS_MODE=conan-build
cmake --build build-conan --parallel
cmake --install build-conan --prefix <install folder>
```

Then use the install as in [Using the installed library](#using-the-installed-library).

### Usage with Bazel

Jinja2C++ is a Bzlmod module (`MODULE.bazel`; Bazel Central Registry publication follows the 2.0 tag, docs/tasks/0698).
Depend on it with `bazel_dep(name = "jinja2cpp", version = "2.0.0")` and a `local_path_override` or `git_override`, then
`deps = ["@jinja2cpp"]`; see [docs/bazel.md](docs/bazel.md) and the consumer in `examples/bazel`.

### From source with CMake

Without installing, add the source tree to your build with FetchContent (or
`add_subdirectory` of a checkout) and link the same target:

```cmake
include(FetchContent)
FetchContent_Declare(jinja2cpp GIT_REPOSITORY https://github.com/jinja2cpp/Jinja2Cpp.git GIT_TAG master) # a 2.x tag once released
set(JINJA2CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(jinja2cpp)
target_link_libraries(my_app PRIVATE jinja2cpp::jinja2cpp)
```

The internal dependencies mode then downloads expected-lite, fmt and fast_float at configure
time. A JSON binding is the component target `jinja2cpp::nlohmann_json` (find or fetch
nlohmann/json first).

### Additional CMake build flags
You can define (via -D command-line CMake option) the following build flags:

-  **JINJA2CPP_BUILD_TESTS** (default TRUE) - to build or not to Jinja2C++ tests.
-  **JINJA2CPP_BUILD_C_API** (default FALSE) - build and install the C API, the shared library `jinja2cpp_c` with `jinja2cpp/c/jinja2cpp_c.h`.
-  **JINJA2CPP_STRICT_WARNINGS** (default TRUE) - Enable strict mode compile-warnings(-Wall -Werror, etc).
-  **JINJA2CPP_HARDENING** (default TRUE) - build the library with `-fstack-protector-strong`, `-fstack-clash-protection`, `-fcf-protection` (x86) and `-D_FORTIFY_SOURCE=3` (optimised configurations; 2 where the toolchain lacks 3), each only where the compiler knows it; MSVC gets `/GS` and `/guard:cf`. The flags apply to the library target only, not to the code that links it, and the CMake configure step prints the ones it applied. They trap on memory corruption only; none of them is the aborting `_GLIBCXX_ASSERTIONS` or `_LIBCPP_HARDENING_MODE`.
-  **JINJA2CPP_CONTRACT_CHECKS** (default empty) - the engine's own precondition and invariant checks (`src/contracts.h`): `OFF`, `ON` (preconditions) or `FULL` (invariants too). A violation fails the render or load with an error result, it does not abort. Empty means `FULL` in Debug, sanitizer and fuzz builds and `ON` otherwise.
-  **JINJA2CPP_LANGUAGE_CONTRACTS** (default FALSE) - with a C++26 compiler that has contracts (P2900), check with `contract_assert` and install a violation handler that throws. The handler is program-global, so this stays opt-in. Without compiler support the option only warns.
-  **JINJA2CPP_MSVC_RUNTIME_TYPE** (default /MD) - MSVC runtime type to link with (if you use Microsoft Visual Studio compiler): `/MD` or `/MT`. It sets `CMAKE_MSVC_RUNTIME_LIBRARY` (unless you set that yourself), also for the fetched dependencies; the installed package records the choice, and a consumer with the other kind of runtime fails at configure time. A shared build always uses `/MD` and warns if `/MT` was asked for.
-  **JINJA2CPP_DEPS_MODE** (default "internal") - modes for dependency handling. Following values possible:
    -  `internal` In this mode Jinja2C++ build script uses dependencies shipped as subprojects. Nothing needs to be provided externally.
    -  `external-boost` Deprecated, removed in 3.0: the same as `internal`, except that the opt-in Boost pieces (big-integer backend, adapter tests) take Boost from `find_package`.
    -  `external` In this mode all dependencies should be provided externally. Paths to `fmt`, `nonstd-*` libs and, for the opt-in Boost pieces, `boost` should be specified via standard CMake variables (like `CMAKE_PREFIX_PATH` or libname_DIR)
    -  `conan-build` Special mode for building Jinja2C++ via conan recipe.
-  **JINJA2CPP_TLS_INITIAL_EXEC** (default TRUE for a shared library built against glibc, FALSE otherwise: musl refuses initial-exec thread-locals in a library loaded with `dlopen`; FALSE with sanitizers, as the linker breaks the null check of GCC's UBSan on such an address) - build the library's thread-locals with the initial-exec TLS model (GCC/Clang). In position-independent code the default model reaches each thread-local through a call into the dynamic loader, which cost a shared library 5-20% of a render's instructions. The thread-locals (about 660 bytes) then take part of the loader's static TLS reserve; if a program loads the library with `dlopen` after other libraries used that reserve up, the load fails with "cannot allocate memory in static TLS block", and building with FALSE avoids it. Set it for a static library linked into a shared module, such as the Python module.
-  **JINJA2CPP_TEST_BINDINGS** (default `nlohmann_json`) - the JSON bindings the tests check, a list of `nlohmann_json` and `boost_json`; it decides which JSON libraries the build fetches or finds. Every binding is installed as a package component whatever this lists.
-  **JINJA2CPP_WITH_BIGINT** (default `none`) - the big-integer backend every `TemplateEnv` starts with. With `none`, templates print, compare and convert integers of any size, and arithmetic whose result leaves `int64_t` fails with `IntegerOutOfRange`. With `boost`, that arithmetic is exact, as in Python, through Boost.Multiprecision's `cpp_int` (header-only, compiled into the library; consumers need nothing). The installed package reports the choice as `jinja2cpp_BIGINT` (CMake) and `bigint` (pkg-config).
-  **JINJA2CPP_WITH_UNICODE_NAMES** (default TRUE) - decode `\N{name}` escapes in template string literals, as Python does, with a table of the Unicode 15.0 character names and aliases (about 450 KB of read-only data). With FALSE the table is left out and a `\N{...}` escape is a parse error.

### Big integers
Python integers have no size limit. Jinja2C++ computes in `int64_t` and calls a big-integer backend only when a result leaves that range. A backend is a table of plain functions (`jinja2cpp/big_int_backend.h`), so one built separately plugs into a prebuilt library:

```c++
#include <jinja2cpp/big_int/boost_cpp_int.h> // needs the Boost.Multiprecision and Boost.Config headers
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>

jinja2::TemplateEnv env;
env.SetBigIntBackend(jinja2::BoostCppIntBackend()); // or the library's built-in one, or your own
jinja2::Template tpl(&env);
if (tpl.Load("{{ 2 ** 100 }}"))
    std::cout << tpl.RenderAsString({}).value(); // 1267650600228229401496703205376
```

`jinja2cpp/big_int/boost_cpp_int.h` is also the sample for writing a backend over another library. `env.SetBigIntBackend(nullptr)` turns big-integer arithmetic off for one environment.


## Acknowledgments
Thanks to **@flexferrum** for creating this library, for being one of the brightest minds in software engineering community. Rest in peace, friend.

Thanks to **@manu343726** for CMake scripts improvement, bug hunting, and fixing and conan.io packaging.

Thanks to **@martinmoene** for the perfectly implemented xxx-lite libraries.

Thanks to **@vitaut** for the amazing text formatting library.

Thanks to **@martinus** for the fast hash maps implementation.


## Changelog
Release notes are in [CHANGELOG.md](CHANGELOG.md); the 2.0 changes a 1.x user acts on are in
[MIGRATION.md](MIGRATION.md).
