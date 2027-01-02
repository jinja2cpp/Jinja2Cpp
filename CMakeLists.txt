cmake_minimum_required(VERSION 3.23.0..4.0)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(Jinja2Cpp VERSION 2.0.0)

if("${CMAKE_SOURCE_DIR}" STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}")
    set(JINJA2CPP_IS_MAIN_PROJECT TRUE)
else()
    set(JINJA2CPP_IS_MAIN_PROJECT FALSE)
endif()

# Options
set(JINJA2CPP_SANITIZERS address+undefined memory thread)
set(JINJA2CPP_WITH_SANITIZERS none CACHE STRING "Build with sanitizer")
set_property(CACHE JINJA2CPP_WITH_SANITIZERS PROPERTY STRINGS ${JINJA2CPP_SANITIZERS})
# Clang's -fsanitize=implicit-conversion on top of address+undefined (docs/tasks/0249): a silent
# integer truncation or sign change fails the run. Vendored code is ignored (cmake/implicit-conversion.ignorelist)
option(JINJA2CPP_SANITIZE_IMPLICIT_CONVERSION "Add -fsanitize=implicit-conversion to the address+undefined sanitizer build (Clang only)" OFF)
if (JINJA2CPP_SANITIZE_IMPLICIT_CONVERSION AND NOT JINJA2CPP_WITH_SANITIZERS STREQUAL "address+undefined")
    message(FATAL_ERROR "JINJA2CPP_SANITIZE_IMPLICIT_CONVERSION goes with JINJA2CPP_WITH_SANITIZERS=address+undefined")
endif ()
if (DEFINED JINJA2CPP_USE_REGEX)
    # The lexer no longer uses a regex (docs/tasks/0086), so Boost.Regex is not needed (0090).
    message(DEPRECATION "JINJA2CPP_USE_REGEX is deprecated and ignored: Jinja2Cpp no longer uses Boost.Regex")
    unset(JINJA2CPP_USE_REGEX CACHE)
endif ()
# Every JSON binding is installed as a component (docs/tasks/0311); this list picks the ones
# the tests check and whose library the build therefore fetches or finds
set(JINJA2CPP_SUPPORTED_TEST_BINDINGS nlohmann_json boost_json)
set(JINJA2CPP_TEST_BINDINGS nlohmann_json CACHE STRING "JSON bindings the tests check, a list of ${JINJA2CPP_SUPPORTED_TEST_BINDINGS}. 'nlohmann_json' is default.")
foreach (_binding IN LISTS JINJA2CPP_TEST_BINDINGS)
    if (_binding MATCHES "^rapid")
        # The built-in RapidJSON binding is retired in 2.0 (docs/tasks/0303)
        message(FATAL_ERROR "JINJA2CPP_TEST_BINDINGS: Jinja2C++ 2.0 has no built-in RapidJSON binding. See "
            "\"RapidJSON binding removed\" in MIGRATION.md for a JsonTraits specialisation that keeps Reflect "
            "working with your own RapidJSON")
    elseif (NOT _binding IN_LIST JINJA2CPP_SUPPORTED_TEST_BINDINGS)
        message(FATAL_ERROR "JINJA2CPP_TEST_BINDINGS entries are ${JINJA2CPP_SUPPORTED_TEST_BINDINGS}, not '${_binding}'")
    endif ()
endforeach ()
if (DEFINED JINJA2CPP_WITH_JSON_BINDINGS)
    if ("${JINJA2CPP_WITH_JSON_BINDINGS}" STREQUAL "rapid")
        message(FATAL_ERROR "JINJA2CPP_WITH_JSON_BINDINGS=rapid is no longer supported: Jinja2C++ 2.0 has no built-in "
            "RapidJSON binding. See \"RapidJSON binding removed\" in MIGRATION.md for a JsonTraits specialisation "
            "that keeps Reflect working with your own RapidJSON")
    endif ()
    message(WARNING "JINJA2CPP_WITH_JSON_BINDINGS is ignored: every JSON binding is installed as a package "
        "component (see \"JSON bindings are package components\" in MIGRATION.md); JINJA2CPP_TEST_BINDINGS "
        "picks the ones the tests check")
    unset(JINJA2CPP_WITH_JSON_BINDINGS CACHE)
endif ()
set(JINJA2CPP_WITH_BIGINT_SUPPORTED_BACKENDS none boost)
set(JINJA2CPP_WITH_BIGINT none CACHE STRING "Built-in big-integer backend (none|boost): with 'boost', integer arithmetic beyond int64 is exact by default (docs/tasks/0272). 'none' is default.")
set_property(CACHE JINJA2CPP_WITH_BIGINT PROPERTY STRINGS ${JINJA2CPP_WITH_BIGINT_SUPPORTED_BACKENDS})
if (NOT JINJA2CPP_WITH_BIGINT IN_LIST JINJA2CPP_WITH_BIGINT_SUPPORTED_BACKENDS)
    message(FATAL_ERROR "JINJA2CPP_WITH_BIGINT must be one of ${JINJA2CPP_WITH_BIGINT_SUPPORTED_BACKENDS}, not '${JINJA2CPP_WITH_BIGINT}'")
endif ()
set (JINJA2CPP_DEPS_MODE "internal" CACHE STRING "Jinja2Cpp dependency management mode (internal | external | external-boost | conan-build). See documentation for details. 'internal' is default; 'external-boost' is deprecated.")
option(JINJA2CPP_BUILD_TESTS "Build Jinja2Cpp unit tests" ${JINJA2CPP_IS_MAIN_PROJECT})
option(JINJA2CPP_BUILD_CLI "Build the jinja2cpp command-line tool (render and check, tools/cli/, docs/tasks/0619); it reads JSON with nlohmann_json" ${JINJA2CPP_BUILD_TESTS})
option(JINJA2CPP_BUILD_BENCHMARKS "Build the Google Benchmark suite in bench/ (needs JINJA2CPP_BUILD_TESTS)" OFF)
option(JINJA2CPP_BUILD_FUZZERS "Build the libFuzzer targets in fuzz/ (clang only)" OFF)
option(JINJA2CPP_STRICT_WARNINGS "Enable additional warnings and treat them as errors" ON)
set(JINJA2CPP_NODEREF_CHECKS "" CACHE STRING "Checks of the handles that link a parse tree: OFF, ON (Seal and cross-template links), FULL (every access); empty picks FULL for Debug, sanitizer and fuzz builds, else ON")
set_property(CACHE JINJA2CPP_NODEREF_CHECKS PROPERTY STRINGS "" ON FULL OFF)
set(JINJA2CPP_CONTRACT_CHECKS "" CACHE STRING "Checks of the engine's preconditions and invariants (src/contracts.h): OFF, ON (preconditions), FULL (invariants too); a violation fails the render with an error. Empty picks FULL for Debug, sanitizer and fuzz builds, else ON")
set_property(CACHE JINJA2CPP_CONTRACT_CHECKS PROPERTY STRINGS "" ON FULL OFF)
option(JINJA2CPP_LANGUAGE_CONTRACTS "With a C++26 compiler that has contracts (P2900), check src/contracts.h with contract_assert and install a violation handler that throws; the handler is program-global, so it is opt-in" OFF)
option(JINJA2CPP_HARDENING "Build the library with stack protector, stack clash protection, control-flow protection and fortified libc calls (MSVC: /GS /guard:cf); the flags are not passed on to consumers" ON)
option(JINJA2CPP_WITH_CHAT_TEMPLATES "Build and install jinja2cpp/chat_template.h: ConfigureForChatTemplates renders Hugging Face chat templates as transformers does (docs/tasks/0360)" ON)
option(JINJA2CPP_WITH_UNICODE_NAMES "Decode \\N{name} escapes in string literals with the Unicode name table (about 450 KB of data)" ON)
option(JINJA2CPP_CELL_TRACE "Log the borrowed-cell protocol's events to the file the JINJA2CPP_CELL_TRACE environment variable names, for tla/check.py --trace (docs/tasks/0338); a test build only" OFF)
option(JINJA2CPP_CHECK_SLOTS "Check every name read from a slot against its lookup by name (always on without NDEBUG)" OFF)
option(JINJA2CPP_BUILD_SHARED "Build shared linkage version of Jinja2Cpp" OFF)
option(JINJA2CPP_PIC "Control -fPIC option for library build" OFF)
option(JINJA2CPP_VERBOSE "Add extra debug output to the build scripts" OFF)
option(JINJA2CPP_INSTALL "Add installation rules for JinjaCpp targets" ${JINJA2CPP_IS_MAIN_PROJECT})
# The Python module jinja2cpp._jinja2cpp (docs/python.md, docs/tasks/0353), which pyproject.toml
# builds for the wheel. It uses the public API only (docs/tasks/0357); the wheel carries its own
# static copy of the library, so the library is built static and position-independent
option(JINJA2CPP_BUILD_PYTHON "Build the Python module (python/); pyproject.toml turns it on" OFF)
# The stable C API (docs/api-2.0.md 3.11, docs/tasks/0618). The shared library carries the engine as
# position-independent code: this build's own static library, which is then built and installed with
# JINJA2CPP_PIC and the JINJA2CPP_TLS_INITIAL_EXEC default of a shared one, or a second compilation next to a
# shared library
option(JINJA2CPP_BUILD_C_API "Build and install the C API: the shared library jinja2cpp_c and jinja2cpp/c/jinja2cpp_c.h" OFF)
if (DEFINED BUILD_SHARED_LIBS)
    set(JINJA2CPP_BUILD_SHARED ${BUILD_SHARED_LIBS})
