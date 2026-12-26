---
status: open
priority: high
area: api
depends: [0699]
touches: [CMakeLists.txt, include/jinja2cpp/, src/internal_value.h, src/]
---
# A narrow-only build: JINJA2CPP_WITH_WIDE_STRINGS=OFF

**Decision.** Ruslan, 2026-12-26 (0699's decision card): build it before the 2.0 API freeze.

**Problem.** After 0699 the static hello world of `bench/footprint` adds 5947 KiB at Release.
Symbols naming `wchar_t` are 0.68 MB of its 4.5 MB of code, and most of them are not `TemplateW`
(about 30 KB with its parser and lexer) but the wide string alternatives of `InternalValue`
(`SmallString<wchar_t>`, `HeapString<wchar_t>`, `StringView<wchar_t>`): every visitor, filter and
string method is instantiated for them, whatever the template's character type. A chat-template
runtime or a WASM module never uses wide text and pays for it.

**Proposal.** An architect plan first (public header surface and value model). A CMake option
`JINJA2CPP_WITH_WIDE_STRINGS` (default ON: the default build's exports stay as they are) that,
when OFF:
- does not build or export `TemplateW`, `TemplateEnv`'s wide loads, `ErrorInfoW`, `ResultW`,
  `TemplateModuleW` and the other wide API (the headers say which entry points exist, e.g. with a
  `JINJA2CPP_WITH_WIDE_STRINGS` macro in the installed config header, so a consumer gets a compile
  error, not a link error);
- drops the wide alternatives of `InternalValue`: a host `std::wstring` / `std::wstring_view` /
  `WMarkup` in a `Value` is converted to UTF-8 on entry (as a narrow template already renders it),
  and a value handed back to the host is a `std::string`;
- keeps `Value`'s public `std::wstring` alternatives (the header ABI of `Value` is the same in both
  configurations), so only behaviour of wide values, not layout, depends on the option.
Settle in the plan: the package managers' option names (Conan, vcpkg, Bazel), the C API and the
Python module (narrow only already), the tests (`MULTISTR_TEST` wide halves skipped or built
only when ON), a CI row for OFF, and the parity corpus (narrow only).

**Done when.** `-DJINJA2CPP_WITH_WIDE_STRINGS=OFF` builds and passes the narrow tests, a CI row
covers it, the default build's exported symbols are unchanged (abidiff), the instruction gate
holds for the default build, and `bench/footprint/run.py` reports the OFF row (expected about
0.7 MB smaller).
