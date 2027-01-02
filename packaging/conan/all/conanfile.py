# The recipe of recipes/jinja2cpp/all/ in conan-center-index (docs/tasks/0742)
from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy, get, rmdir
import os

required_conan_version = ">=2.0.9"


class Jinja2CppConan(ConanFile):
    name = "jinja2cpp"
    description = "C++ implementation of the Jinja2 template engine"
    license = "MPL-2.0"
    url = "https://github.com/conan-io/conan-center-index"
    homepage = "https://jinja2cpp.github.io/"
    topics = ("jinja2", "template-engine", "templates", "text-generation")
    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {
        "shared": [True, False],
        "fPIC": [True, False],
        # integer arithmetic beyond int64, with Boost.Multiprecision
        "bigint": ["none", "boost"],
        # the header-only JSON bindings, components of the package
        "with_nlohmann_json": [True, False],
        "with_boost_json": [True, False],
    }
    default_options = {
        "shared": False,
        "fPIC": True,
        "bigint": "none",
        "with_nlohmann_json": False,
        "with_boost_json": False,
    }
    implements = ["auto_shared_fpic"]

    def layout(self):
        cmake_layout(self, src_folder="src")

    def requirements(self):
        # public: <nonstd/expected.hpp> is included by the public headers
        self.requires("expected-lite/0.9.0", transitive_headers=True)
        self.requires("fmt/12.2.1")
        # header-only, used by the library's sources alone
        self.requires("fast_float/9.0.1", visible=False)
        if self.options.with_nlohmann_json:
            self.requires("nlohmann_json/3.12.0", transitive_headers=True)
        if self.options.bigint == "boost" or self.options.with_boost_json:
            self.requires("boost/1.93.0", transitive_headers=True, transitive_libs=True)

    def validate(self):
        check_min_cppstd(self, 17)

    def build_requirements(self):
        self.tool_requires("cmake/[>=3.23]")

    def source(self):
        get(self, **self.conan_data["sources"][self.version], strip_root=True)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["JINJA2CPP_DEPS_MODE"] = "external"
        tc.cache_variables["JINJA2CPP_BUILD_SHARED"] = bool(self.options.shared)
        tc.cache_variables["JINJA2CPP_BUILD_TESTS"] = False
        tc.cache_variables["JINJA2CPP_STRICT_WARNINGS"] = False
        tc.cache_variables["JINJA2CPP_WITH_BIGINT"] = str(self.options.bigint)
        tc.generate()
        deps = CMakeDeps(self)
        deps.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        for name in ("LICENSE", "THIRD-PARTY-NOTICES.txt"):
            copy(self, name, self.source_folder, os.path.join(self.package_folder, "licenses"))
        cmake = CMake(self)
        cmake.install()
        # Conan's generators replace the package's own CMake and pkg-config files
        rmdir(self, os.path.join(self.package_folder, "lib", "cmake"))
        rmdir(self, os.path.join(self.package_folder, "lib", "pkgconfig"))
        rmdir(self, os.path.join(self.package_folder, "share"))

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "jinja2cpp")

        core = self.cpp_info.components["jinja2cpp"]
        core.set_property("cmake_target_name", "jinja2cpp::jinja2cpp")
        core.set_property("pkg_config_name", "jinja2cpp")
        core.libs = ["jinja2cpp"]
        core.requires = ["expected-lite::expected-lite", "fmt::fmt"]
        core.defines = ["nsel_CONFIG_SELECT_EXPECTED=nsel_EXPECTED_NONSTD"]
        if self.options.shared:
            core.defines.append("JINJA2CPP_LINK_AS_SHARED")
        if self.settings.os in ["Linux", "FreeBSD"]:
            core.system_libs = ["m", "pthread"]

        bindings = {}
        if self.options.with_nlohmann_json:
            bindings["nlohmann_json"] = ["nlohmann_json::nlohmann_json"]
        if self.options.with_boost_json:
            bindings["boost_json"] = ["boost::json"]
        if self.options.bigint == "boost":
            bindings["boost_multiprecision"] = ["boost::headers"]
        for name, requires in bindings.items():
            component = self.cpp_info.components[name]
            component.set_property("cmake_target_name", f"jinja2cpp::{name}")
            component.set_property("pkg_config_name", f"jinja2cpp-{name}")
            component.libs = []
            component.libdirs = []
            component.bindirs = []
            component.requires = ["jinja2cpp"] + requires
