#ifndef JINJA2CPP_TOOLS_CLI_LINT_H
#define JINJA2CPP_TOOLS_CLI_LINT_H

// A lexical scan of a template's source for the filters and tests it names (docs/tasks/0683).
// `check` uses it to find an unknown name in the condition of an `if`, an `elif` or an
// `a if cond else b`, which Jinja2 and Jinja2C++ load and reject only when the condition is
// evaluated. The scan does not parse: it knows comments, `raw` blocks, string literals and the
// default delimiters, and takes `|name` as a filter and `is [not] name` as a test.

#include <string>
#include <string_view>
#include <vector>

namespace jinja2::cli
{

//! A filter or test name found in a template
struct NameUse
{
    bool isTest = false; //!< `is name` (a test); otherwise `|name` (a filter)
    std::string name;
    unsigned line = 1;   //!< Where the name starts, counted from 1
    unsigned column = 1;
};

//! Every filter and test name that the template text uses, in the order of the text
std::vector<NameUse> ScanFilterAndTestNames(std::string_view source);

} // namespace jinja2::cli

#endif // JINJA2CPP_TOOLS_CLI_LINT_H
