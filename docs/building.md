# Build and install Jinja2Cpp

The full reference for building, installing and linking the library. The short version is in the
[README](../README.md#build-and-install).

## Compilers

Jinja2Cpp requires C++17. C++17, C++20 and C++23 are supported and tested; C++26 is built
in CI as a forward-compatibility check. The CMake target requires `cxx_std_17` publicly, so
CMake consumers get at least C++17 automatically; others need `-std=c++17` (GCC up to 10,
Clang up to 15) or `/std:c++17` (MSVC, whose default is still C++14). Version 1.x was the
last to support C++14.

Every pull request is built and tested with:
-  Linux GCC 12 and 14, Clang 18 and 20: C++17, C++20, C++23 (C++26: GCC 14, Clang 20); GCC 15: C++17, C++23
-  macOS 15 and 26, Apple Clang: C++17, C++20, C++23
-  Windows, MSVC 2022 x64: C++17, C++20, C++23 (`/std:c++latest` until MSVC ships `/std:c++23`)

## Dependencies

Jinja2Cpp has three external dependencies:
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
`boost_multiprecision`. Every component is installed; see [MIGRATION.md](../MIGRATION.md).

Why each dependency is needed, which are optional, and the CycloneDX and SPDX SBOMs installed with
the package: [dependencies.md](dependencies.md).

## Build and install

To build and install Jinja2Cpp you need CMake 3.23 or newer, Ninja (or another CMake
generator) and a C++17 compiler; see [Compilers](#compilers).

```sh
git clone https://github.com/jinja2cpp/Jinja2Cpp.git
cmake -S Jinja2Cpp -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_TESTS=OFF
cmake --build build --parallel
cmake --install build --prefix <install folder>
```

The default `internal` dependencies mode downloads the pinned expected-lite, fmt and
fast_float and installs fmt and expected-lite next to the library; `-DJINJA2CPP_DEPS_MODE=external`
takes them from `CMAKE_PREFIX_PATH` instead (see [Build flags](#build-flags)).
Leave out `-DJINJA2CPP_BUILD_TESTS=OFF` to build and run the tests (`ctest --test-dir build`),
which also fetches GoogleTest and nlohmann/json. A release source archive builds the same way
without Git; `scripts/check_release_artifact.py` checks that (docs/tasks/0225).

The install contains the license (MPL-2.0) and the notices of the third-party code the library
carries in `share/doc/Jinja2Cpp/` ([licensing.md](licensing.md)).

Moving from 1.x: [MIGRATION.md](../MIGRATION.md) lists every change and `scripts/jinja2cpp_migrate.py`
renames the deprecated 1.x names in your code.

## Using the installed library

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

## From source with CMake

Without installing, add the source tree to your build with FetchContent (or
`add_subdirectory` of a checkout) and link the same target:

```cmake
include(FetchContent)
FetchContent_Declare(jinja2cpp GIT_REPOSITORY https://github.com/jinja2cpp/Jinja2Cpp.git GIT_TAG master) # a 2.x tag once released
FetchContent_MakeAvailable(jinja2cpp)
target_link_libraries(my_app PRIVATE jinja2cpp::jinja2cpp)
```

The internal dependencies mode then downloads expected-lite, fmt and fast_float at configure
time. A JSON binding is the component target `jinja2cpp::nlohmann_json` (find or fetch
nlohmann/json first).

## Conan

ConanCenter's `jinja2cpp` package is 1.3.2 at most; a 2.0 package is not published yet
(docs/tasks/0006), and its recipe declares the wrong license (MIT; Jinja2Cpp is MPL-2.0, see
[licensing.md](licensing.md)). Until then, Conan 2 can provide Jinja2Cpp's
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

## Bazel

Jinja2Cpp is a Bzlmod module (`MODULE.bazel`; Bazel Central Registry publication follows the 2.0 tag, docs/tasks/0698).
Depend on it with `bazel_dep(name = "jinja2cpp", version = "2.0.0")` and a `local_path_override` or `git_override`, then
`deps = ["@jinja2cpp"]`; see [bazel.md](bazel.md) and the consumer in `examples/bazel`.

## From C and other languages
`-DJINJA2CPP_BUILD_C_API=ON` also builds and installs a C API: the header `jinja2cpp/c/jinja2cpp_c.h` (C89, opaque
handles, JSON for data and for the arguments of callbacks) and the shared library `jinja2cpp_c`, which carries its own copy
of the engine and exports nothing else, so its ABI has a version of its own. Link the component `jinja2cpp::c`
(`find_package(jinja2cpp REQUIRED COMPONENTS c)`) or take the flags from `pkg-config jinja2cpp-c`.
[bindings/go](../bindings/go/README.md) is a sample binding for Go.

## Build flags

Pass them to CMake with `-D`:

-  **JINJA2CPP_BUILD_TESTS** (default TRUE) - build the tests. Off when Jinja2Cpp is part of another project.
-  **JINJA2CPP_BUILD_SHARED** (default FALSE) - build a shared library instead of a static one.
-  **JINJA2CPP_BUILD_CLI** (default: as JINJA2CPP_BUILD_TESTS) - build the command-line tool ([cli.md](cli.md)).
-  **JINJA2CPP_WITH_CHAT_TEMPLATES** (default TRUE) - build and install `jinja2cpp/chat_template.h`, the settings for Hugging Face chat templates ([llm-runtimes.md](llm-runtimes.md)).
-  **JINJA2CPP_BUILD_C_API** (default FALSE) - build and install the C API, the shared library `jinja2cpp_c` with `jinja2cpp/c/jinja2cpp_c.h`.
-  **JINJA2CPP_STRICT_WARNINGS** (default TRUE) - Enable strict mode compile-warnings(-Wall -Werror, etc).
-  **JINJA2CPP_HARDENING** (default TRUE) - build the library with `-fstack-protector-strong`, `-fstack-clash-protection`, `-fcf-protection` (x86) and `-D_FORTIFY_SOURCE=3` (optimised configurations; 2 where the toolchain lacks 3), each only where the compiler knows it; MSVC gets `/GS` and `/guard:cf`. The flags apply to the library target only, not to the code that links it, and the CMake configure step prints the ones it applied. They trap on memory corruption only; none of them is the aborting `_GLIBCXX_ASSERTIONS` or `_LIBCPP_HARDENING_MODE`.
-  **JINJA2CPP_CONTRACT_CHECKS** (default empty) - the engine's own precondition and invariant checks (`src/contracts.h`): `OFF`, `ON` (preconditions) or `FULL` (invariants too). A violation fails the render or load with an error result, it does not abort. Empty means `FULL` in Debug, sanitizer and fuzz builds and `ON` otherwise.
-  **JINJA2CPP_LANGUAGE_CONTRACTS** (default FALSE) - with a C++26 compiler that has contracts (P2900), check with `contract_assert` and install a violation handler that throws. The handler is program-global, so this stays opt-in. Without compiler support the option only warns.
-  **JINJA2CPP_MSVC_RUNTIME_TYPE** (default /MD) - MSVC runtime type to link with (if you use Microsoft Visual Studio compiler): `/MD` or `/MT`. It sets `CMAKE_MSVC_RUNTIME_LIBRARY` (unless you set that yourself), also for the fetched dependencies; the installed package records the choice, and a consumer with the other kind of runtime fails at configure time. A shared build always uses `/MD` and warns if `/MT` was asked for.
-  **JINJA2CPP_DEPS_MODE** (default "internal") - modes for dependency handling. Following values possible:
    -  `internal` In this mode Jinja2Cpp build script downloads the pinned dependencies at configure time and builds them with the library.
    -  `external-boost` Deprecated, removed in 3.0: the same as `internal`, except that the opt-in Boost pieces (big-integer backend, adapter tests) take Boost from `find_package`.
    -  `external` In this mode all dependencies should be provided externally. Paths to `fmt`, `nonstd-*` libs and, for the opt-in Boost pieces, `boost` should be specified via standard CMake variables (like `CMAKE_PREFIX_PATH` or libname_DIR)
    -  `conan-build` Special mode for building Jinja2Cpp via conan recipe.
-  **JINJA2CPP_TLS_INITIAL_EXEC** (default TRUE for a shared library built against glibc, FALSE otherwise: musl refuses initial-exec thread-locals in a library loaded with `dlopen`; FALSE with sanitizers, as the linker breaks the null check of GCC's UBSan on such an address) - build the library's thread-locals with the initial-exec TLS model (GCC/Clang). In position-independent code the default model reaches each thread-local through a call into the dynamic loader, which cost a shared library 5-20% of a render's instructions. The thread-locals (about 660 bytes) then take part of the loader's static TLS reserve; if a program loads the library with `dlopen` after other libraries used that reserve up, the load fails with "cannot allocate memory in static TLS block", and building with FALSE avoids it. Set it for a static library linked into a shared module, such as the Python module.
-  **JINJA2CPP_TEST_BINDINGS** (default `nlohmann_json`) - the JSON bindings the tests check, a list of `nlohmann_json` and `boost_json`; it decides which JSON libraries the build fetches or finds. Every binding is installed as a package component whatever this lists.
-  **JINJA2CPP_WITH_BIGINT** (default `none`) - the big-integer backend every `TemplateEnv` starts with. With `none`, templates print, compare and convert integers of any size, and arithmetic whose result leaves `int64_t` fails with `IntegerOutOfRange`. With `boost`, that arithmetic is exact, as in Python, through Boost.Multiprecision's `cpp_int` (header-only, compiled into the library; consumers need nothing). The installed package reports the choice as `jinja2cpp_BIGINT` (CMake) and `bigint` (pkg-config).
-  **JINJA2CPP_WITH_UNICODE_NAMES** (default TRUE) - decode `\N{name}` escapes in template string literals, as Python does, with a table of the Unicode 15.0 character names and aliases (about 450 KB of read-only data). With FALSE the table is left out and a `\N{...}` escape is a parse error.

## Big integers
Python integers have no size limit. Jinja2Cpp computes in `int64_t` and calls a big-integer backend only when a result leaves that range. A backend is a table of plain functions (`jinja2cpp/big_int_backend.h`), so one built separately plugs into a prebuilt library:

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
