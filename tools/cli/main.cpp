#include "cli.h"

#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

#include <limits>
#endif

namespace
{

#ifdef _WIN32
// The narrow argv of Windows is in the ANSI code page, which cannot name every file (docs/tasks/0684):
// take the command line as UTF-16 and hand the tool UTF-8
std::string ToUtf8(const wchar_t* text)
{
    const int count = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (count <= 1)
    {
        return {};
    }
    std::string result(static_cast<std::size_t>(count), '\0');
    if (::WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), count, nullptr, nullptr) != count)
    {
        return {};
    }
    result.pop_back(); // the terminating zero
    return result;
}

bool CollectArguments(std::vector<std::string>& args)
{
    int wideCount = 0;
    wchar_t** wide = ::CommandLineToArgvW(::GetCommandLineW(), &wideCount);
    if (!wide)
    {
        return false;
    }
    for (int i = 1; i < wideCount; ++i)
    {
        args.push_back(ToUtf8(wide[i])); // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic): the C arguments array
    }
    ::LocalFree(wide);
    return true;
}
#endif

} // namespace

int main(int argc, char** argv)
{
    std::vector<std::string> args;
#ifdef _WIN32
    // The output is bytes (UTF-8), not text: no newline translation
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    if (!CollectArguments(args))
    {
        std::cerr << "jinja2cpp: cannot read the command line\n";
        return jinja2::cli::ExitUsage;
    }
    static_cast<void>(argc);
    static_cast<void>(argv);
#else
    for (int i = 1; i < argc; ++i)
    {
        args.emplace_back(argv[i]); // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic): the C arguments array
    }
#endif
    return jinja2::cli::Run(args, std::cin, std::cout, std::cerr);
}
