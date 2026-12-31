# Fuzzing (docs/tasks/0003, fuzz/README.md).
#
# jinja2cpp_fuzz_replay is built with the tests under every compiler and runs the
# regression inputs in fuzz/regressions/ through all fuzz targets (ctest jinja2cpp_fuzz_regressions).
# With JINJA2CPP_BUILD_FUZZERS=ON (clang only) the libFuzzer binaries are built as well;
# combine it with JINJA2CPP_WITH_SANITIZERS=address+undefined.

set(_fuzz_dir ${CMAKE_CURRENT_SOURCE_DIR})

add_library(jinja2cpp_fuzz_targets STATIC ${_fuzz_dir}/fuzz_targets.cpp ${_fuzz_dir}/untrusted_targets.cpp ${_fuzz_dir}/embed_target.cpp ${_fuzz_dir}/template_mutator.cpp
                                          ${_fuzz_dir}/fuzz_common.h ${_fuzz_dir}/prompt_escape_case.h ${_fuzz_dir}/template_mutator.h)
# The embed target suspends renders on the Python module's fiber switch, as jinja2cpp_tests does, and prints fixed
# addresses (src/printed_address.h) so that its renders compare
include(${PROJECT_SOURCE_DIR}/python/src/fiber/fiber.cmake)
target_link_libraries(jinja2cpp_fuzz_targets PUBLIC ${LIB_TARGET_NAME} PRIVATE jinja2cpp_fiber)
target_include_directories(jinja2cpp_fuzz_targets PRIVATE ${PROJECT_SOURCE_DIR}/src)
set_target_properties(jinja2cpp_fuzz_targets PROPERTIES
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON)
if (JINJA2CPP_BUILD_C_API)
    target_sources(jinja2cpp_fuzz_targets PRIVATE ${_fuzz_dir}/c_api_target.cpp)
    target_link_libraries(jinja2cpp_fuzz_targets PUBLIC jinja2cpp_c)
    target_compile_definitions(jinja2cpp_fuzz_targets PUBLIC JINJA2CPP_FUZZ_C_API)
endif ()

# The JSON data target needs nlohmann_json and the tools target the command-line tool's library; a build of the tool has both
if (JINJA2CPP_BUILD_CLI)
    target_sources(jinja2cpp_fuzz_targets PRIVATE ${_fuzz_dir}/data_target.cpp ${_fuzz_dir}/tools_target.cpp)
    target_link_libraries(jinja2cpp_fuzz_targets PUBLIC jinja2cpp_cli_lib)
    target_compile_definitions(jinja2cpp_fuzz_targets PUBLIC JINJA2CPP_FUZZ_TOOLS)
endif ()

