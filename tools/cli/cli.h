#ifndef JINJA2CPP_TOOLS_CLI_CLI_H
#define JINJA2CPP_TOOLS_CLI_CLI_H

// The `jinja2cpp` command-line tool (docs/tasks/0619): `render` and `check`. The program's
// main() only calls Run, so the tests can drive the tool in process.

#include <iosfwd>
#include <string>
#include <vector>

namespace jinja2::cli
{

//! Exit codes of the tool
enum ExitCode
{
    ExitOk = 0,      //!< Rendered, or every template checked clean
    ExitFailure = 1, //!< A template failed to load or render, or `check` found a problem
    ExitUsage = 2,   //!< A bad command line, or a file that could not be read or written
};

/*!
 * \brief Runs the tool
 *
 * @param args Arguments after the program name
 * @param in   Standard input (`-` as a file name)
 * @param out  Standard output
 * @param err  Standard error
 * @return One of \ref ExitCode
 */
int Run(const std::vector<std::string>& args, std::istream& in, std::ostream& out, std::ostream& err);

} // namespace jinja2::cli

#endif // JINJA2CPP_TOOLS_CLI_CLI_H