endif ()

if (JINJA2CPP_BUILD_SHARED)
    set(JINJA2CPP_PIC ON)
    # A DLL is built against the DLL runtime whatever was asked for (docs/tasks/0079)
    if (MSVC AND "${JINJA2CPP_MSVC_RUNTIME_TYPE}" MATCHES "^/MTd?$")
        message(WARNING "JINJA2CPP_MSVC_RUNTIME_TYPE=${JINJA2CPP_MSVC_RUNTIME_TYPE} is ignored: a shared build "
                        "(JINJA2CPP_BUILD_SHARED or BUILD_SHARED_LIBS) uses the DLL runtime /MD")
    endif ()
    set(JINJA2CPP_MSVC_RUNTIME_TYPE "/MD")
endif ()

if (JINJA2CPP_BUILD_C_API)
    set(JINJA2CPP_PIC ON)
endif ()

# The library's thread-locals with the initial-exec TLS model (docs/tasks/0514). Position-independent
# code otherwise reaches each of them through a call into the dynamic loader (__tls_get_addr): in a
# shared library that cost 5-20% of a render's instructions, 27% of the smallest. Initial-exec puts the
# library's thread-locals (about 660 bytes) in the static TLS block, which a library loaded with dlopen
# takes from the loader's reserve; when another library has used that reserve up, the dlopen fails
# with "cannot allocate memory in static TLS block", and this option set OFF is the fix.
# On by default for a shared library with glibc (the C API is one too), whose loader keeps that reserve; musl's refuses
# initial-exec TLS in a library loaded with dlopen at all, so elsewhere it stays opt-in.
# JINJA2CPP_BUILD_PYTHON turns it on for the wheel's static copy (not with musl, whose loader refuses it), and a static library installed for
# python/ built alone should set it.
# Off by default with sanitizers: GCC's UBSan tests an initial-exec address for null with the flags of the `add` that
# computes it, and in an executable the linker turns that `add` into a `lea`, which sets none, so the check misfires
if ((JINJA2CPP_BUILD_SHARED OR JINJA2CPP_BUILD_C_API OR JINJA2CPP_BUILD_PYTHON) AND UNIX AND NOT APPLE)
    include(CheckCXXSourceCompiles)
    check_cxx_source_compiles("#include <features.h>
#ifndef __GLIBC__
#error not glibc
#endif
int main() { return 0; }" JINJA2CPP_GLIBC_TARGET)
endif ()
if ((JINJA2CPP_BUILD_SHARED OR JINJA2CPP_BUILD_C_API) AND JINJA2CPP_GLIBC_TARGET
        AND JINJA2CPP_WITH_SANITIZERS STREQUAL "none")
    set(JINJA2CPP_TLS_INITIAL_EXEC_DEFAULT ON)
else ()
    set(JINJA2CPP_TLS_INITIAL_EXEC_DEFAULT OFF)
endif ()
option(JINJA2CPP_TLS_INITIAL_EXEC "Use the initial-exec TLS model for the library's thread-locals (default ON for a shared library with glibc; GCC/Clang)" ${JINJA2CPP_TLS_INITIAL_EXEC_DEFAULT})
# A build directory first configured static keeps OFF in its cache when it turns shared
if (JINJA2CPP_TLS_INITIAL_EXEC_DEFAULT AND NOT JINJA2CPP_TLS_INITIAL_EXEC)
    message(STATUS "Jinja2C++ shared library with the dynamic TLS model (JINJA2CPP_TLS_INITIAL_EXEC=OFF): slower thread-locals")
endif ()

if (JINJA2CPP_BUILD_PYTHON)
    if (JINJA2CPP_BUILD_SHARED)
        # A module built alone (python/CMakeLists.txt) may link an installed shared library
        message(FATAL_ERROR "JINJA2CPP_BUILD_PYTHON builds the wheel's module, which links the library statically")
    endif ()
    set(JINJA2CPP_PIC ON)
    # Not with musl (a musllinux wheel): its loader refuses initial-exec TLS in a module loaded with dlopen. Nor with
    # sanitizers, as above: a program linked to this static library got UBSan's false "member access within null
    # pointer" on t_renderLimits (docs/tasks/0734)
    if (JINJA2CPP_WITH_SANITIZERS STREQUAL "none" AND (NOT UNIX OR APPLE OR JINJA2CPP_GLIBC_TARGET))
        set(JINJA2CPP_TLS_INITIAL_EXEC ON)
    endif ()
endif ()
if (JINJA2CPP_TLS_INITIAL_EXEC AND JINJA2CPP_WITH_SANITIZERS STREQUAL "address+undefined" AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
        AND JINJA2CPP_PIC AND NOT JINJA2CPP_BUILD_SHARED)
    message(WARNING "JINJA2CPP_TLS_INITIAL_EXEC=ON with GCC's UBSan: a program linked to the static library reports null pointers that are none (docs/tasks/0734)")
endif ()
if (JINJA2CPP_TLS_INITIAL_EXEC AND UNIX AND NOT APPLE)
    # Keeps the large lookup cache on the heap (src/render_context.h), so the static block stays small
    add_compile_definitions(JINJA2CPP_HOT_TLS_INITIAL_EXEC)
endif ()

if (NOT JINJA2CPP_DEPS_MODE)
    set(JINJA2CPP_DEPS_MODE "internal")
endif ()
# external-boost builds and installs what internal does (a deprecated alias, docs/tasks/0230)
if (JINJA2CPP_DEPS_MODE STREQUAL "external-boost")
    set(JINJA2CPP_CONFIG_DEPS_MODE "internal")
else ()
    set(JINJA2CPP_CONFIG_DEPS_MODE "${JINJA2CPP_DEPS_MODE}")
endif ()

if (JINJA2CPP_IS_MAIN_PROJECT OR NOT CMAKE_CXX_STANDARD)
    set(JINJA2CPP_CXX_STANDARD 17 CACHE STRING "Jinja2Cpp C++ standard to build with: 17 (default), 20, 23 or 26")
    set(CMAKE_CXX_STANDARD ${JINJA2CPP_CXX_STANDARD})
endif ()

if (NOT JINJA2CPP_CXX_STANDARD)
    set (JINJA2CPP_CXX_STANDARD ${CMAKE_CXX_STANDARD})
endif ()

if (JINJA2CPP_CXX_STANDARD LESS 17)
    message(FATAL_ERROR "Jinja2Cpp requires C++17 or newer. Currently selected standard: ${JINJA2CPP_CXX_STANDARD}")
else ()
    message(STATUS "Jinja2Cpp C++ standard: ${JINJA2CPP_CXX_STANDARD}")
endif ()

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(CLANG_CXX_FLAGS)
set(GCC_CXX_FLAGS)
set(MSVC_CXX_FLAGS)

if (JINJA2CPP_WITH_COVERAGE)
    message(STATUS "This is DEBUG build with enabled Code Coverage")
    set(CMAKE_BUILD_TYPE Debug)
    set(JINJA2CPP_COVERAGE_TARGET "jinja2cpp_build_coverage")
    include(coverage)
    add_coverage_target("${JINJA2CPP_COVERAGE_TARGET}")
endif ()

if(NOT ${JINJA2CPP_WITH_SANITIZERS} STREQUAL "none")
    message (STATUS "Build with sanitizers enabled: ${JINJA2CPP_WITH_SANITIZERS}")
    set(_chosen_san)
    list(FIND JINJA2CPP_SANITIZERS ${JINJA2CPP_WITH_SANITIZERS} _chosen_san)
    if (${_chosen_san} EQUAL -1)
        message(FATAL_ERROR "Wrong sanitizer type has been chosen, must be one of ${JINJA2CPP_SANITIZERS}")
    endif()

    include("sanitizer.${JINJA2CPP_WITH_SANITIZERS}")
    set (JINJA2CPP_SANITIZE_TARGET "jinja2cpp_build_sanitizers")
    add_sanitizer_target(${JINJA2CPP_SANITIZE_TARGET})
endif()

# A checking standard library for a test build (docs/tasks/0344). Both modes change the ABI
# of std containers, so the setting is global: dependencies and tests are built the same way.
#   libstdc++: _GLIBCXX_DEBUG, safe iterators; a use of an invalidated iterator aborts.
#              (_GLIBCXX_SANITIZE_VECTOR is not used: with GCC 13 ASan reports gtest's own
#              vector growth as a heap-buffer-overflow, because only some TUs are instrumented)
#   libc++:    hardening mode "debug" (bounds and precondition assertions). Needs Clang and
#              libc++; the old iterator-invalidation debug mode no longer exists there.
set(JINJA2CPP_DEBUG_CONTAINERS OFF CACHE STRING "Check std containers at run time in a test build: OFF, libstdc++ or libc++")
set_property(CACHE JINJA2CPP_DEBUG_CONTAINERS PROPERTY STRINGS OFF libstdc++ libc++)
if (JINJA2CPP_DEBUG_CONTAINERS STREQUAL "libstdc++")
    if (NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "JINJA2CPP_DEBUG_CONTAINERS=libstdc++ needs GCC or Clang")
    endif ()
    add_compile_definitions(_GLIBCXX_DEBUG)
    set(JINJA2CPP_DEBUG_CONTAINERS_ACTIVE TRUE)
elseif (JINJA2CPP_DEBUG_CONTAINERS STREQUAL "libc++")
    if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "JINJA2CPP_DEBUG_CONTAINERS=libc++ needs Clang")
    endif ()
    add_compile_options(-stdlib=libc++)
    add_link_options(-stdlib=libc++)
    add_compile_definitions(_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG)
    set(JINJA2CPP_DEBUG_CONTAINERS_ACTIVE TRUE)
