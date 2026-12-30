# Adapters that drop Jinja2C++ into LLM runtimes (docs/tasks/0620, docs/llm-runtimes.md). Examples, not
# part of the installed package: a check program CI runs, and the command-line renderer. Built with the
# tests, because they read JSON with the nlohmann_json binding.

add_executable(jinja2cpp_llm_examples llm_adapters_check.cpp)
add_executable(jinja2cpp_render_chat render_chat.cpp)
foreach (_target jinja2cpp_llm_examples jinja2cpp_render_chat)
    target_link_libraries(${_target} PRIVATE ${LIB_TARGET_NAME} jinja2cpp::nlohmann_json)
    target_compile_options(${_target} PRIVATE ${JINJA2CPP_DEPENDENT_CXX_FLAGS})
    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD ${JINJA2CPP_CXX_STANDARD}
        CXX_STANDARD_REQUIRED ON)
endforeach ()

# With a shared library on Windows the programs find jinja2cpp.dll only in the working directory: the DLL is
# built in the top build directory, not beside these programs. Without it Windows opens a "DLL not found"
# message box and the test hangs until its timeout
add_test(NAME jinja2cpp_llm_examples COMMAND jinja2cpp_llm_examples ${CMAKE_CURRENT_SOURCE_DIR}/data
         WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(jinja2cpp_llm_examples PROPERTIES PASS_REGULAR_EXPRESSION "llm adapters ok" TIMEOUT 120)
add_test(NAME jinja2cpp_render_chat
         COMMAND jinja2cpp_render_chat ${CMAKE_CURRENT_SOURCE_DIR}/data ${CMAKE_CURRENT_SOURCE_DIR}/data/messages.json
         WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(jinja2cpp_render_chat PROPERTIES PASS_REGULAR_EXPRESSION "\\[generation [0-9]+,[0-9]+\\)" TIMEOUT 120)
