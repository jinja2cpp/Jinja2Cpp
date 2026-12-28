# Spack's builtin repository has tl-expected, not nonstd-lite's expected-lite
from spack_repo.builtin.build_systems.cmake import CMakePackage

from spack.package import *


class ExpectedLite(CMakePackage):
    """Expected objects for C++11 and later in a single-file header-only library."""

    homepage = "https://github.com/nonstd-lite/expected-lite"
    url = "https://github.com/nonstd-lite/expected-lite/archive/refs/tags/v0.10.0.tar.gz"

    license("BSL-1.0")

    version("0.10.0", sha256="cfe082e4ffedeeedac47763504102646a39c080599c7c1fe99299d6a1f99af92")

    depends_on("cxx", type="build")

    def cmake_args(self):
        return [self.define("EXPECTED_LITE_OPT_BUILD_TESTS", False)]