elseif (NOT JINJA2CPP_DEBUG_CONTAINERS STREQUAL "OFF")
    message(FATAL_ERROR "JINJA2CPP_DEBUG_CONTAINERS is OFF, libstdc++ or libc++, not '${JINJA2CPP_DEBUG_CONTAINERS}'")
endif ()
if (JINJA2CPP_DEBUG_CONTAINERS_ACTIVE)
    message(STATUS "Jinja2C++ checking standard library: ${JINJA2CPP_DEBUG_CONTAINERS}")
endif ()

if (UNIX)
    if (JINJA2CPP_PIC OR CONAN_CMAKE_POSITION_INDEPENDENT_CODE)
        add_compile_options(-fPIC)
    endif ()

    if (DEFINED CONAN_SHARED_LINKER_FLAGS)
        set(GCC_CXX_FLAGS ${GCC_CXX_FLAGS} -Wl,${CONAN_SHARED_LINKER_FLAGS})
        set(CLANG_CXX_FLAGS ${CLANG_CXX_FLAGS} -Wl,${CONAN_SHARED_LINKER_FLAGS})
    endif ()
else ()
    set(GCC_CXX_FLAGS ${GCC_CXX_FLAGS} "-Wa,-mbig-obj" -O1)
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    endif ()
    add_definitions(-DBOOST_ALL_NO_LIB)
    set(MSVC_CXX_FLAGS ${MSVC_CXX_FLAGS} /wd4503 /bigobj /Zc:__cplusplus)

    # CMP0091 (on since cmake_minimum_required 3.23) makes CMake add the runtime flag from
    # CMAKE_MSVC_RUNTIME_LIBRARY, /MD by default, so a /MT appended to the flags loses and the
    # objects keep importing the DLL runtime (docs/tasks/0667). Map the option onto the variable,
    # for this library and for the dependencies built below it, unless the caller (a Conan
    # toolchain, a parent project) has chosen one. The variable's Debug part is a generator
    # expression, so one value serves every configuration.
    set(JINJA2CPP_MSVC_RUNTIME_LIBRARY "")
    if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC" AND JINJA2CPP_MSVC_RUNTIME_TYPE MATCHES "^/M[TD]$")
        if (DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
            set(JINJA2CPP_MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        else ()
            if (JINJA2CPP_MSVC_RUNTIME_TYPE STREQUAL "/MT")
                set(JINJA2CPP_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
            else ()
                set(JINJA2CPP_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
            endif ()
            set(CMAKE_MSVC_RUNTIME_LIBRARY "${JINJA2CPP_MSVC_RUNTIME_LIBRARY}")
        endif ()
    endif ()
    # A static library's debug information goes into its objects (/Z7), unless the caller has chosen
    # a format: the default (/Zi) leaves it in a compiler PDB that is not installed, and a consumer
    # of the installed library gets LNK4099 and cannot step into it (docs/tasks/0238). Set before
    # the dependencies are added, so fmt, installed beside the library, gets it too. CMake 3.25 and
    # later read the variable (policy CMP0141).
    if (MSVC AND NOT JINJA2CPP_BUILD_SHARED AND NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
        set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
    endif ()
    if (CMAKE_BUILD_TYPE MATCHES "Debug" AND JINJA2CPP_MSVC_RUNTIME_TYPE)
        set(JINJA2CPP_MSVC_RUNTIME_TYPE "${JINJA2CPP_MSVC_RUNTIME_TYPE}d")
    endif ()
    if (JINJA2CPP_MSVC_RUNTIME_LIBRARY)
        # what the flag branches below also set
        set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/PROFILE")
        if (CMAKE_BUILD_TYPE MATCHES "Debug" AND NOT JINJA2CPP_DEPS_MODE MATCHES "conan-build")
            set(Boost_USE_DEBUG_RUNTIME ON)
        else ()
            set(Boost_USE_DEBUG_RUNTIME OFF)
        endif ()
        message(STATUS "Selected MSVC runtime for Jinja2C++ library: CMAKE_MSVC_RUNTIME_LIBRARY='${CMAKE_MSVC_RUNTIME_LIBRARY}'")
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        if (JINJA2CPP_DEPS_MODE MATCHES "conan-build" OR CMAKE_BUILD_TYPE STREQUAL "")
            if (NOT JINJA2CPP_MSVC_RUNTIME_TYPE STREQUAL "")
                set(MSVC_RUNTIME_DEBUG ${JINJA2CPP_MSVC_RUNTIME_TYPE})
                set(MSVC_RUNTIME_RELEASE ${JINJA2CPP_MSVC_RUNTIME_TYPE})
            endif ()
            set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} ${MSVC_RUNTIME_DEBUG}")
            set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} ${MSVC_RUNTIME_RELEASE}")
            set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} ${MSVC_RUNTIME_RELEASE}")
            set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/PROFILE")
            set(Boost_USE_DEBUG_RUNTIME OFF)
        elseif (CMAKE_BUILD_TYPE MATCHES "Debug")
            set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} ${JINJA2CPP_MSVC_RUNTIME_TYPE}")
            set(Boost_USE_DEBUG_RUNTIME ON)
        else ()
            set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} ${JINJA2CPP_MSVC_RUNTIME_TYPE}")
            set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} ${JINJA2CPP_MSVC_RUNTIME_TYPE}")
            set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/PROFILE")
            set(Boost_USE_DEBUG_RUNTIME OFF)
        endif ()
        message(STATUS "Selected MSVC runtime type for Jinja2C++ library: '${JINJA2CPP_MSVC_RUNTIME_TYPE}'")
    endif ()
endif()


if (JINJA2CPP_BUILD_SHARED)
    set(LIB_LINK_TYPE SHARED)
    message(STATUS "Jinja2C++ library type: SHARED")
