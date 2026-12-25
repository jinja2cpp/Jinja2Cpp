# Google Benchmark suite, see bench/README.md and docs/tasks/0011
add_executable(jinja2cpp_bench jinja2cpp_bench.cpp)
target_link_libraries(jinja2cpp_bench
    benchmark::benchmark nlohmann_json::nlohmann_json jinja2cpp::nlohmann_json)
set_target_properties(jinja2cpp_bench PROPERTIES
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON)
target_compile_definitions(jinja2cpp_bench
    PRIVATE JINJA2CPP_BENCH_CASES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/cases")

# gperftools CPU and heap profiles of one benchmark (--count with --cpu-profile/--heap-profile)
option(JINJA2CPP_BENCH_WITH_GPERFTOOLS "Link jinja2cpp_bench with gperftools (libprofiler, tcmalloc)" OFF)
if (JINJA2CPP_BENCH_WITH_GPERFTOOLS)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GPERFTOOLS REQUIRED IMPORTED_TARGET libprofiler libtcmalloc)
    target_link_libraries(jinja2cpp_bench PkgConfig::GPERFTOOLS)
    target_compile_definitions(jinja2cpp_bench PRIVATE JINJA2CPP_BENCH_GPERFTOOLS)
endif ()

# Other C++ engines on the same cases (docs/tasks/0120): fetched only when enabled
option(JINJA2CPP_BENCH_WITH_OTHER_ENGINES
    "Build engines_bench: inja, minja, llama.cpp's engine and jinja.cpp on the bench cases (fetches them)" OFF)
if (JINJA2CPP_BENCH_WITH_OTHER_ENGINES)
    include(FetchContent)
    # Header-only; SOURCE_SUBDIR points nowhere so their own CMake projects (tests, installs)
    # stay out of this build
    FetchContent_Declare(inja
        GIT_REPOSITORY https://github.com/pantor/inja.git
        GIT_TAG 7d1b4600b68595085a949743331c2e5673f511ea # v3.5.0
        SOURCE_SUBDIR do-not-configure)
    # ochafik/minja: the maintained fork of google/minja, by its author
    FetchContent_Declare(minja
        GIT_REPOSITORY https://github.com/ochafik/minja.git
        GIT_TAG 143465ab2f924f7729a8ca5313a12fb83a106d6d # 2026-05-09
        SOURCE_SUBDIR do-not-configure)
    # llama.cpp's own engine (common/jinja, after it dropped minja in release b7756) and
    # wangzhaode/jinja.cpp, the single-header engine MNN ships (docs/tasks/0613). Only
    # their sources are used. llama.cpp is shallow-cloned at the pinned commit.
    FetchContent_Declare(llamacpp
        GIT_REPOSITORY https://github.com/ggml-org/llama.cpp.git
        GIT_TAG c15395f73c42805d9609a55749a1d4b5b2251379 # b7756
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR do-not-configure)
    FetchContent_Declare(jinjacpp
        GIT_REPOSITORY https://github.com/wangzhaode/jinja.cpp.git
        GIT_TAG a1d18d5979b3582a17883aac9c2bed2e26c7a578 # 2026-03-04
        SOURCE_SUBDIR do-not-configure)
    FetchContent_MakeAvailable(inja minja llamacpp jinjacpp)

    # One library of the four engine drivers, shared by engines_bench and robustness_driver.
    # Each engine is a translation unit of its own, so the two `jinja::` namespaces never meet.
    set(JINJA2CPP_LLAMA_JINJA_SOURCES
        lexer.cpp parser.cpp runtime.cpp value.cpp string.cpp caps.cpp)
    list(TRANSFORM JINJA2CPP_LLAMA_JINJA_SOURCES PREPEND ${llamacpp_SOURCE_DIR}/common/jinja/)
    add_library(bench_llama_jinja STATIC ${JINJA2CPP_LLAMA_JINJA_SOURCES})
    target_include_directories(bench_llama_jinja SYSTEM PUBLIC ${llamacpp_SOURCE_DIR}/common)
    target_link_libraries(bench_llama_jinja PUBLIC nlohmann_json::nlohmann_json)
    set_target_properties(bench_llama_jinja PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

    add_library(bench_engine_runners STATIC
        engines/common.cpp engines/inja_runner.cpp engines/minja_runner.cpp
        engines/llama_runner.cpp)
    target_include_directories(bench_engine_runners PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_include_directories(bench_engine_runners SYSTEM PRIVATE
        ${inja_SOURCE_DIR}/include ${minja_SOURCE_DIR}/include)
    target_link_libraries(bench_engine_runners PUBLIC nlohmann_json::nlohmann_json PRIVATE bench_llama_jinja benchmark::benchmark)
    set_target_properties(bench_engine_runners PROPERTIES
        CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
        CXX_STANDARD_REQUIRED ON)

    # jinja.cpp's header is C++11 and its own make_unique is ambiguous with std's from C++14
    # on, so its driver is a C++11 library of its own
    add_library(bench_jinjacpp_runner STATIC engines/jinja_cpp_runner.cpp)
    target_include_directories(bench_jinjacpp_runner PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_include_directories(bench_jinjacpp_runner SYSTEM PRIVATE ${jinjacpp_SOURCE_DIR} ${jinjacpp_SOURCE_DIR}/third_party)
    target_link_libraries(bench_jinjacpp_runner PUBLIC nlohmann_json::nlohmann_json)
    set_target_properties(bench_jinjacpp_runner PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
    target_link_libraries(bench_engine_runners PUBLIC bench_jinjacpp_runner)

    add_executable(engines_bench engines_bench.cpp)
    target_link_libraries(engines_bench bench_engine_runners benchmark::benchmark nlohmann_json::nlohmann_json)
    set_target_properties(engines_bench PROPERTIES
        CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
        CXX_STANDARD_REQUIRED ON)
    # inja stays on nlohmann::json (sorted keys): with INJA_DATA_TYPE=nlohmann::ordered_json
    # v3.5.0 crashes in `for i in range(n)`
    target_compile_definitions(engines_bench
        PRIVATE JINJA2CPP_BENCH_CASES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/cases")

    add_subdirectory(robustness)
endif ()

# Rust engines on the same cases (docs/tasks/0135): MiniJinja and Tera, built by cargo from
# bench/rust (versions pinned in its Cargo.lock), only when enabled
option(JINJA2CPP_BENCH_WITH_RUST_ENGINES "Build rust_engines_bench: MiniJinja and Tera on the bench cases (needs cargo)" OFF)
if (JINJA2CPP_BENCH_WITH_RUST_ENGINES)
    find_program(CARGO_EXECUTABLE cargo REQUIRED)
    # cargo tracks its own sources, so the target always runs it and it rebuilds what changed.
    # The binary: <build>/bench/rust/release/rust_engines_bench
    add_custom_target(rust_engines_bench ALL
        COMMAND ${CARGO_EXECUTABLE} build --release --locked
            --manifest-path ${CMAKE_CURRENT_SOURCE_DIR}/rust/Cargo.toml
            --target-dir ${CMAKE_CURRENT_BINARY_DIR}/rust
        USES_TERMINAL
        COMMENT "Building rust_engines_bench with cargo")
endif ()
