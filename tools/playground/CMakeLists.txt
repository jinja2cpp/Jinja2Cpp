# The WebAssembly module of the browser playground (docs/tasks/0244), a project of its own that
# adds the repository as a subdirectory, as bench/footprint does:
#
#   emcmake cmake -S tools/playground -B build-playground -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-playground
#   node tools/playground/test.mjs build-playground
#
# The result is jinja2cpp_playground.js and jinja2cpp_playground.wasm. A native build makes a static
# library of the same code, which compiles it with the usual warnings.
cmake_minimum_required(VERSION 3.23.0..4.0)
project(jinja2cpp_playground CXX)

set(JINJA2CPP_BUILD_TESTS OFF)
set(JINJA2CPP_BUILD_CLI OFF)
set(JINJA2CPP_INSTALL OFF)
# Python's integers have any size
set(JINJA2CPP_WITH_BIGINT boost)
# The binding's JSON library
set(JINJA2CPP_FETCH_NLOHMANN_JSON ON)

if (EMSCRIPTEN)
    # Load and Render report a failure with exceptions inside the library, and Emscripten turns
    # them off unless asked. WebAssembly's own exceptions, not the JavaScript emulation
    # (-fexceptions), which puts a JavaScript frame into every call that can throw and so runs out
    # of the browser's stack after about 100 nested macro calls
    add_compile_options(-fwasm-exceptions)
    add_link_options(-fwasm-exceptions)
endif ()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. jinja2cpp)

if (EMSCRIPTEN)
    add_executable(jinja2cpp_playground playground.cpp)
    # The engine's depth checks stop at the thread's stack, so give it room to reach Jinja2's limits
    target_link_options(jinja2cpp_playground PRIVATE
        --no-entry
        -sMODULARIZE=1
        -sEXPORT_NAME=createJinja2Cpp
        -sENVIRONMENT=web,worker,node
        -sALLOW_MEMORY_GROWTH=1
        -sMAXIMUM_MEMORY=512MB
        -sSTACK_SIZE=8MB
        -sEXPORTED_FUNCTIONS=_jinja2cpp_playground_render
        -sEXPORTED_RUNTIME_METHODS=ccall)
else ()
    add_library(jinja2cpp_playground STATIC playground.cpp)
endif ()
target_include_directories(jinja2cpp_playground PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../common)
set_target_properties(jinja2cpp_playground PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
if (JINJA2CPP_STRICT_WARNINGS AND NOT MSVC)
    target_compile_options(jinja2cpp_playground PRIVATE -Wall -Wextra -Werror)
endif ()
target_link_libraries(jinja2cpp_playground PRIVATE jinja2cpp::nlohmann_json)
