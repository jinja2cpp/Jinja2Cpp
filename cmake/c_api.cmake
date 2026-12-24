# The stable C API: the jinja2cpp::c component, libjinja2cpp_c.so.1 (docs/api-2.0.md 3.11, docs/tasks/0618).
# It carries its own copy of the engine and exports the j2_* functions only, so its binary interface does not
# move with the C++ library's SOVERSION.
set(JINJA2CPP_C_VERSION 1.0.0)
set(JINJA2CPP_C_SOVERSION 1)

if (JINJA2CPP_BUILD_SHARED)
    # The C++ library is shared and exports its classes, so the engine is compiled once more: static, and
    # without the export macros
    set(_core jinja2cpp_c_core)
    add_library(${_core} STATIC ${JINJA2CPP_SOURCES})
    foreach (_prop COMPILE_OPTIONS COMPILE_DEFINITIONS COMPILE_FEATURES INCLUDE_DIRECTORIES LINK_LIBRARIES
            INTERFACE_COMPILE_OPTIONS INTERFACE_COMPILE_DEFINITIONS INTERFACE_COMPILE_FEATURES
            INTERFACE_INCLUDE_DIRECTORIES INTERFACE_LINK_LIBRARIES CXX_STANDARD CXX_STANDARD_REQUIRED
            CXX_VISIBILITY_PRESET VISIBILITY_INLINES_HIDDEN)
        get_target_property(_value ${LIB_TARGET_NAME} ${_prop})
        if (NOT _value MATCHES "-NOTFOUND$")
            list(FILTER _value EXCLUDE REGEX "JINJA2CPP_(BUILD|LINK)_AS_SHARED")
            set_property(TARGET ${_core} PROPERTY ${_prop} "${_value}")
        endif ()
    endforeach ()
    target_include_directories(${_core} PUBLIC ${JINJA2CPP_GENERATED_INCLUDE_DIR})
    # No property keeps that a directory was added as SYSTEM (thirdparty/CMakeLists.txt)
    target_include_directories(${_core} SYSTEM PRIVATE
        $<BUILD_INTERFACE:$<TARGET_PROPERTY:FastFloat::fast_float,INTERFACE_INCLUDE_DIRECTORIES>>)
else ()
    set(_core ${LIB_TARGET_NAME})
endif ()

add_library(jinja2cpp_c SHARED
    src/c_api/c_api.cpp
    src/c_api/callables.cpp
    src/c_api/error.cpp
    src/c_api/json_writer.cpp
    src/c_api/loaders.cpp
    src/c_api/settings_json.cpp)
add_library(jinja2cpp::c ALIAS jinja2cpp_c)
target_sources(jinja2cpp_c PUBLIC FILE_SET HEADERS BASE_DIRS include FILES ${JINJA2CPP_C_HEADERS})
target_link_libraries(jinja2cpp_c PRIVATE ${_core} ${JINJA2CPP_PRIVATE_LIBS})
target_compile_definitions(jinja2cpp_c PRIVATE J2_BUILDING_LIBRARY)
target_compile_options(jinja2cpp_c PRIVATE ${JINJA2CPP_TARGET_CXX_FLAGS})
if (JINJA2CPP_HARDENING)
    jinja2cpp_apply_hardening(jinja2cpp_c)
endif ()
set_target_properties(jinja2cpp_c PROPERTIES
    EXPORT_NAME c
    VERSION ${JINJA2CPP_C_VERSION}
    SOVERSION ${JINJA2CPP_C_SOVERSION}
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)
# Installed, it finds a shared {fmt} next to it (BUILD_SHARED_LIBS), as the C++ library does
get_target_property(_rpath ${LIB_TARGET_NAME} INSTALL_RPATH)
if (_rpath)
    set_target_properties(jinja2cpp_c PROPERTIES INSTALL_RPATH "${_rpath}")
endif ()
# Hidden visibility leaves the weak symbols of the standard library's templates; these lists hide them too
if (APPLE)
    set(_exports ${CMAKE_CURRENT_SOURCE_DIR}/src/c_api/exports.txt)
    target_link_options(jinja2cpp_c PRIVATE "LINKER:-exported_symbols_list,${_exports}")
    set_property(TARGET jinja2cpp_c APPEND PROPERTY LINK_DEPENDS ${_exports})
elseif (UNIX)
    set(_exports ${CMAKE_CURRENT_SOURCE_DIR}/src/c_api/exports.map)
    target_link_options(jinja2cpp_c PRIVATE "LINKER:--version-script,${_exports}")
    set_property(TARGET jinja2cpp_c APPEND PROPERTY LINK_DEPENDS ${_exports})
endif ()

