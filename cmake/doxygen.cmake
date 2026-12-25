# Generates the API reference (docs/tasks/0241). Run as a script, not from CMakeLists.txt:
#
#   cmake [-D<VAR>=<value>...] -P cmake/doxygen.cmake
#
# Variables, all optional:
#   JINJA2CPP_DOC_SOURCE   source tree to document (default: this repository). The website points it at
#                          an older checkout, such as tag 1.3.2, and keeps this repository's Doxyfile.in.
#   JINJA2CPP_DOC_OUTPUT   output directory (default: <source>/build-docs); HTML goes to its html/ folder
#   JINJA2CPP_DOC_VERSION  PROJECT_NUMBER (default: the project(VERSION) of <source>/CMakeLists.txt)
#   JINJA2CPP_DOC_MAINPAGE Markdown main page (default: <source>/docs/api/mainpage.md when it exists)
#   DOXYGEN_EXECUTABLE     Doxygen to run (default: doxygen on PATH). Use the pinned one from
#                          scripts/install_doxygen.sh: the warning baseline is per Doxygen version.
cmake_minimum_required(VERSION 3.23)

get_filename_component(_jinja2cpp_repo "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT JINJA2CPP_DOC_SOURCE)
    set(JINJA2CPP_DOC_SOURCE "${_jinja2cpp_repo}")
endif()
get_filename_component(JINJA2CPP_DOC_SOURCE "${JINJA2CPP_DOC_SOURCE}" ABSOLUTE)
if(NOT EXISTS "${JINJA2CPP_DOC_SOURCE}/include/jinja2cpp")
    message(FATAL_ERROR "${JINJA2CPP_DOC_SOURCE} has no include/jinja2cpp")
endif()
if(NOT JINJA2CPP_DOC_OUTPUT)
    set(JINJA2CPP_DOC_OUTPUT "${JINJA2CPP_DOC_SOURCE}/build-docs")
endif()
get_filename_component(JINJA2CPP_DOC_OUTPUT "${JINJA2CPP_DOC_OUTPUT}" ABSOLUTE)

if(NOT JINJA2CPP_DOC_VERSION)
    file(STRINGS "${JINJA2CPP_DOC_SOURCE}/CMakeLists.txt" _project_line REGEX "^[ \t]*project[ \t]*\\(")
    string(REGEX MATCH "VERSION[ \t]+([0-9]+(\\.[0-9]+)*)" _match "${_project_line}")
    if(NOT CMAKE_MATCH_1)
        message(FATAL_ERROR "Cannot read project(VERSION) from ${JINJA2CPP_DOC_SOURCE}/CMakeLists.txt")
    endif()
    set(JINJA2CPP_DOC_VERSION "${CMAKE_MATCH_1}")
endif()

set(JINJA2CPP_DOC_INPUT "\"${JINJA2CPP_DOC_SOURCE}/include/jinja2cpp\"")
if(NOT DEFINED JINJA2CPP_DOC_MAINPAGE AND EXISTS "${JINJA2CPP_DOC_SOURCE}/docs/api/mainpage.md")
    set(JINJA2CPP_DOC_MAINPAGE "${JINJA2CPP_DOC_SOURCE}/docs/api/mainpage.md")
endif()
if(JINJA2CPP_DOC_MAINPAGE)
    get_filename_component(JINJA2CPP_DOC_MAINPAGE "${JINJA2CPP_DOC_MAINPAGE}" ABSOLUTE)
    get_filename_component(_extra_dir "${JINJA2CPP_DOC_MAINPAGE}" DIRECTORY)
    string(APPEND JINJA2CPP_DOC_INPUT " \"${_extra_dir}\"")
    set(JINJA2CPP_DOC_MAINPAGE "\"${JINJA2CPP_DOC_MAINPAGE}\"")
endif()

if(NOT DOXYGEN_EXECUTABLE)
    find_program(DOXYGEN_EXECUTABLE doxygen REQUIRED)
endif()

file(REMOVE_RECURSE "${JINJA2CPP_DOC_OUTPUT}/html")
file(MAKE_DIRECTORY "${JINJA2CPP_DOC_OUTPUT}")
configure_file("${_jinja2cpp_repo}/docs/Doxyfile.in" "${JINJA2CPP_DOC_OUTPUT}/Doxyfile" @ONLY)
execute_process(COMMAND "${DOXYGEN_EXECUTABLE}" --version OUTPUT_VARIABLE _doxygen_version OUTPUT_STRIP_TRAILING_WHITESPACE)
message(STATUS "Doxygen ${_doxygen_version}: Jinja2C++ ${JINJA2CPP_DOC_VERSION} from ${JINJA2CPP_DOC_SOURCE}")
execute_process(COMMAND "${DOXYGEN_EXECUTABLE}" "${JINJA2CPP_DOC_OUTPUT}/Doxyfile"
                WORKING_DIRECTORY "${JINJA2CPP_DOC_SOURCE}" RESULT_VARIABLE _result)
if(NOT _result EQUAL 0)
    message(FATAL_ERROR "Doxygen failed (${_result})")
endif()
message(STATUS "HTML: ${JINJA2CPP_DOC_OUTPUT}/html/index.html; warnings: ${JINJA2CPP_DOC_OUTPUT}/warnings.log")
