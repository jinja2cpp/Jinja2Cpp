include(FetchContent)

FetchContent_Declare(
    expected-lite
    URL https://github.com/nonstd-lite/expected-lite/archive/refs/tags/v0.10.0.tar.gz
    URL_HASH SHA256=cfe082e4ffedeeedac47763504102646a39c080599c7c1fe99299d6a1f99af92
)
FetchContent_MakeAvailable(expected-lite)
jinja2cpp_mark_system("${expected-lite_SOURCE_DIR}")

set (FMT_INSTALL ON CACHE BOOL "" FORCE)
# fmt >= 12.2 builds a C++20 module library by default with Ninja and clang >= 16 /
# gcc >= 15, and no longer opts its plain target out of module scanning, so the build
# would need clang-scan-deps. Nothing here consumes modules.
set (FMT_MODULE OFF CACHE BOOL "" FORCE)
set (CMAKE_CXX_SCAN_FOR_MODULES OFF)
FetchContent_Declare(
    fmt
    URL https://github.com/fmtlib/fmt/archive/refs/tags/12.2.1.tar.gz
    URL_HASH SHA256=449374d74f31b67796dece454d59b93e6f1538efcce0e9ac78000c98142c139e
)
FetchContent_MakeAvailable(fmt)
set(JINJA2CPP_FMT_VERSION 12.2.1)
jinja2cpp_mark_system("${fmt_SOURCE_DIR}")

# Decimal-to-double conversion that ignores the C locale (docs/tasks/0333). Header-only and
# used by src/decimal_number.cpp alone, so the library takes it at build time and does not
# install it (thirdparty/CMakeLists.txt links it as a build interface)
set (FASTFLOAT_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    fast_float
    URL https://github.com/fastfloat/fast_float/archive/refs/tags/v9.0.1.tar.gz
    URL_HASH SHA256=d17f29096a4a05562eff5f9480deac1173ba860c39c44e46e974de7536a5ae8c
)
FetchContent_MakeAvailable(fast_float)
jinja2cpp_mark_system("${fast_float_SOURCE_DIR}")

# The JSON libraries are for the tests, the command-line tool and the browser playground only: the library reads
# {% meta %} itself (0230 D6). JINJA2CPP_FETCH_NLOHMANN_JSON is set by tools/playground
if (JINJA2CPP_BUILD_TESTS OR JINJA2CPP_BUILD_CLI OR JINJA2CPP_FETCH_NLOHMANN_JSON)
    set (JSON_BuildTests OFF CACHE BOOL "" FORCE)
    set (JSON_Install OFF CACHE BOOL "" FORCE)
    set (JSON_MultipleHeaders ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/archive/refs/tags/v3.12.0.tar.gz
        URL_HASH SHA256=4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187
    )
    FetchContent_MakeAvailable(nlohmann_json)
jinja2cpp_mark_system("${nlohmann_json_SOURCE_DIR}")
endif()

# The YAML reader of the command-line tool's --data (docs/tasks/0682): the tool only, never the library
if (JINJA2CPP_BUILD_CLI)
    set (YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set (YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set (YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
    set (YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)
    set (YAML_CPP_FORMAT_SOURCE OFF CACHE BOOL "" FORCE)
    set (YAML_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        yaml-cpp
        URL https://github.com/jbeder/yaml-cpp/archive/refs/tags/yaml-cpp-0.9.0.tar.gz
        URL_HASH SHA256=25cb043240f828a8c51beb830569634bc7ac603978e0f69d6b63558dadefd49a
    )
    FetchContent_MakeAvailable(yaml-cpp)
    jinja2cpp_mark_system("${yaml-cpp_SOURCE_DIR}")
endif()

# nanobind, for the Python module only (JINJA2CPP_BUILD_PYTHON, docs/tasks/0353). The one pin:
# python/CMakeLists.txt uses a nanobind of exactly this version that the build's Python already
# has (scikit-build-core installs pyproject.toml's build requirement, which a configure check
# keeps equal to it), else this source. The PyPI sdist, not a GitHub archive: it carries the
# robin_map submodule (ext/robin_map) that an archive of the tag lacks
if (JINJA2CPP_BUILD_PYTHON)
    set(JINJA2CPP_NANOBIND_VERSION 3.1.0)
    FetchContent_Declare(
        nanobind
        URL https://files.pythonhosted.org/packages/c7/1f/e28fae715401e8f57400e72aeaff4fde12046d31828164f34f61f0816da8/nanobind-3.1.0.tar.gz
        URL_HASH SHA256=6661e3dc1434d78781ccf7913442d90361dab395c3424efadb63bbb6ddea7ea3
        # Its own CMakeLists.txt is not added: the package config in cmake/ is all the module needs
        SOURCE_SUBDIR cmake
    )
endif()
