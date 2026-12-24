#ifndef JINJA2CPP_SRC_ERROR_DETAIL_H
#define JINJA2CPP_SRC_ERROR_DETAIL_H

#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/value.h>

#include <string>

namespace jinja2
{
inline namespace v2
{
// A detail of an error as text, spelled as Python's str() spells it. The engine gives strings; the names of a
// TemplateNotFound are a list, and a KeyError's key may also be a bool, a number or None
std::string DetailText(const Value& value);

// The names of a TemplateNotFound, separated by commas. A template chooses them, so the text is cut with "..."
// after a few thousand bytes, and a name that is itself a list, which may nest without a bound, is "..."
std::string JoinNames(const GenericList& names);

// The name of a file that was not found, cut as JoinNames cuts
std::string NameText(const Value& name);
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_ERROR_DETAIL_H