else()
    set(LIB_LINK_TYPE STATIC)
    message(STATUS "Jinja2C++ library type: STATIC")
endif()

include(collect_sources)

set (LIB_TARGET_NAME jinja2cpp)

set(JINJA2CPP_SOURCES
    src/confined_filesystem.cpp
    src/cycle_collector.cpp
    src/decimal_number.cpp
    src/error_detail.cpp
    src/error_info.cpp
    src/big_int.cpp
    src/big_int_builtin.cpp
    src/borrowed_cells.cpp
    src/call_stop.cpp
    src/cell_trace.cpp
    src/expression_evaluator.cpp
    src/expression_parser.cpp
    src/filesystem_handler.cpp
    src/filter_factories.cpp
    src/hash_map.cpp
    src/filters.cpp
    src/function_base.cpp
    src/json_reader.cpp
    src/generic_list.cpp
    src/global_functions.cpp
    src/host_call_context.cpp
    src/host_views.cpp
    src/host_object.cpp
    src/internal_value.cpp
    src/lexer.cpp
    src/markup.cpp
    src/name_resolver.cpp
    src/name_resolver_resets.cpp
    src/name_resolver_index.cpp
    src/contracts.cpp
    src/node_arena.cpp
    src/out_stream.cpp
    src/out_stream_pieces.cpp
    src/prompt_escape.cpp
    src/prompt_fragments.cpp
    src/prompt_filters.cpp
    src/public_host_object.cpp
    src/public_sandbox_policy.cpp
    src/token_budget.cpp
    src/python_format.cpp
    src/recursion_guard.cpp
    src/render_failure.cpp
    src/render_workspace.cpp
    src/render_suspension.cpp
    src/serialize_filters.cpp
    src/statements.cpp
    src/string_converter_filter.cpp
    src/template.cpp
    src/template_render_options.cpp
    src/template_dict.cpp
    src/template_env.cpp
    src/template_module.cpp
    src/template_parser.cpp
    src/tester_factories.cpp
    src/testers.cpp
    src/undefined.cpp
    src/unicode_names.cpp
    src/value.cpp
    src/value_methods.cpp
)

CollectSources(PublicSources PublicHeaders ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/include)
# The C API's header goes with its own library (cmake/c_api.cmake)
set(JINJA2CPP_C_HEADERS include/jinja2cpp/c/jinja2cpp_c.h)
list(REMOVE_ITEM PublicHeaders ${JINJA2CPP_C_HEADERS})
# The chat-template preset is its header and one source file; what it switches on is in the core
# either way, so the switch changes no other part of the library or its ABI (docs/tasks/0360)
if (JINJA2CPP_WITH_CHAT_TEMPLATES)
    list(APPEND JINJA2CPP_SOURCES src/chat_template.cpp)
    set(JINJA2CPP_HAS_CHAT_TEMPLATES 1)
else ()
    list(REMOVE_ITEM PublicHeaders include/jinja2cpp/chat_template.h)
    set(JINJA2CPP_HAS_CHAT_TEMPLATES 0)
endif ()

add_library(${LIB_TARGET_NAME} ${LIB_LINK_TYPE}
    ${JINJA2CPP_SOURCES}
)

add_library(jinja2cpp::jinja2cpp ALIAS ${LIB_TARGET_NAME})

# jinja2cpp/version.h carries project(VERSION) into JINJA2CPP_VERSION (docs/tasks/0069)
set(JINJA2CPP_GENERATED_INCLUDE_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated/include)
# The oracle pair (docs/parity.md, "Oracle pin") is read from the files CI installs from, so
# JINJA2CPP_ORACLE_PYTHON / JINJA2CPP_ORACLE_JINJA2 in version.h cannot drift (docs/tasks/0186)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/.python-version ${CMAKE_CURRENT_SOURCE_DIR}/test/parity/requirements.txt)
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/.python-version JINJA2CPP_ORACLE_PYTHON_LINE REGEX "^[0-9]+\\.[0-9]+")
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/test/parity/requirements.txt JINJA2CPP_ORACLE_JINJA2_LINE REGEX "^[Jj]inja2==[0-9]")
if(NOT JINJA2CPP_ORACLE_PYTHON_LINE OR NOT JINJA2CPP_ORACLE_JINJA2_LINE)
    message(FATAL_ERROR "Cannot read the oracle pin from .python-version and test/parity/requirements.txt")
endif()
string(REGEX REPLACE "^([0-9]+\\.[0-9]+).*" "\\1" JINJA2CPP_ORACLE_PYTHON "${JINJA2CPP_ORACLE_PYTHON_LINE}")
string(REGEX REPLACE "^[Jj]inja2==([^ #;]+).*" "\\1" JINJA2CPP_ORACLE_JINJA2 "${JINJA2CPP_ORACLE_JINJA2_LINE}")
configure_file(cmake/version.h.in ${JINJA2CPP_GENERATED_INCLUDE_DIR}/jinja2cpp/version.h @ONLY)
# jinja2cpp/features.h: the build options a user's code can test, and the transformers version the
# chat-template preset follows, read from the pin of its test oracle
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test/chat_templates/requirements.txt)
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/test/chat_templates/requirements.txt JINJA2CPP_CHAT_TEMPLATES_TRANSFORMERS_LINE REGEX "^transformers==[0-9]")
if(NOT JINJA2CPP_CHAT_TEMPLATES_TRANSFORMERS_LINE)
    message(FATAL_ERROR "Cannot read the transformers pin from test/chat_templates/requirements.txt")
endif()
string(REGEX REPLACE "^transformers==([^ #;]+).*" "\\1" JINJA2CPP_CHAT_TEMPLATES_TRANSFORMERS "${JINJA2CPP_CHAT_TEMPLATES_TRANSFORMERS_LINE}")
configure_file(cmake/features.h.in ${JINJA2CPP_GENERATED_INCLUDE_DIR}/jinja2cpp/features.h @ONLY)

target_sources(${LIB_TARGET_NAME}
    PUBLIC FILE_SET HEADERS
    FILES ${PublicHeaders} ${JINJA2CPP_GENERATED_INCLUDE_DIR}/jinja2cpp/version.h ${JINJA2CPP_GENERATED_INCLUDE_DIR}/jinja2cpp/features.h
    BASE_DIRS include ${JINJA2CPP_GENERATED_INCLUDE_DIR}
)

string(TOUPPER "${CMAKE_BUILD_TYPE}" BUILD_CFG_NAME)
set(CURRENT_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${BUILD_CFG_NAME}}")

set(JINJA2CPP_EXTRA_LIBS "" CACHE STRING "You can pass some libs that could used during link stage")
set(JINJA2CPP_PUBLIC_LIBS "${JINJA2CPP_EXTRA_LIBS}")
separate_arguments(JINJA2CPP_PUBLIC_LIBS)
if (JINJA2CPP_WITH_COVERAGE)
    target_compile_options(
        ${JINJA2CPP_COVERAGE_TARGET}
        INTERFACE
        -g -O0
    )
    list(APPEND JINJA2CPP_PUBLIC_LIBS ${JINJA2CPP_COVERAGE_TARGET})
endif()
if (NOT JINJA2CPP_WITH_SANITIZERS STREQUAL "none")
    target_compile_options(
        ${JINJA2CPP_SANITIZE_TARGET}
        INTERFACE
        -g -O2
    )
    list(APPEND JINJA2CPP_PUBLIC_LIBS ${JINJA2CPP_SANITIZE_TARGET})
endif()

set(JINJA2CPP_PRIVATE_LIBS "${JINJA2CPP_PRIVATE_LIBS}")
include(thirdparty/CMakeLists.txt)


