# invoice_report as a 1.3.2-era application builds it (docs/tasks/0222). Jinja2C++ is vendored
# and added as a subdirectory, the layout of the 1.x examples-build repository: a 1.3.2 install
# in the default internal dependency mode is not consumable (cmake --install looks for the
# nonstd headers under thirdparty/), and its find_package config has no version file.
cmake_minimum_required(VERSION 3.23)
project(invoice_report CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JINJA2CPP_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/Jinja2Cpp" CACHE PATH "Jinja2C++ source tree")
set(JINJA2CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${JINJA2CPP_SOURCE_DIR} jinja2cpp EXCLUDE_FROM_ALL)

add_executable(invoice_report main.cpp)
target_link_libraries(invoice_report PRIVATE jinja2cpp)
