# fast_float, a header-only library; the release archive has no BUILD file.
# The library uses it in src/decimal_number.cpp alone, so jinja2cpp depends on it privately
load("@rules_cc//cc:defs.bzl", "cc_library")

cc_library(
    name = "fast_float",
    hdrs = glob(["include/fast_float/*.h"]),
    includes = ["include"],
    visibility = ["//visibility:public"],
)
