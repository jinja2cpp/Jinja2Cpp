#ifndef JINJA2CPP_SRC_C_API_JSON_WRITER_H
#define JINJA2CPP_SRC_C_API_JSON_WRITER_H

#include <jinja2cpp/value.h>

#include <string>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
// The arguments of a call as the JSON document a j2_function_fn gets: {"args": [...], "kwargs": {...}}, compact, in
// UTF-8. Undefined is null, a Markup is a string and any other sequence an array. Runs inside the render that
// makes the call: a document longer than its maxSequenceSize is a ResourceLimitError. What JSON has no form
// for (inf and nan, a callable, a namespace) or nests deeper than JsonReadLimits::maxDepth, as a list inside itself
// does, is a TemplateRuntimeError, as in Python's json.dumps
std::string WriteArguments(const Value& args, const Value& kwargs);
} // namespace capi
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_C_API_JSON_WRITER_H
