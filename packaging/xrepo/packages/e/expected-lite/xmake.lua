-- xmake-repo's expected-lite copies include/ only; Jinja2C++ is found through CMake package
-- configs, so this version installs with CMake. The submission changes the upstream recipe this way.
package("expected-lite")
    set_kind("library", {headeronly = true})
    set_homepage("https://github.com/nonstd-lite/expected-lite")
    set_description("Expected objects for C++11 and later in a single-file header-only library")
    set_license("BSL-1.0")

    add_urls("https://github.com/nonstd-lite/expected-lite/archive/refs/tags/$(version).tar.gz",
             "https://github.com/nonstd-lite/expected-lite.git")
    add_versions("v0.10.0", "cfe082e4ffedeeedac47763504102646a39c080599c7c1fe99299d6a1f99af92")

    add_deps("cmake")

    on_install(function (package)
        import("package.tools.cmake").install(package, {"-DEXPECTED_LITE_OPT_BUILD_TESTS=OFF"})
    end)

    on_test(function (package)
        assert(package:check_cxxsnippets({test = [[
            #include <nonstd/expected.hpp>
            void test() { nonstd::expected<int, int> e(0); (void)e; }
        ]]}, {configs = {languages = "c++17"}}))
    end)
