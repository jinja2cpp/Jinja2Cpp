#ifndef JINJA2CPP_TOOLS_CLI_CLI_H
#define JINJA2CPP_TOOLS_CLI_CLI_H

// The `jinja2cpp` command-line tool (docs/tasks/0619): `render` and `check`. The program's
// main() only calls Run, so the tests can drive the tool in process.

#include <filesystem>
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

/*!
 * \brief The file system path of a UTF-8 string
 *
 * The tool's arguments, and the paths in its reports, are UTF-8 on every platform (on Windows main()
 * converts the command line from UTF-16). `std::filesystem::path(std::string)` would read them in the
 * ANSI code page there (docs/tasks/0684), so every path the tool opens goes through this function.
 */
std::filesystem::path PathFromUtf8(const std::string& text);

//! The UTF-8 string of a path (the inverse of \ref PathFromUtf8)
std::string PathToUtf8(const std::filesystem::path& path);

} // namespace jinja2::cli

#endif // JINJA2CPP_TOOLS_CLI_CLI_H