if (JINJA2CPP_STRICT_WARNINGS)
    if (UNIX)
        # Shared by GCC and Clang; dependencies come in as system headers (thirdparty/CMakeLists.txt)
        set(_strict_warnings -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
            -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Wimplicit-fallthrough -Werror)
        # A profile-guided build (bench/README.md) changes GCC's inlining enough for a false
        # -Warray-bounds in vendored code (robin_hood.h, before 0231); keep it a warning. GCC 13 Release also
        # reports a false -Wmaybe-uninitialized in expected-lite's move assignment (ParseResult);
        # boost_variant used to hand this flag to the library as an INTERFACE option (0229)
        set(GCC_CXX_FLAGS ${GCC_CXX_FLAGS} ${_strict_warnings} -Wno-error=array-bounds
            -Wno-error=maybe-uninitialized)
        # GCC 15 (Ubuntu 26.04) reports a stringop-overflow in MapCase's std::transform into a small string
        # buffer: it cannot relate the loop's end to the buffer's size (docs/tasks/0681). An index loop that
        # it can bound costs Render/filters +1.7% instructions, so the diagnostic stays a warning there.
        if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
            set(GCC_CXX_FLAGS ${GCC_CXX_FLAGS} -Wno-error=stringop-overflow)
        endif ()
        # -Wthread-safety checks the lock annotations of src/thread_annotations.h (docs/tasks/0343)
        set(CLANG_CXX_FLAGS ${CLANG_CXX_FLAGS} ${_strict_warnings} -Wthread-safety -Wno-unused-command-line-argument)
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        # Dependencies come in as system headers (thirdparty/CMakeLists.txt), which /W4 leaves alone
        set(MSVC_CXX_FLAGS ${MSVC_CXX_FLAGS} /W4 /WX /external:W0)
    endif ()
