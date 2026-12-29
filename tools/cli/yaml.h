#ifndef JINJA2CPP_TOOLS_CLI_YAML_H
#define JINJA2CPP_TOOLS_CLI_YAML_H

// The YAML reader of `jinja2cpp render --data FILE.yaml` (docs/tasks/0682). The text is parsed by
// yaml-cpp and converted to the JSON document the JSON path produces, so the two formats share the
// code that turns a document into params. The conversion follows PyYAML's safe_load, the reader
// j2cli and Ansible users know: YAML 1.1 plain scalars (`yes`, `off`, `0755`, `1_000`, `.inf`),
// anchors, aliases and `<<` merge keys. It is bounded: an alias is expanded when it is converted,
// so the number of nodes, the depth and the file size are capped (a "billion laughs" document is rejected).

#include "exact_json.h"

#include <cstddef>
#include <optional>
#include <string>

namespace jinja2::cli
{

//! The most nodes (scalars, sequences and mappings, after aliases and merges are expanded) a document may have
inline constexpr std::size_t kYamlMaxNodes = 1'000'000;
//! The deepest nesting a document may have (the library's JSON reader stops at 128 levels)
//! The largest file read, in bytes: yaml-cpp builds the whole tree before the node cap applies
inline constexpr std::size_t kYamlMaxBytes = 16u * 1024u * 1024u;
//! The most scalar bytes (keys and strings, after aliases are expanded) a document may have: an alias of a big string is a copy of it
inline constexpr std::size_t kYamlMaxExpandedBytes = 64u * 1024u * 1024u;
inline constexpr std::size_t kYamlMaxDepth = 100;
//! The widest integer, in decimal digits, as Python's int() and str() limit them
inline constexpr std::size_t kYamlMaxDecimalDigits = 4300;

/*!
 * \brief Reads a YAML document as JSON
 *
 * @param text  The document (one document: several are an error, as for PyYAML)
 * @param error Receives the reason, with a line and column where there is one
 * @return The document, or nullopt with `error` set
 */
std::optional<tools::ExactJson> ParseYaml(const std::string& text, std::string& error);

} // namespace jinja2::cli

#endif // JINJA2CPP_TOOLS_CLI_YAML_H
