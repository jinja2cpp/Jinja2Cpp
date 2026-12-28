-- The consumer check for the xrepo recipes (docs/tasks/0622); CI adds ../xrepo as a repository
add_rules("mode.release")
add_repositories("jinja2cpp-local $(env JINJA2CPP_XREPO)")
add_requires("jinja2cpp 2.0.0")

target("jinja2cpp_consumer")
    set_kind("binary")
    set_languages("c++17")
    add_files("main.cpp")
    add_packages("jinja2cpp")
