message(STATUS "'external' dependencies mode selected for Jinja2Cpp. All dependencies are treated as external")

# Each dependency is found through the package config it installs (docs/tasks/0163)
find_package(expected-lite CONFIG REQUIRED)
find_package(fmt CONFIG REQUIRED)
find_package(FastFloat CONFIG REQUIRED)

# The JSON libraries are for the tests and the command-line tool only: the library reads {% meta %} itself (0230 D6)
if (JINJA2CPP_BUILD_TESTS OR JINJA2CPP_BUILD_CLI)
    find_package(nlohmann_json 3 CONFIG REQUIRED)
endif ()

# The YAML reader of the command-line tool's --data (docs/tasks/0682)
if (JINJA2CPP_BUILD_CLI)
    find_package(yaml-cpp CONFIG REQUIRED)
endif ()

include (./thirdparty/external_boost_deps.cmake)

set(JINJA2_PRIVATE_LIBS_INT fmt::fmt)
set(JINJA2_PUBLIC_LIBS_INT nonstd::expected-lite)
