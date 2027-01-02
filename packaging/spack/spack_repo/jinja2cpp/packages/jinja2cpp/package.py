from spack_repo.builtin.build_systems.cmake import CMakePackage

from spack.package import *


class Jinja2cpp(CMakePackage):
    """C++ implementation of the Jinja2 template engine."""

    homepage = "https://jinja2cpp.github.io/"
    url = "https://github.com/jinja2cpp/Jinja2Cpp/archive/refs/tags/v2.0.0.tar.gz"

    maintainers("rmorozov")
    license("MPL-2.0")

    version("2.0.0", sha256="0000000000000000000000000000000000000000000000000000000000000000")

    variant("shared", default=True, description="Build a shared library")
    variant("bigint", default=False, description="Exact integer arithmetic beyond int64 (Boost.Multiprecision)")

    depends_on("c", type="build")
    depends_on("cxx", type="build")
    depends_on("cmake@3.23:", type="build")
    depends_on("fast-float", type="build")
    depends_on("expected-lite")
    depends_on("fmt")
    depends_on("boost", when="+bigint", type="build")

    def cmake_args(self):
        return [
            self.define("JINJA2CPP_DEPS_MODE", "external"),
            self.define("JINJA2CPP_BUILD_TESTS", False),
            self.define("JINJA2CPP_STRICT_WARNINGS", False),
            self.define_from_variant("JINJA2CPP_BUILD_SHARED", "shared"),
            self.define("JINJA2CPP_WITH_BIGINT", "boost" if self.spec.satisfies("+bigint") else "none"),
        ]

    @run_after("install")
    @on_package_attributes(run_tests=True)
    def check_consumer(self):
        """Builds packaging/consumer against the installed package and runs it."""
        cmake = which("cmake", required=True)
        build = join_path(self.stage.path, "consumer-build")
        cmake(
            "-S",
            join_path(self.stage.source_path, "packaging", "consumer"),
            "-B",
            build,
            self.define("CMAKE_PREFIX_PATH", ";".join(d.prefix for d in [self.spec, *self.spec.traverse(root=False)])),
        )
        cmake("--build", build)
        which(join_path(build, "jinja2cpp_consumer"), required=True)()
