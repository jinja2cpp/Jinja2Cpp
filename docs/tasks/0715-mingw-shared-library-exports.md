---
status: open
priority: medium
area: build
touches: [include/jinja2cpp/template.h, include/jinja2cpp/config.h, src/template.cpp, packaging/msys2/]
---
# The MinGW shared library does not export `Template`

**Problem.** Built with `-DJINJA2CPP_BUILD_SHARED=ON` by MSYS2's UCRT64 GCC 16.2, the library builds
and installs, but a consumer does not link: `jinja2::BasicTemplate<char>`'s constructor, destructor,
`Load` and `RenderAsString` are undefined references. `BasicTemplate` is exported through its explicit
instantiation (`src/template.cpp`), which MSVC honours; the MinGW result suggests GCC on Windows does
not (not verified beyond the link errors). No CI job builds with MinGW. Found by CI-packaging's MSYS2
job (0622).

**Proposal.** Make the DLL export the instantiations under MinGW too, without changing the MSVC or ELF
exports, and check the other exported templates. Then switch `packaging/msys2/jinja2cpp/PKGBUILD`
back to a shared library, which CI-packaging's consumer check covers. xrepo's `shared` config on MinGW
is affected the same way.

**Done when.** The MSYS2 package ships a DLL and its consumer checks pass.