if (JINJA2CPP_BUILD_TESTS)
    add_executable(jinja2cpp_fuzz_replay ${_fuzz_dir}/replay_main.cpp)
    target_link_libraries(jinja2cpp_fuzz_replay jinja2cpp_fuzz_targets)
    # Next to jinja2cpp_tests and the shared library, which Windows looks up beside the exe
    set_target_properties(jinja2cpp_fuzz_replay PROPERTIES
        CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
        CXX_STANDARD_REQUIRED ON
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
    if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        target_link_options(jinja2cpp_fuzz_replay PRIVATE /STACK:8388608)
    endif ()
    add_test(NAME jinja2cpp_fuzz_regressions COMMAND jinja2cpp_fuzz_replay ${_fuzz_dir}/regressions)
    # The structure-aware mutator (docs/tasks/0095) over the regression inputs, its mutants through the targets that
    # bound their work
    add_test(NAME jinja2cpp_fuzz_mutator_smoke COMMAND jinja2cpp_fuzz_replay --mutate 6 ${_fuzz_dir}/regressions)

    # The allocation-failure target replaces the global operator new, so it has its own replay executable.
    # The TSan and MSan runtimes define operator new themselves, so those builds go without it (as
    # jinja2cpp_alloc_tests does)
    if (NOT JINJA2CPP_WITH_SANITIZERS MATCHES "thread|memory")
        add_executable(jinja2cpp_fuzz_alloc_replay ${_fuzz_dir}/replay_main.cpp ${_fuzz_dir}/alloc_failure_target.cpp)
        target_compile_definitions(jinja2cpp_fuzz_alloc_replay PRIVATE JINJA2CPP_FUZZ_ALLOC_REPLAY)
        # src/printed_address.h: the target prints fixed addresses so that its renders compare (docs/tasks/0641)
        target_include_directories(jinja2cpp_fuzz_alloc_replay PRIVATE ${PROJECT_SOURCE_DIR}/src)
        target_link_libraries(jinja2cpp_fuzz_alloc_replay jinja2cpp_fuzz_targets)
        set_target_properties(jinja2cpp_fuzz_alloc_replay PROPERTIES
            CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
        if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
            target_link_options(jinja2cpp_fuzz_alloc_replay PRIVATE /STACK:8388608)
        endif ()
        add_test(NAME jinja2cpp_fuzz_alloc_regressions COMMAND jinja2cpp_fuzz_alloc_replay ${_fuzz_dir}/regressions)
    endif ()
endif ()

if (JINJA2CPP_BUILD_FUZZERS)
    if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "JINJA2CPP_BUILD_FUZZERS needs clang (libFuzzer), not ${CMAKE_CXX_COMPILER_ID}")
    endif ()
    # Coverage instrumentation for everything the fuzzers reach; only the binaries link the
    # engine, libFuzzer unless JINJA2CPP_FUZZ_ENGINE names the library of another (it brings its own main).
    set(JINJA2CPP_FUZZ_ENGINE "" CACHE FILEPATH "Static library of a fuzzing engine to link instead of libFuzzer: Centipede's libcentipede_runner_static.a (docs/tasks/0754)")
    if (JINJA2CPP_FUZZ_ENGINE)
        set(_instrument -fsanitize-coverage=trace-pc-guard,pc-table,trace-cmp,trace-loads -fno-builtin)
        set(_engine_compile ${_instrument})
        set(_engine_link ${JINJA2CPP_FUZZ_ENGINE} -ldl -lrt -lpthread)
    else ()
        set(_instrument -fsanitize=fuzzer-no-link)
        set(_engine_compile -fsanitize=fuzzer)
        set(_engine_link -fsanitize=fuzzer)
    endif ()
    target_compile_options(${LIB_TARGET_NAME} PRIVATE ${_instrument})
    target_compile_options(jinja2cpp_fuzz_targets PRIVATE ${_instrument})
    set(_fuzzers parse render render_wide metadata prompt_escape untrusted host loader embed)
    # alloc_failure replaces operator new, which the TSan and MSan runtimes define themselves
    if (NOT JINJA2CPP_WITH_SANITIZERS MATCHES "thread|memory")
        list(APPEND _fuzzers alloc_failure)
    endif ()
    # Its library carries the engine, so it is instrumented as the engine is
    if (JINJA2CPP_BUILD_C_API)
        list(APPEND _fuzzers c_api)
        target_compile_options(jinja2cpp_c PRIVATE ${_instrument})
        # Its own build of the engine next to a shared C++ library (cmake/c_api.cmake)
        if (TARGET jinja2cpp_c_core)
            target_compile_options(jinja2cpp_c_core PRIVATE ${_instrument})
        endif ()
    endif ()
    if (JINJA2CPP_BUILD_CLI)
        list(APPEND _fuzzers data tools)
        target_compile_options(jinja2cpp_cli_lib PRIVATE ${_instrument})
    endif ()
    foreach (_target ${_fuzzers})
        add_executable(jinja2cpp_fuzz_${_target} ${_fuzz_dir}/fuzz_${_target}.cpp)
        if (_target STREQUAL "alloc_failure")
            target_sources(jinja2cpp_fuzz_${_target} PRIVATE ${_fuzz_dir}/alloc_failure_target.cpp)
            target_include_directories(jinja2cpp_fuzz_${_target} PRIVATE ${PROJECT_SOURCE_DIR}/src)
        endif ()
        target_link_libraries(jinja2cpp_fuzz_${_target} jinja2cpp_fuzz_targets)
        target_compile_options(jinja2cpp_fuzz_${_target} PRIVATE ${_engine_compile})
        if (JINJA2CPP_FUZZ_ENGINE)
            target_link_libraries(jinja2cpp_fuzz_${_target} ${_engine_link})
        else ()
            target_link_options(jinja2cpp_fuzz_${_target} PRIVATE ${_engine_link})
        endif ()
        set_target_properties(jinja2cpp_fuzz_${_target} PROPERTIES
            CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON)
    endforeach ()
endif ()
