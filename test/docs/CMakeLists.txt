# Builds the README's C++ snippets against an installed Jinja2C++ (docs/tasks/0227):
# scripts/check_readme_snippets.py configures this project with CMAKE_PREFIX_PATH set to the
# install and runs the programs, which check what the README says they print.
cmake_minimum_required(VERSION 3.23)
project(jinja2cpp_readme_snippets CXX)

find_package(jinja2cpp 2 REQUIRED COMPONENTS nlohmann_json boost_multiprecision)

# The introduction's snippet is a whole program; its output is compared by the script
add_executable(readme_intro readme_intro.cpp)
target_link_libraries(readme_intro PRIVATE jinja2cpp::jinja2cpp)

add_executable(readme_snippets readme_snippets.cpp)
target_link_libraries(readme_snippets PRIVATE jinja2cpp::nlohmann_json jinja2cpp::boost_multiprecision)