if (JINJA2CPP_INSTALL)
    install(TARGETS jinja2cpp_c EXPORT jinja2cpp-c-targets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        FILE_SET HEADERS)
    install(EXPORT jinja2cpp-c-targets NAMESPACE jinja2cpp:: DESTINATION ${JINJA2CPP_INSTALL_CONFIG_DIR})
    # The component links nothing else, so jinja2cpp-config.cmake has nothing to find for it
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-c-deps.cmake
        "set(_jinja2cpp_component_links \"\")\nset(_jinja2cpp_component_missing \"\")\n")
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cmake/config/jinja2cpp-c-deps.cmake
        DESTINATION ${JINJA2CPP_INSTALL_CONFIG_DIR})
    configure_file(src/c_api/jinja2cpp-c.pc.in ${CMAKE_CURRENT_BINARY_DIR}/jinja2cpp-c.pc @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/jinja2cpp-c.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
    set(JINJA2CPP_COMPONENTS ${JINJA2CPP_COMPONENTS} c CACHE INTERNAL "")
endif ()

if (JINJA2CPP_BUILD_TESTS)
    # A program in plain C89, as the header promises
    add_executable(jinja2cpp_c_api_tests test/c_api/c_api_test.c)
    # It renders on threads with the smallest stack the header allows: 128 KiB, or 256 KiB unoptimised or sanitized
    if (JINJA2CPP_WITH_SANITIZERS STREQUAL "none")
        target_compile_definitions(jinja2cpp_c_api_tests PRIVATE J2_TEST_STACK_KIB=$<IF:$<CONFIG:Debug,>,256,128>)
    else ()
        target_compile_definitions(jinja2cpp_c_api_tests PRIVATE J2_TEST_STACK_KIB=256 J2_TEST_SANITIZED)
    endif ()
    set(THREADS_PREFER_PTHREAD_FLAG ON)
    find_package(Threads REQUIRED)
    target_link_libraries(jinja2cpp_c_api_tests PRIVATE jinja2cpp_c Threads::Threads)
    set_target_properties(jinja2cpp_c_api_tests PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if (MSVC)
        target_compile_options(jinja2cpp_c_api_tests PRIVATE /W4 /WX)
    else ()
        target_compile_options(jinja2cpp_c_api_tests PRIVATE -pedantic-errors -Wall -Wextra -Wstrict-prototypes -Werror)
    endif ()
    if (NOT JINJA2CPP_WITH_SANITIZERS STREQUAL "none")
        # The program brings the sanitizer's runtime for the library, UBSan's C++ part included
        target_link_libraries(jinja2cpp_c_api_tests PRIVATE ${JINJA2CPP_SANITIZE_TARGET})
        set_target_properties(jinja2cpp_c_api_tests PROPERTIES LINKER_LANGUAGE CXX)
    endif ()
    add_test(NAME jinja2cpp_c_api COMMAND jinja2cpp_c_api_tests)
    # Fails each allocation in turn. Its operator new reaches into the library on Linux; the TSan and MSan runtimes have
    # their own
    if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT JINJA2CPP_WITH_SANITIZERS MATCHES "thread|memory")
        add_executable(jinja2cpp_c_api_alloc_tests test/c_api/alloc_failure_test.cpp)
        target_link_libraries(jinja2cpp_c_api_alloc_tests PRIVATE jinja2cpp_c)
        target_compile_options(jinja2cpp_c_api_alloc_tests PRIVATE ${JINJA2CPP_TARGET_CXX_FLAGS})
        set_target_properties(jinja2cpp_c_api_alloc_tests PROPERTIES CXX_STANDARD ${JINJA2CPP_CXX_STANDARD} CXX_STANDARD_REQUIRED ON)
        if (NOT JINJA2CPP_WITH_SANITIZERS STREQUAL "none")
            target_link_libraries(jinja2cpp_c_api_alloc_tests PRIVATE ${JINJA2CPP_SANITIZE_TARGET})
        endif ()
        add_test(NAME jinja2cpp_c_api_alloc COMMAND jinja2cpp_c_api_alloc_tests)
        add_test(NAME jinja2cpp_c_api_alloc_exhausted COMMAND jinja2cpp_c_api_alloc_tests)
        set_tests_properties(jinja2cpp_c_api_alloc_exhausted PROPERTIES ENVIRONMENT JINJA2CPP_ALLOC_EXHAUSTED=1)
    endif ()
    # The parity corpus runs through the C API too (ParityCApi)
    target_link_libraries(jinja2cpp_tests jinja2cpp_c)
    target_compile_definitions(jinja2cpp_tests PRIVATE JINJA2CPP_TEST_C_API)
    # The library exports the functions its header declares and nothing else
    if (CMAKE_NM AND NOT MSVC)
        add_test(NAME jinja2cpp_c_api_symbols
            COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DLIBRARY=$<TARGET_FILE:jinja2cpp_c>
                -DHEADER=${CMAKE_CURRENT_SOURCE_DIR}/include/jinja2cpp/c/jinja2cpp_c.h
                -P ${CMAKE_CURRENT_SOURCE_DIR}/test/c_api/exported_symbols.cmake)
    endif ()
endif ()