endif ()
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    set(JINJA2CPP_TARGET_CXX_FLAGS ${GCC_CXX_FLAGS})
elseif (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(JINJA2CPP_TARGET_CXX_FLAGS ${CLANG_CXX_FLAGS})
elseif (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    set(JINJA2CPP_TARGET_CXX_FLAGS ${MSVC_CXX_FLAGS})
endif ()
target_compile_options(${LIB_TARGET_NAME} PRIVATE ${JINJA2CPP_TARGET_CXX_FLAGS})
# For the targets that compile nlohmann_json's and GoogleTest's templates (tests, tool, examples): MSVC's
# code generator reports C4702 (unreachable code) in them, where /external:W0 no longer applies. The
# library and the C API keep it, so unreachable code of our own fails their build (docs/tasks/0174)
set(JINJA2CPP_DEPENDENT_CXX_FLAGS ${JINJA2CPP_TARGET_CXX_FLAGS})
if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC" AND JINJA2CPP_STRICT_WARNINGS)
    list(APPEND JINJA2CPP_DEPENDENT_CXX_FLAGS /wd4702)
endif ()
if (JINJA2CPP_TLS_INITIAL_EXEC AND UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${LIB_TARGET_NAME} PRIVATE -ftls-model=initial-exec)
endif ()
# Every function and object in a section of its own, so that a program linked with --gc-sections
# (-dead_strip on Apple) drops the parts of the library it never reaches, and the shared library
# drops them itself. The static hello world of bench/footprint: 9271 -> 6226 KiB with GCC 13
# (docs/tasks/0699). MSVC and clang-cl: /O2 already implies /Gy, and the linker's /OPT:REF is on in Release.
# Not in a sanitizer build, which nobody ships for size: with GCC 14 and ASan the CI runner was shut down
# twice near the end of the build, at the test programs' links (PR #1178)
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC AND (NOT JINJA2CPP_WITH_SANITIZERS OR JINJA2CPP_WITH_SANITIZERS STREQUAL "none"))
    target_compile_options(${LIB_TARGET_NAME} PRIVATE -ffunction-sections -fdata-sections)
    if (JINJA2CPP_BUILD_SHARED)
        if (APPLE)
            target_link_options(${LIB_TARGET_NAME} PRIVATE -Wl,-dead_strip)
        else ()
            target_link_options(${LIB_TARGET_NAME} PRIVATE -Wl,--gc-sections)
        endif ()
    endif ()
endif ()
# GCC stops inlining in a file once inlining has grown it by inline-unit-growth percent (40 by default) of
# its size, so a hot helper in one of these files could become a call because unrelated code there shrank:
# moving one error message out of line cost Render 4 to 8% (docs/tasks/0709). The files a render spends its
# time in get a larger share, the smallest that keeps every case of bench/count.py; the other files keep the
# default, which costs no speed there and is smaller. Clang and MSVC have no such budget.
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    foreach (_jinja2cpp_budget expression_evaluator:100 filters:100 function_base:60 internal_value:90 serialize_filters:100
             statements:80 testers:75 value_methods:50)
        string(REPLACE ":" ";" _jinja2cpp_budget "${_jinja2cpp_budget}")
        list(GET _jinja2cpp_budget 0 _jinja2cpp_file)
        list(GET _jinja2cpp_budget 1 _jinja2cpp_growth)
        set_property(SOURCE src/${_jinja2cpp_file}.cpp APPEND PROPERTY COMPILE_OPTIONS "--param=inline-unit-growth=${_jinja2cpp_growth}")
    endforeach ()
endif ()
# Calls between the shared library's own exported functions go direct, not through the PLT, and may be
# inlined: a program cannot interpose them (LD_PRELOAD), as it cannot the hidden ones. Load/plain_text
# -4% (docs/tasks/0514)
if (JINJA2CPP_BUILD_SHARED AND UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${LIB_TARGET_NAME} PRIVATE -fno-semantic-interposition)
endif ()


# The built-in big-integer backend: header-only and private, so consumers need nothing for it
if ("${JINJA2CPP_WITH_BIGINT}" STREQUAL "boost")
    # The adapter header is the jinja2cpp::boost_multiprecision component, which links the
    # library, so the library takes its include directory rather than the target
    list(APPEND JINJA2CPP_PRIVATE_LIBS $<BUILD_INTERFACE:jinja2cpp_boost_mp_headers>)
    target_include_directories(${LIB_TARGET_NAME} PRIVATE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/bindings/boost_multiprecision/include>)
    target_compile_definitions(${LIB_TARGET_NAME} PRIVATE JINJA2CPP_WITH_BIGINT_BOOST)
endif()
message(STATUS "Jinja2C++ built-in big-integer backend: ${JINJA2CPP_WITH_BIGINT}")

target_link_libraries(
        ${LIB_TARGET_NAME}
    PUBLIC
        ${JINJA2CPP_PUBLIC_LIBS}
    PRIVATE
        ${JINJA2CPP_PRIVATE_LIBS}
)

target_include_directories(
        ${LIB_TARGET_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# Result<T> is expected-lite's own nonstd::expected at every standard (docs/api-2.0.md,
# decision 4): one type for library and consumers, and Clang 18 with libstdc++ at C++23
# has an <expected> header but no std::expected in it.
target_compile_definitions(
        ${LIB_TARGET_NAME}
    PUBLIC
        nsel_CONFIG_SELECT_EXPECTED=nsel_EXPECTED_NONSTD
)
if (JINJA2CPP_CHECK_SLOTS)
    target_compile_definitions(${LIB_TARGET_NAME} PUBLIC JINJA2CPP_CHECK_SLOTS)
endif ()
# Public within the build: the tests include src/ headers whose inline code has trace hooks
if (JINJA2CPP_CELL_TRACE)
    target_compile_definitions(${LIB_TARGET_NAME} PUBLIC "$<BUILD_INTERFACE:JINJA2CPP_CELL_TRACE>")
endif ()
if (NOT JINJA2CPP_WITH_UNICODE_NAMES)
    set_source_files_properties(src/unicode_names.cpp PROPERTIES COMPILE_DEFINITIONS JINJA2CPP_NO_UNICODE_NAMES)
endif ()
# The level is part of the node layout's checks, so every target that includes src/ takes it
# from the library; installed consumers never include src/ and never see it
string(TOUPPER "${JINJA2CPP_NODEREF_CHECKS}" _noderef_checks)
if (_noderef_checks STREQUAL "OFF")
    set(_noderef_level 0)
elseif (_noderef_checks STREQUAL "ON")
    set(_noderef_level 1)
elseif (_noderef_checks STREQUAL "FULL")
    set(_noderef_level 2)
elseif (_noderef_checks STREQUAL "")
    if (NOT JINJA2CPP_WITH_SANITIZERS STREQUAL "none" OR JINJA2CPP_BUILD_FUZZERS)
        set(_noderef_level 2)
        set(_noderef_checks "FULL")
    else ()
        set(_noderef_level "$<IF:$<CONFIG:Debug>,2,1>")
        set(_noderef_checks "FULL in Debug, else ON")
    endif ()
else ()
    message(FATAL_ERROR "JINJA2CPP_NODEREF_CHECKS is OFF, ON, FULL or empty, not '${JINJA2CPP_NODEREF_CHECKS}'")
endif ()
message(STATUS "Jinja2C++ node reference checks: ${_noderef_checks}")
target_compile_definitions(${LIB_TARGET_NAME} PUBLIC "$<BUILD_INTERFACE:JINJA2CPP_NODEREF_CHECKS_LEVEL=${_noderef_level}>")
# The same for the checks of src/contracts.h (docs/tasks/0265)
string(TOUPPER "${JINJA2CPP_CONTRACT_CHECKS}" _contract_checks)
if (_contract_checks STREQUAL "OFF")
    set(_contract_level 0)
elseif (_contract_checks STREQUAL "ON")
    set(_contract_level 1)
elseif (_contract_checks STREQUAL "FULL")
    set(_contract_level 2)
elseif (_contract_checks STREQUAL "")
    if (NOT JINJA2CPP_WITH_SANITIZERS STREQUAL "none" OR JINJA2CPP_BUILD_FUZZERS)
        set(_contract_level 2)
        set(_contract_checks "FULL")
    else ()
        set(_contract_level "$<IF:$<CONFIG:Debug>,2,1>")
        set(_contract_checks "FULL in Debug, else ON")
    endif ()
else ()
    message(FATAL_ERROR "JINJA2CPP_CONTRACT_CHECKS is OFF, ON, FULL or empty, not '${JINJA2CPP_CONTRACT_CHECKS}'")
endif ()
message(STATUS "Jinja2C++ contract checks: ${_contract_checks}")
target_compile_definitions(${LIB_TARGET_NAME} PUBLIC "$<BUILD_INTERFACE:JINJA2CPP_CONTRACT_CHECKS_LEVEL=${_contract_level}>")
if (JINJA2CPP_LANGUAGE_CONTRACTS)
    include(CheckCXXCompilerFlag)
    include(CheckCXXSourceCompiles)
    check_cxx_compiler_flag("-fcontracts" JINJA2CPP_HAS_FCONTRACTS)
    check_cxx_source_compiles("int f(int x) { contract_assert(x > 0); return x; } int main() { return f(1) - 1; }" JINJA2CPP_HAS_CONTRACT_ASSERT)
    if (JINJA2CPP_HAS_CONTRACT_ASSERT OR JINJA2CPP_HAS_FCONTRACTS)
        message(STATUS "Jinja2C++ language contracts: ON")
        target_compile_definitions(${LIB_TARGET_NAME} PUBLIC "$<BUILD_INTERFACE:JINJA2CPP_USE_LANGUAGE_CONTRACTS>")
        if (JINJA2CPP_HAS_FCONTRACTS)
            target_compile_options(${LIB_TARGET_NAME} PUBLIC "$<BUILD_INTERFACE:-fcontracts>")
        endif ()
    else ()
        message(WARNING "JINJA2CPP_LANGUAGE_CONTRACTS is ON, but this compiler has no contracts (P2900); using the macros' own checks")
    endif ()
endif ()
if (JINJA2CPP_HARDENING)
    include(hardening)
    jinja2cpp_apply_hardening(${LIB_TARGET_NAME})
else ()
    message(STATUS "Jinja2C++ hardening: off")
endif ()
if (JINJA2CPP_BUILD_SHARED)
    target_compile_definitions(${LIB_TARGET_NAME} PRIVATE -DJINJA2CPP_BUILD_AS_SHARED PUBLIC -DJINJA2CPP_LINK_AS_SHARED)
endif ()

set_target_properties(${LIB_TARGET_NAME} PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 2
    # Only what JINJA2CPP_EXPORT marks leaves the shared library, as on Windows
    # (config.h), so internal changes do not show as ABI changes (docs/tasks/0076)
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)
# Nor do the static dependencies linked into it (fmt in the internal mode)
if (JINJA2CPP_BUILD_SHARED AND UNIX AND NOT APPLE)
    target_link_options(${LIB_TARGET_NAME} PRIVATE "LINKER:--exclude-libs,ALL")
endif ()
# An installed shared library finds the shared dependencies installed next to it
if (APPLE)
    set_target_properties(${LIB_TARGET_NAME} PROPERTIES INSTALL_RPATH "@loader_path")
elseif (UNIX)
    set_target_properties(${LIB_TARGET_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")
endif ()

set_target_properties(${LIB_TARGET_NAME} PROPERTIES
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
)
# Consumers get at least the floor the public headers need.
target_compile_features(${LIB_TARGET_NAME} PUBLIC cxx_std_17)

# One ".." per component of the relative pkgconfig directory (file(RELATIVE_PATH) rejects
# "/" as a full path on Windows)
string(REGEX REPLACE "[^/]+" ".." JINJA2CPP_PC_PREFIX_REL "${CMAKE_INSTALL_LIBDIR}/pkgconfig")
set(JINJA2CPP_PC_CFLAGS "-Dnsel_CONFIG_SELECT_EXPECTED=nsel_EXPECTED_NONSTD")
if (JINJA2CPP_BUILD_SHARED)
    string(APPEND JINJA2CPP_PC_CFLAGS " -DJINJA2CPP_LINK_AS_SHARED")
endif ()
set(JINJA2CPP_PC_REQUIRES_PRIVATE "")
set(JINJA2CPP_PC_LIBS_PRIVATE "")
if (JINJA2CPP_CONFIG_DEPS_MODE STREQUAL "internal")
    set(JINJA2CPP_PC_REQUIRES_PRIVATE "fmt")
else ()
    # A static library's consumer links fmt itself, in these modes the packager's (docs/tasks/0742)
    if (NOT JINJA2CPP_BUILD_SHARED)
        set(JINJA2CPP_PC_REQUIRES_PRIVATE "fmt")
    endif ()
    # nonstd/expected.hpp is included by the public headers and an external package does not carry it
    # (docs/tasks/0680). The pkg-config consumer gets the include directory expected-lite was found in,
    # unless that is a compiler default; a distribution whose expected-lite ships a .pc can name the
    # module instead (-DJINJA2CPP_PC_EXPECTED_LITE_MODULE=expected-lite).
    set(JINJA2CPP_PC_EXPECTED_LITE_MODULE "" CACHE STRING
        "pkg-config module of expected-lite to require from jinja2cpp.pc in the external deps modes; empty adds its include directory to Cflags")
    if (NOT JINJA2CPP_PC_EXPECTED_LITE_MODULE AND TARGET nonstd::expected-lite)
        get_target_property(_pc_expected_dirs nonstd::expected-lite INTERFACE_INCLUDE_DIRECTORIES)
        foreach (_dir IN LISTS _pc_expected_dirs)
            # Conan's CMakeDeps writes the directory per configuration: $<$<CONFIG:Release>:/path>
            if (_dir MATCHES "^\\$<\\$<CONFIG:[A-Za-z]+>:([^$<>]+)>$")
                set(_dir "${CMAKE_MATCH_1}")
            endif ()
            if (_dir AND NOT _dir MATCHES "^(/usr/include|/usr/local/include|\\$<)")
                string(APPEND JINJA2CPP_PC_CFLAGS " -I${_dir}")
            endif ()
        endforeach ()
    endif ()
endif ()
set(JINJA2CPP_PC_REQUIRES "${JINJA2CPP_PC_EXPECTED_LITE_MODULE}")
configure_file(jinja2cpp.pc.in ${CMAKE_BINARY_DIR}/jinja2cpp.pc @ONLY)

set(JINJA2CPP_INSTALL_CONFIG_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/jinja2cpp")
add_subdirectory(bindings)

if (JINJA2CPP_BUILD_CLI)
    add_subdirectory(tools/cli)
endif ()

if (JINJA2CPP_BUILD_TESTS)
    enable_testing()

    CollectSources(TestSources TestHeaders ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/test)
    set(JINJA2CPP_TEST_SOURCES
        test/autoescape_test.cpp
        test/basic_tests.cpp
        test/big_int_test.cpp
        test/borrowed_cells_globals_test.cpp
        test/borrowed_cells_test.cpp
        test/containers_api_test.cpp
        test/contracts_test.cpp
        test/debug_containers_test.cpp
        test/decimal_locale_test.cpp
        test/embedding_lifecycle_reentry_test.cpp
        test/embedding_lifecycle_test.cpp
        test/embedding_lifecycle_threads_test.cpp
        test/embedding_lifecycle_values_test.cpp
        test/errors_test.cpp
        test/expressions_test.cpp
        test/extends_test.cpp
        test/filesystem_handler_test.cpp
        test/filters_test.cpp
        test/float_value_test.cpp
        test/forloop_test.cpp
        test/fwd_test.cpp
        test/global_functions_test.cpp
        test/helpers_tests.cpp
        test/public_host_object_test.cpp
        test/public_sandbox_policy_test.cpp
        test/sandbox_policy_test.cpp
        test/shared_value_test.cpp
        test/stable_sort_values_test.cpp
        test/i18n_test.cpp
        test/limits_test.cpp
        test/if_test.cpp
        test/import_test.cpp
        test/literals_test.cpp
        test/includes_test.cpp
        test/internal_value_test.cpp
        test/json_reader_test.cpp
        test/macro_test.cpp
        test/output_test.cpp
        test/metadata_test.cpp
        test/name_map_test.cpp
        test/name_resolver_test.cpp
        test/node_arena_test.cpp
        test/arena_switch_test.cpp
        test/ordered_map_test.cpp
        test/params_table_test.cpp
        test/recursion_limits_test.cpp
        test/referenced_templates_test.cpp
        test/set_index_test.cpp
        test/slot_frame_test.cpp
        test/statements_tets.cpp
        test/support_types_test.cpp
        test/template_api_test.cpp
        test/template_env_test.cpp
        test/template_module_test.cpp
        test/test_data
        test/test_tools.h
        test/testers_test.cpp
        test/text_search_test.cpp
        test/tojson_filter_test.cpp
        test/undeclared_variables_test.cpp
        test/undefined_test.cpp
        test/user_callable_test.cpp
        test/v1_names_test.cpp
        test/value_deep_test.cpp
        test/value_ptr_test.cpp
        test/windows_debug_reports.cpp
        test/parity/parity_test.cpp
    )
    if (JINJA2CPP_WITH_CHAT_TEMPLATES)
        list(APPEND JINJA2CPP_TEST_SOURCES test/chat_templates/chat_template_test.cpp test/chat_template_preset_test.cpp)
    endif ()
    add_executable(jinja2cpp_tests ${JINJA2CPP_TEST_SOURCES})
    # Suspendable renders run on the Python module's fiber switch (docs/tasks/0457)
    include(python/src/fiber/fiber.cmake)
    target_sources(jinja2cpp_tests PRIVATE test/suspendable_render_test.cpp)
    target_link_libraries(jinja2cpp_tests jinja2cpp_fiber)
    target_compile_options(jinja2cpp_tests PRIVATE ${JINJA2CPP_DEPENDENT_CXX_FLAGS})
    # The parity corpus reads its cases with nlohmann::json and copies each context through the
    # binding's ToValue, whatever JINJA2CPP_TEST_BINDINGS lists
    target_link_libraries(jinja2cpp_tests gtest gmock gtest_main
        jinja2cpp::nlohmann_json ${LIB_TARGET_NAME} ${EXTRA_TEST_LIBS} ${JINJA2CPP_PRIVATE_LIBS})
    # The Boost big-integer adapter is checked in every build (standalone Multiprecision, see
    # thirdparty/CMakeLists.txt); the built-in one only in boost builds
    target_link_libraries(jinja2cpp_tests jinja2cpp::boost_multiprecision)
    # The JSON adapter contract on toy traits, in every build; each binding in
    # JINJA2CPP_TEST_BINDINGS runs the same conformance suite (docs/tasks/0311)
    target_sources(jinja2cpp_tests PRIVATE test/binding/json_adapter_test.cpp)
    foreach (_binding IN LISTS JINJA2CPP_TEST_BINDINGS)
        target_sources(jinja2cpp_tests PRIVATE test/binding/${_binding}_binding_test.cpp)
        target_link_libraries(jinja2cpp_tests jinja2cpp::${_binding})
    endforeach ()
    # The command-line tool (tools/cli, docs/tasks/0619): its options in process, and the binary itself
    if (JINJA2CPP_BUILD_CLI)
        target_sources(jinja2cpp_tests PRIVATE test/cli/cli_test.cpp)
        target_link_libraries(jinja2cpp_tests jinja2cpp_cli_lib)
        add_test(NAME jinja2cpp_cli_binary COMMAND jinja2cpp_cli --version)
        set_tests_properties(jinja2cpp_cli_binary PROPERTIES PASS_REGULAR_EXPRESSION "^jinja2cpp [0-9]+\\.[0-9]+")
    endif ()
    if (NOT JINJA2CPP_WITH_UNICODE_NAMES)
        target_compile_definitions(jinja2cpp_tests PRIVATE JINJA2CPP_NO_UNICODE_NAMES)
    endif ()
    if ("${JINJA2CPP_WITH_BIGINT}" STREQUAL "boost")
        target_compile_definitions(jinja2cpp_tests PRIVATE JINJA2CPP_WITH_BIGINT_BOOST)
    endif ()

    set_target_properties(jinja2cpp_tests PROPERTIES
            CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON)

    # fwd.h must repeat each type's class-key (MSVC mangles it, C4099)
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set_source_files_properties(test/fwd_test.cpp PROPERTIES COMPILE_OPTIONS "-Wmismatched-tags")
    endif ()

    if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        target_compile_options(jinja2cpp_tests PRIVATE /bigobj)
        # RecursionLimitsTest renders 200 nested macro calls, which Python Jinja2 accepts;
        # Debug builds need more than the default 1 MiB stack for that (docs/tasks/0003)
        target_link_options(jinja2cpp_tests PRIVATE /STACK:8388608)
    endif ()

    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/test_data/simple_template1.j2tpl
        COMMAND ${CMAKE_COMMAND} ARGS -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/test/test_data ${CMAKE_CURRENT_BINARY_DIR}/test_data
        MAIN_DEPENDENCY ${CMAKE_CURRENT_SOURCE_DIR}/test/test_data/simple_template1.j2tpl
        COMMENT "Copy test data to the destination dir"
    )

    add_custom_target(CopyTestData ALL
        DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/test_data/simple_template1.j2tpl
    )

    add_dependencies(jinja2cpp_tests CopyTestData)

    # The unit tests in four parts (gtest's sharding), so that `ctest --parallel` spreads them over the cores
    # (docs/tasks/0162). Tests that compare times, or that share files in test_data/, run alone in the serial part
    set(JINJA2CPP_SERIAL_TESTS "LimitsScalingTest.*:Limits/LongStepTest.*:LimitsEnvTest.RenderTime:ErrorsLongLineTest.*:FilesystemHandlerTest.*")
    foreach (_shard RANGE 3)
        add_test(NAME jinja2cpp_tests_${_shard}
            COMMAND jinja2cpp_tests "--gtest_filter=-Parity*:ChatTemplate*:${JINJA2CPP_SERIAL_TESTS}")
        set_tests_properties(jinja2cpp_tests_${_shard} PROPERTIES
            ENVIRONMENT "GTEST_TOTAL_SHARDS=4;GTEST_SHARD_INDEX=${_shard}")
    endforeach ()
    add_test(NAME jinja2cpp_tests_serial COMMAND jinja2cpp_tests "--gtest_filter=${JINJA2CPP_SERIAL_TESTS}")
    set_tests_properties(jinja2cpp_tests_serial PROPERTIES RUN_SERIAL TRUE)

    # Differential corpus against Python Jinja2, see test/parity/README.md
    add_test(NAME jinja2cpp_parity COMMAND jinja2cpp_tests --gtest_filter=Parity*)
    # The same suite against another Python Jinja2, when JINJA2CPP_TEST_ORACLE asks (docs/tasks/0186)
    include(cmake/parity_oracle.cmake)
    # Hugging Face chat templates against transformers, see test/chat_templates/README.md
    if (JINJA2CPP_WITH_CHAT_TEMPLATES)
        add_test(NAME jinja2cpp_chat_templates COMMAND jinja2cpp_tests --gtest_filter=ChatTemplate*)
    endif ()
    # Every jinja2 symbol the library defines is in the inline ABI namespace v2 (docs/tasks/0076)
    if (CMAKE_NM AND NOT MSVC)
        add_test(NAME jinja2cpp_abi_namespace
            COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DLIBRARY=$<TARGET_FILE:jinja2cpp>
                -P ${CMAKE_CURRENT_SOURCE_DIR}/test/abi_symbols.cmake)
    endif ()

    # The 1.x to 2.0 migration script (docs/tasks/0077). The parser test needs only Python; the
    # round trip migrates a 1.x style translation unit and rebuilds it without deprecation warnings
    find_package(Python3 COMPONENTS Interpreter)
    if (Python3_Interpreter_FOUND)
        set(JINJA2CPP_MIGRATION_DIR ${CMAKE_CURRENT_SOURCE_DIR}/test/migration)
        add_test(NAME jinja2cpp_migration_parser
            COMMAND ${Python3_EXECUTABLE} ${JINJA2CPP_MIGRATION_DIR}/test_migrate_parser.py)
        # The fixture is compiled with deprecation warnings on and not as errors: the test reads them
        file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/migration)
        configure_file(${JINJA2CPP_MIGRATION_DIR}/legacy_api_1x.cpp ${CMAKE_BINARY_DIR}/migration/legacy_api.cpp COPYONLY)
        add_library(jinja2cpp_migration_fixture OBJECT EXCLUDE_FROM_ALL ${CMAKE_BINARY_DIR}/migration/legacy_api.cpp)
        target_link_libraries(jinja2cpp_migration_fixture PRIVATE ${LIB_TARGET_NAME})
        set_target_properties(jinja2cpp_migration_fixture PROPERTIES
                CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
                CXX_STANDARD_REQUIRED ON)
        if (MSVC)
            # C4996 is a level 3 warning; /WX- undoes a /WX from the environment; with columns the
            # script can place two calls of one name on a line
            target_compile_options(jinja2cpp_migration_fixture PRIVATE /W3 /WX- /diagnostics:column)
        else ()
            target_compile_options(jinja2cpp_migration_fixture PRIVATE -Wdeprecated-declarations -Wno-error)
        endif ()
        add_test(NAME jinja2cpp_migration
            COMMAND ${Python3_EXECUTABLE} ${JINJA2CPP_MIGRATION_DIR}/run_migration_test.py
                --build-dir ${CMAKE_BINARY_DIR} --config $<CONFIG>)
        # Rebuilds the fixture in the build tree, so it cannot run beside another build step
        set_tests_properties(jinja2cpp_migration PROPERTIES RUN_SERIAL TRUE)
    endif ()

    # Replaces the global operator new, so it cannot share the main test binary (docs/tasks/0253).
    # The TSan and MSan runtimes define operator new themselves, so those builds go without it.
    if (NOT JINJA2CPP_WITH_SANITIZERS MATCHES "thread|memory")
        add_executable(jinja2cpp_alloc_tests test/allocation_failure_test.cpp)
        target_compile_options(jinja2cpp_alloc_tests PRIVATE ${JINJA2CPP_DEPENDENT_CXX_FLAGS})
        # nlohmann::json: views of a document the host keeps (docs/tasks/0279)
        target_link_libraries(jinja2cpp_alloc_tests gtest gtest_main jinja2cpp::nlohmann_json ${LIB_TARGET_NAME} ${EXTRA_TEST_LIBS} ${JINJA2CPP_PRIVATE_LIBS})
        set_target_properties(jinja2cpp_alloc_tests PROPERTIES
                CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
                CXX_STANDARD_REQUIRED ON)
        # After the parity run, whose output would push this one out of the CI log tail
        add_test(NAME jinja2cpp_alloc_tests COMMAND jinja2cpp_alloc_tests)
        # Again with every allocation after the failing one failing too: memory stays spent (docs/tasks/0256)
        add_test(NAME jinja2cpp_alloc_tests_exhausted COMMAND jinja2cpp_alloc_tests)
        set_tests_properties(jinja2cpp_alloc_tests_exhausted PROPERTIES ENVIRONMENT JINJA2CPP_ALLOC_EXHAUSTED=1)
    endif()

    target_compile_definitions(jinja2cpp_tests
        PUBLIC
            -DJINJA2CPP_PARITY_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test/parity"
            -DJINJA2CPP_CHAT_TEMPLATES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test/chat_templates"
    )

    # Adapters for LLM runtimes (docs/tasks/0620): built and run so that they cannot rot
    if (JINJA2CPP_WITH_CHAT_TEMPLATES AND "nlohmann_json" IN_LIST JINJA2CPP_TEST_BINDINGS)
        add_subdirectory(examples/llm)
    endif ()
endif ()

if (JINJA2CPP_BUILD_C_API)
    include(cmake/c_api.cmake)
endif ()

if (JINJA2CPP_BUILD_BENCHMARKS)
    add_subdirectory(bench)
endif ()

if (JINJA2CPP_BUILD_PYTHON)
    add_subdirectory(python)
endif ()

if (JINJA2CPP_BUILD_TESTS OR JINJA2CPP_BUILD_FUZZERS)
    add_subdirectory(fuzz)
endif ()

# The package is generated by install(EXPORT) (docs/tasks/0068); cmake/public/ only adds
# the find_dependency calls for what the exported targets refer to.
if(JINJA2CPP_INSTALL)
    install(
        TARGETS
            ${LIB_TARGET_NAME}
        EXPORT
            InstallTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        FILE_SET HEADERS
    )

    install(
        FILES
            ${CMAKE_BINARY_DIR}/jinja2cpp.pc
        DESTINATION
            ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )

    # The library's license and the notices of the third-party code and data it carries
    # (docs/licensing.md, docs/tasks/0226)
    install(
        FILES
            LICENSE
            THIRD-PARTY-NOTICES.txt
        DESTINATION
            ${CMAKE_INSTALL_DOCDIR}
    )

    # The library SBOM, generated from sbom/components.json by scripts/sbom.py (docs/tasks/0187)
    install(
        FILES
            sbom/jinja2cpp.cdx.json
            sbom/jinja2cpp.spdx.json
        DESTINATION
            ${CMAKE_INSTALL_DOCDIR}/sbom
    )

    install(
        EXPORT
            InstallTargets
        FILE
            jinja2cpp-targets.cmake
        NAMESPACE
            jinja2cpp::
        DESTINATION
            ${JINJA2CPP_INSTALL_CONFIG_DIR}
    )

    if (JINJA2CPP_BUILD_SHARED)
        set(JINJA2CPP_BUILD_SHARED_BOOL TRUE)
    else ()
        set(JINJA2CPP_BUILD_SHARED_BOOL FALSE)
    endif ()
    if (NOT JINJA2CPP_BUILD_SHARED OR BUILD_SHARED_LIBS OR NOT JINJA2CPP_CONFIG_DEPS_MODE STREQUAL "internal")
        set(JINJA2CPP_EXPORT_PRIVATE_DEPS TRUE)
    else ()
        set(JINJA2CPP_EXPORT_PRIVATE_DEPS FALSE)
    endif ()
    # The CRT kind the library was built for: static (/MT), dll (/MD) or empty (not MSVC, or not
    # chosen through JINJA2CPP_MSVC_RUNTIME_TYPE); the package file refuses a consumer of the
    # other kind at configure time (docs/tasks/0667)
    set(JINJA2CPP_PACKAGE_MSVC_RUNTIME "")
    # A caller's value may be a generator expression that only the build resolves (vcpkg's ends in one
    # for the DLL suffix): then the kind is left empty and nothing is refused (docs/tasks/0742)
    if (JINJA2CPP_MSVC_RUNTIME_LIBRARY MATCHES "^MultiThreaded(Debug|\\$<\\$<CONFIG:Debug>:Debug>)?(DLL)?$")
        if (JINJA2CPP_MSVC_RUNTIME_LIBRARY MATCHES "DLL$")
            set(JINJA2CPP_PACKAGE_MSVC_RUNTIME "dll")
        else ()
            set(JINJA2CPP_PACKAGE_MSVC_RUNTIME "static")
        endif ()
    endif ()
    configure_package_config_file(
        cmake/public/jinja2cpp-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-config.cmake
        INSTALL_DESTINATION ${JINJA2CPP_INSTALL_CONFIG_DIR}
    )
    configure_file(
        cmake/public/jinja2cpp-config-deps-${JINJA2CPP_CONFIG_DEPS_MODE}.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-config-deps.cmake
        @ONLY
    )
    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-config-version.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-config.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-config-deps.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-config-version.cmake
        DESTINATION
            ${JINJA2CPP_INSTALL_CONFIG_DIR}
    )
endif()
