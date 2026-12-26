---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1158
priority: low
area: build
depends: [0619]
touches: [tools/cli/]
---
# `jinja2cpp` on Windows reads non-ASCII paths

**Problem.** `main()` of the tool takes the narrow `argv`, which Windows gives in the ANSI code page, and the tool
opens files with `std::filesystem::path(std::string)`, which reads it in the same code page. A template, data or
output path with characters outside that page fails or opens another file, and `ConfinedFileSystem` takes a narrow
root too. Linux and macOS (UTF-8) are not affected. Found by the verifier of 0619.

**Proposal.** On Windows use `wmain` (or `CommandLineToArgvW`), convert the arguments to UTF-8, and build paths with
`std::filesystem::path(std::u8string)` under C++20 or `u8path` under C++17 (a helper, since `u8path` is deprecated in
C++20 and the build uses -Werror). Check what `ConfinedFileSystem` does with a UTF-8 root on Windows first.

**Done when.** A test on the Windows CI job renders a template whose path contains a non-ASCII character, with data
and output files named likewise, and `docs/cli.md` drops the note.
