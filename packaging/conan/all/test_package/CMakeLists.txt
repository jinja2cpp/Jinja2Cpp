cmake_minimum_required(VERSION 3.15)
project(test_package CXX)

find_package(jinja2cpp REQUIRED CONFIG)

add_executable(test_package test_package.cpp)
target_link_libraries(test_package PRIVATE jinja2cpp::jinja2cpp)
target_compile_features(test_package PRIVATE cxx_std_17)
