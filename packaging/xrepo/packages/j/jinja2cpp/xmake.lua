package("jinja2cpp")
    set_homepage("https://jinja2cpp.github.io/")
    set_description("C++ implementation of the Jinja2 template engine")
    set_license("MPL-2.0")

    add_urls("https://github.com/jinja2cpp/Jinja2Cpp/archive/refs/tags/v$(version).tar.gz")
    add_versions("2.0.0", "0000000000000000000000000000000000000000000000000000000000000000")

    add_deps("cmake", "ninja")
    add_deps("expected-lite v0.10.0", "fmt", "fast_float")

    on_load(function (package)
        if package:config("shared") then
            package:add("defines", "JINJA2CPP_LINK_AS_SHARED")
        end
        package:add("defines", "nsel_CONFIG_SELECT_EXPECTED=nsel_EXPECTED_NONSTD")
    end)

    on_install("linux", "macosx", "windows", "mingw", function (package)
        local configs = {
            "-DJINJA2CPP_DEPS_MODE=external",
            "-DJINJA2CPP_BUILD_TESTS=OFF",
            "-DJINJA2CPP_STRICT_WARNINGS=OFF",
            "-DCMAKE_BUILD_TYPE=" .. (package:is_debug() and "Debug" or "Release"),
            "-DJINJA2CPP_BUILD_SHARED=" .. (package:config("shared") and "ON" or "OFF"),
        }
        if package:is_plat("windows") then
            table.insert(configs, "-DJINJA2CPP_MSVC_RUNTIME_TYPE=" .. (package:has_runtime("MT", "MTd") and "/MT" or "/MD"))
        end
        import("package.tools.cmake").install(package, configs, {packagedeps = {"expected-lite", "fmt", "fast_float"}})
    end)

    on_test(function (package)
        assert(package:check_cxxsnippets({test = [[
            #include <jinja2cpp/jinja2cpp.h>
            void test() {
                jinja2::Template tpl;
                if (tpl.Load("{{ x }}"))
                    (void)tpl.RenderAsString({});
            }
        ]]}, {configs = {languages = "c++17"}}))
    end)
