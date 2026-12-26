#!/usr/bin/env python3
"""Keep the Bazel module aligned with the CMake build (docs/tasks/0245).

MODULE.bazel and BUILD.bazel repeat facts that CMake owns. This script fails when one drifts:

* the module version, and JINJA2CPP_VERSION in BUILD.bazel, equal project(VERSION) in CMakeLists.txt;
* the expected-lite and fast_float archives (URL and SHA-256) are the ones thirdparty/internal_deps.cmake fetches;
* the fmt, nlohmann_json and googletest Registry versions are the pinned ones (the Registry's own `.bcr.N` revisions allowed);
* the library's globbed sources are the sources CMake lists (src/*.cpp), so a new file builds in both.

    scripts/check_bazel_module.py

Exit status is 1 when something disagrees.
"""

import base64
import re
import sys
from pathlib import Path

# Where the Registry's version of a dependency cannot follow the pin (see the check in main)
GOOGLETEST_REGISTRY_LAG = "1.17.0"

ROOT = Path(__file__).resolve().parents[1]


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8")


def search(pattern, text, what):
    match = re.search(pattern, text, re.S)
    if not match:
        raise SystemExit(f"cannot find {what}")
    return match.group(1)


def main():
    problems = []
    cmake = read("CMakeLists.txt")
    module = read("MODULE.bazel")
    build = read("BUILD.bazel")
    deps = read("thirdparty/internal_deps.cmake")

    version = search(r"project\(\s*Jinja2Cpp\s+VERSION\s+([0-9][0-9.]*)", cmake, "project(VERSION) in CMakeLists.txt")
    module_version = search(r'module\(.*?version\s*=\s*"([^"]+)"', module, "the module version in MODULE.bazel")
    if module_version != version:
        problems.append(f"MODULE.bazel version {module_version} != project(VERSION) {version}")
    build_version = search(r'JINJA2CPP_VERSION\s*=\s*"([^"]+)"', build, "JINJA2CPP_VERSION in BUILD.bazel")
    if build_version != version:
        problems.append(f"BUILD.bazel JINJA2CPP_VERSION {build_version} != project(VERSION) {version}")
    example = read("examples/bazel/MODULE.bazel")
    example_version = search(r'bazel_dep\(name\s*=\s*"jinja2cpp",\s*version\s*=\s*"([^"]+)"', example,
                             "the jinja2cpp bazel_dep of examples/bazel/MODULE.bazel")
    if example_version != version:
        problems.append(f"examples/bazel/MODULE.bazel depends on jinja2cpp {example_version} != {version}")

    # name in thirdparty/internal_deps.cmake -> (repository name in MODULE.bazel, regex of the URL)
    archives = {
        "expected-lite": ("expected_lite", r"nonstd-lite/expected-lite/archive/refs/tags/(v[0-9][^/]*?\.tar\.gz)"),
        "fast_float": ("fast_float", r"fastfloat/fast_float/archive/refs/tags/(v[0-9][^/]*?\.tar\.gz)"),
    }
    for name, (repo, url_pattern) in archives.items():
        block = search(rf"FetchContent_Declare\(\s*{re.escape(name)}\s(.*?)\n\)", deps, f"the {name} pin")
        url = search(r"URL\s+(\S+)", block, f"the {name} URL")
        sha = search(r"URL_HASH\s+SHA256=([0-9a-f]{64})", block, f"the {name} hash")
        http = search(rf'http_archive\(\s*name\s*=\s*"{repo}",(.*?)\n\)', module, f"the {repo} http_archive")
        if url not in http:
            problems.append(f"MODULE.bazel {repo}: URL is not {url}")
        integrity = search(r'integrity\s*=\s*"sha256-([^"]+)"', http, f"the {repo} integrity")
        if base64.b64decode(integrity).hex() != sha:
            problems.append(f"MODULE.bazel {repo}: integrity does not match SHA256={sha} of internal_deps.cmake")
        prefix = search(r'strip_prefix\s*=\s*"([^"]+)"', http, f"the {repo} strip_prefix")
        if not prefix.endswith(search(url_pattern, url, "the tag").removeprefix("v").removesuffix(".tar.gz")):
            problems.append(f"MODULE.bazel {repo}: strip_prefix {prefix} does not match the tag in {url}")

    registry = {
        "fmt": r"fmtlib/fmt/archive/refs/tags/([0-9][^/]*?)\.tar\.gz",
        "nlohmann_json": r"nlohmann/json/archive/refs/tags/v([0-9][^/]*?)\.tar\.gz",
        # The command-line tool (0697)
        "yaml-cpp": r"jbeder/yaml-cpp/archive/refs/tags/yaml-cpp-([0-9][^/]*?)\.tar\.gz",
    }
    for name, pattern in registry.items():
        pinned = search(pattern, deps, f"the {name} pin")
        dep = search(rf'bazel_dep\(name\s*=\s*"{name}",\s*version\s*=\s*"([^"]+)"', module, f"the {name} bazel_dep")
        if re.sub(r"\.bcr\.[0-9]+$", "", dep) != pinned:
            problems.append(f"MODULE.bazel {name} {dep} != the pin {pinned} of internal_deps.cmake")

    # The Boost.Multiprecision adapter's test: the Registry module of the Boost release that thirdparty/CMakeLists.txt fetches
    boost_pin = search(r"boostorg/multiprecision/archive/refs/tags/boost-([0-9][^/]*?)\.tar\.gz", read("thirdparty/CMakeLists.txt"), "the Boost.Multiprecision pin")
    boost_dep = search(r'bazel_dep\(name\s*=\s*"boost\.multiprecision",\s*version\s*=\s*"([^"]+)"', module, "the boost.multiprecision bazel_dep")
    if re.sub(r"\.bcr\.[0-9]+$", "", boost_dep) != boost_pin:
        problems.append(f"MODULE.bazel boost.multiprecision {boost_dep} != the pin {boost_pin} of thirdparty/CMakeLists.txt")

    gtest_pin = search(r"googletest/archive/refs/tags/v([0-9][^/]*?)\.tar\.gz", read("thirdparty/CMakeLists.txt"), "the googletest pin")
    gtest_dep = search(r'bazel_dep\(name\s*=\s*"googletest",\s*version\s*=\s*"([^"]+)"', module, "the googletest bazel_dep")
    # The Registry's googletest 1.18.0 requires abseil-cpp 20260526, which the protobuf of Bazel 8.4 (an
    # abseil 20250814 module) cannot share; the tests of both builds run the same suite on 1.17 and 1.18
    gtest_bazel = re.sub(r"\.bcr\.[0-9]+$", "", gtest_dep)
    if gtest_bazel not in (gtest_pin, GOOGLETEST_REGISTRY_LAG):
        problems.append(f"MODULE.bazel googletest {gtest_dep} is neither the pin {gtest_pin} of thirdparty/CMakeLists.txt "
                        f"nor the recorded {GOOGLETEST_REGISTRY_LAG}")

    cmake_sources = set(re.findall(r"\bsrc/[A-Za-z0-9_]+\.cpp\b", search(r"set\(JINJA2CPP_SOURCES(.*?)\n\)", cmake, "JINJA2CPP_SOURCES")))
    cmake_sources.add("src/chat_template.cpp")  # added when JINJA2CPP_WITH_CHAT_TEMPLATES is ON, the default
    disk = {p.relative_to(ROOT).as_posix() for p in (ROOT / "src").glob("*.cpp")}
    for name in sorted(disk - cmake_sources):
        problems.append(f"{name} is globbed by BUILD.bazel but not listed in CMakeLists.txt")
    for name in sorted(cmake_sources - disk):
        problems.append(f"{name} is listed in CMakeLists.txt but missing")

    # BUILD.bazel globs test/*.cpp: a source CMake does not list would run only here (the main of fs_tests is Bazel's own)
    cmake_tests = set(re.findall(r"\btest/[A-Za-z0-9_]+\.cpp\b", cmake))
    disk_tests = {p.relative_to(ROOT).as_posix() for p in (ROOT / "test").glob("*.cpp")}
    for name in sorted(disk_tests - cmake_tests - {"test/bazel_writable_cwd_main.cpp"}):
        problems.append(f"{name} is globbed by BUILD.bazel but not listed in CMakeLists.txt")

    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1
    print(f"Bazel module: version {version}, pins and sources agree with CMake")
    return 0


if __name__ == "__main__":
    sys.exit(main())
