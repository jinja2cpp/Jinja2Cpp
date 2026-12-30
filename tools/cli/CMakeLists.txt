# The `jinja2cpp` command-line tool (docs/tasks/0619): `render` and `check`. The code is a static
# library the tests drive in process, and a main() that calls it. It uses the public API and the
# nlohmann_json binding only; it is not part of the installed package.

option(JINJA2CPP_CLI_STATIC "Link the jinja2cpp tool without shared libraries: fully static on Linux (the release binary); on Windows use JINJA2CPP_MSVC_RUNTIME_TYPE=/MT" OFF)

add_library(jinja2cpp_cli_lib STATIC cli.cpp cli.h lint.cpp lint.h yaml.cpp yaml.h)
target_include_directories(jinja2cpp_cli_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../common)
target_link_libraries(jinja2cpp_cli_lib PUBLIC ${LIB_TARGET_NAME} jinja2cpp::nlohmann_json yaml-cpp::yaml-cpp)
target_compile_options(jinja2cpp_cli_lib PRIVATE ${JINJA2CPP_DEPENDENT_CXX_FLAGS})
set_target_properties(jinja2cpp_cli_lib PROPERTIES
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON)

add_executable(jinja2cpp_cli main.cpp)
target_link_libraries(jinja2cpp_cli PRIVATE jinja2cpp_cli_lib)
if (WIN32)
    # CommandLineToArgvW: the command line as UTF-16 (docs/tasks/0684)
    target_link_libraries(jinja2cpp_cli PRIVATE shell32)
endif ()
target_compile_options(jinja2cpp_cli PRIVATE ${JINJA2CPP_DEPENDENT_CXX_FLAGS})
# The program is called `jinja2cpp`; the library of that name has its own file name and, with MSVC,
# its own PDB
set_target_properties(jinja2cpp_cli PROPERTIES
    OUTPUT_NAME jinja2cpp
    PDB_NAME jinja2cpp_cli
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON)
if (MSVC)
    # yaml-cpp parses nested YAML recursively, down to its own limit of 2000 levels: room for that on the
    # 1 MiB default stack of Windows (docs/tasks/0682)
    target_link_options(jinja2cpp_cli PRIVATE /STACK:8388608)
endif ()
if (JINJA2CPP_CLI_STATIC AND UNIX AND NOT APPLE)
    target_link_options(jinja2cpp_cli PRIVATE -static)
endif ()
