message(STATUS "'conan-build' dependencies mode selected for Jinja2Cpp. All dependencies are taken as a conan packages")

find_package(expected-lite REQUIRED)

find_package(fmt REQUIRED)

find_package(FastFloat REQUIRED)

# The JSON libraries are for the tests and the command-line tool only: the library reads {% meta %} itself (0230 D6)
if (JINJA2CPP_BUILD_TESTS OR JINJA2CPP_BUILD_CLI)
    find_package(nlohmann_json REQUIRED)
endif ()

# The YAML reader of the command-line tool's --data (docs/tasks/0682)
if (JINJA2CPP_BUILD_CLI)
    find_package(yaml-cpp REQUIRED)
endif ()

# The library links no Boost (docs/tasks/0230). conanfile.txt asks for a header-only Boost:
# Boost::headers carries Multiprecision for -DJINJA2CPP_WITH_BIGINT=boost and the tests'
# adapter check. Only the Boost.JSON binding test needs a compiled library.
if (JINJA2CPP_BUILD_TESTS OR "${JINJA2CPP_WITH_BIGINT}" STREQUAL "boost")
    find_package(Boost REQUIRED)
    if (JINJA2CPP_BUILD_TESTS AND "boost_json" IN_LIST JINJA2CPP_TEST_BINDINGS AND NOT TARGET Boost::json)
        message(FATAL_ERROR "The Boost.JSON binding test (boost_json in JINJA2CPP_TEST_BINDINGS) needs a compiled "
            "Boost.JSON, and conanfile.txt asks for a header-only Boost: install with "
            "`-o boost/*:header_only=False`, or leave boost_json out of JINJA2CPP_TEST_BINDINGS")
    endif ()
endif ()

# Only expected-lite is public: no public header includes fmt, and the tests link their
# JSON library themselves.
set(JINJA2_PRIVATE_LIBS_INT fmt::fmt)
set(JINJA2_PUBLIC_LIBS_INT nonstd::expected-lite)
