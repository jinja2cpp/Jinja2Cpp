# Consumer check of the packaging/ recipes (docs/tasks/0622): configured against an installed package
cmake_minimum_required(VERSION 3.23)
project(jinja2cpp_consumer CXX)

find_package(jinja2cpp 2.0 REQUIRED CONFIG)

add_executable(jinja2cpp_consumer main.cpp)
target_link_libraries(jinja2cpp_consumer PRIVATE jinja2cpp::jinja2cpp)

enable_testing()
add_test(NAME consumer COMMAND jinja2cpp_consumer)
