---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1202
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

**Cause and fix (2026-12-28).** Reproduced with Ubuntu's mingw-w64 GCC 13 cross compiler
(`-DJINJA2CPP_BUILD_SHARED=ON`, toolchain file `CMAKE_SYSTEM_NAME Windows`): the import library held no
`BasicTemplate` symbol. Two causes, both GCC-specific. First, `template.h` hid the `extern template`
declarations from the library whenever `_WIN32` was defined, because MSVC rejects `extern` with dllexport
(C4910); GCC takes the export attribute of an explicit instantiation only from its first declaration, as
on ELF. The guard and the matching `#ifdef` in `src/template.cpp` now test `_MSC_VER` (clang-cl keeps the
MSVC path). Second, the inline default constructor was still not exported, so a consumer failed on
`BasicTemplate()`; it is now defined out of line in `src/template.cpp`. `BasicTemplate` is the only
explicitly instantiated exported template. With both changes the DLL exports 26 members per character
type and a probe consumer (`Template`, `TemplateW`, `Load`, `RenderAsString`) links. Not run: the
consumer itself (no Windows or Wine here); the MSYS2 job in CI-packaging is the check. MSVC and ELF
exports are unchanged (verified: the ELF symbol set is identical before and after).
