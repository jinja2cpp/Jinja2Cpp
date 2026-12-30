#ifndef JINJA2CPP_SRC_FMT_INCLUDE_H
#define JINJA2CPP_SRC_FMT_INCLUDE_H

// fmt for this library's sources. Include it instead of <fmt/...>.
//
// MSVC's code generator reports C4702 (unreachable code) in fmt/base.h, a `return` after a branch that
// always throws, when /external:W0 no longer applies, so /WX fails. The suppression covers the functions
// fmt defines and nothing of our own (docs/tasks/0174)
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4702)
#endif

#include <fmt/base.h>   // IWYU pragma: export
#include <fmt/format.h> // IWYU pragma: export
#include <fmt/xchar.h>  // IWYU pragma: export

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif // JINJA2CPP_SRC_FMT_INCLUDE_H
