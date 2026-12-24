---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1133
priority: medium
area: build
depends: []
touches: [CMakeLists.txt, cmake/public/jinja2cpp-config.cmake.in, test/package/check_package.cmake]
shares: [.github/workflows/windows-build.yml, test/package/check_package.cmake]
---
# `JINJA2CPP_MSVC_RUNTIME_TYPE=/MT` does not give a static-CRT library

**Problem.** Found by the 1.3.2 upgrade trial (task 0222, PR #1115). windows-build.yml's first
row configures `-DJINJA2CPP_MSVC_RUNTIME_TYPE=/MT` and is labelled `runtime=/MT`. A consumer of
that row's installed package built with `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` (`/MT`)
failed to link: `jinja2cpp.lib(filters.cpp.obj)`, `testers.cpp.obj`, `big_int.cpp.obj` and
`value_methods.cpp.obj` reference `__imp_modf`, `__imp_trunc`, `__imp_ldexp`,
`__imp_nearbyint` and `__imp_round`, imports from the DLL CRT (job 158585464892, LNK2001/LNK2019,
with LNK4217 warnings around them). CMakeLists.txt appends the option to
`CMAKE_CXX_FLAGS_<CONFIG>`, but `cmake_minimum_required(VERSION 3.23)` turns on policy CMP0091, so
CMake also adds its own runtime flag from `CMAKE_MSVC_RUNTIME_LIBRARY` (default `/MD`), and the
objects end up built for the DLL runtime. The CI row therefore does not test `/MT`, and a user who
asks for `/MT` gets a library that a `/MT` program cannot link.

**Proposal.** Map `JINJA2CPP_MSVC_RUNTIME_TYPE` onto `CMAKE_MSVC_RUNTIME_LIBRARY` (`/MT` ->
`MultiThreaded$<$<CONFIG:Debug>:Debug>`, `/MD` -> `...DLL`) for the library and the fetched
dependencies instead of appending flags, or deprecate the option in favour of the standard
variable. Record the runtime in the installed package (as `jinja2cpp_BIGINT` is) so a consumer
with another runtime fails at configure time rather than at link time.

**Done when.** The `/MT` row's objects are built with `/MT` (no `__imp_` CRT imports in
`dumpbin /symbols`), `test/package` or the upgrade step in windows-build.yml links a `/MT`
consumer against it, and that step passes `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` again.
