# Robustness column of the engine comparison (docs/tasks/0613, bench/README.md "Robustness column"):
# one driver that renders a stream of inputs with any of the engines, reporting each outcome
# as it goes. For the ASan numbers build every target, the engines included, with global
# flags (CMAKE_CXX_FLAGS=-fsanitize=address, as the README shows): the sanitizer option of
# the library, JINJA2CPP_WITH_SANITIZERS, does not reach the fetched engines.
add_executable(robustness_driver robustness_driver.cpp)
target_include_directories(robustness_driver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(robustness_driver PRIVATE bench_engine_runners jinja2cpp nlohmann_json::nlohmann_json)
set_target_properties(robustness_driver PROPERTIES
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON)

# Special-token injection: Jinja2C++'s prompt autoescape against llama.cpp's input marking
add_executable(injection_probe injection_probe.cpp)
target_link_libraries(injection_probe PRIVATE bench_llama_jinja jinja2cpp nlohmann_json::nlohmann_json)
target_include_directories(injection_probe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
set_target_properties(injection_probe PROPERTIES
    CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON)
