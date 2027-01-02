# Consumer check of the packaging/ recipes (docs/tasks/0622): configured against an installed package
cmake_minimum_required(VERSION 3.23)
project(jinja2cpp_consumer CXX)

find_package(jinja2cpp 2.0 REQUIRED CONFIG)

add_executable(jinja2cpp_consumer main.cpp)
target_link_libraries(jinja2cpp_consumer PRIVATE jinja2cpp::jinja2cpp)

# Components a recipe was asked to provide, such as nlohmann_json: found and linked, so that their
# dependencies resolve
set(JINJA2CPP_CONSUMER_COMPONENTS "" CACHE STRING "jinja2cpp components to find and link, a list")
if (JINJA2CPP_CONSUMER_COMPONENTS)
    find_package(jinja2cpp 2.0 REQUIRED CONFIG COMPONENTS ${JINJA2CPP_CONSUMER_COMPONENTS})
    foreach (component IN LISTS JINJA2CPP_CONSUMER_COMPONENTS)
        target_link_libraries(jinja2cpp_consumer PRIVATE jinja2cpp::${component})
    endforeach ()
endif ()

enable_testing()
add_test(NAME consumer COMMAND jinja2cpp_consumer)
