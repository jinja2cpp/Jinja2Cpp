# Footprint programs (docs/tasks/0615, bench/README.md "Footprint and portability"): one hello world
# per engine, so that the table of bench/footprint/run.py can measure what each engine adds to a
# program, how long it takes to build and how many headers it brings. Every target is
# EXCLUDE_FROM_ALL; run.py builds them.
#
# Two ways in:
#  - from bench/CMakeLists.txt: the Jinja2C++ program and, with JINJA2CPP_BENCH_WITH_OTHER_ENGINES, the
#    rivals' programs (the pins are bench/engines/fetch.cmake);
#  - as a project of its own (cmake -S bench/footprint), which pulls the repository in as a
#    subdirectory without tests: the Jinja2C++ program only. run.py uses it for the shared and the
#    trimmed configuration, cross-build.yml for its smoke program.
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.23.0..4.0)
    project(jinja2cpp_footprint CXX)
    set(JINJA2CPP_BUILD_TESTS OFF)
    set(JINJA2CPP_BUILD_CLI OFF)
    set(JINJA2CPP_INSTALL OFF)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. jinja2cpp)
endif ()

# The flags every program gets: what an embedder who cares about size would pass
function (jinja2cpp_footprint_program name)
    add_executable(${name} EXCLUDE_FROM_ALL ${ARGN})
    set_target_properties(${name} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
    if (NOT MSVC)
        target_compile_options(${name} PRIVATE -ffunction-sections -fdata-sections)
        if (APPLE)
            target_link_options(${name} PRIVATE -Wl,-dead_strip)
        else ()
            target_link_options(${name} PRIVATE -Wl,--gc-sections)
        endif ()
    endif ()
endfunction ()

jinja2cpp_footprint_program(footprint_baseline hello_baseline.cpp)
jinja2cpp_footprint_program(footprint_jinja2cpp hello_jinja2cpp.cpp)
target_link_libraries(footprint_jinja2cpp PRIVATE jinja2cpp)

if (JINJA2CPP_BENCH_WITH_OTHER_ENGINES AND TARGET bench_llama_jinja)
    jinja2cpp_footprint_program(footprint_inja hello_inja.cpp)
    target_include_directories(footprint_inja SYSTEM PRIVATE ${inja_SOURCE_DIR}/include)
    target_link_libraries(footprint_inja PRIVATE nlohmann_json::nlohmann_json)

    jinja2cpp_footprint_program(footprint_minja hello_minja.cpp)
    target_include_directories(footprint_minja SYSTEM PRIVATE ${minja_SOURCE_DIR}/include)
    target_link_libraries(footprint_minja PRIVATE nlohmann_json::nlohmann_json)

    jinja2cpp_footprint_program(footprint_llama hello_llama.cpp)
    target_link_libraries(footprint_llama PRIVATE bench_llama_jinja nlohmann_json::nlohmann_json)

    jinja2cpp_footprint_program(footprint_jinjacpp hello_jinjacpp.cpp)
    target_include_directories(footprint_jinjacpp SYSTEM PRIVATE ${jinjacpp_SOURCE_DIR} ${jinjacpp_SOURCE_DIR}/third_party)
    set_target_properties(footprint_jinjacpp PROPERTIES CXX_STANDARD 11)
endif ()
