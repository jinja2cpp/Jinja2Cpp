---
status: open
priority: low
area: api
depends: [0699]
touches: [CMakeLists.txt, include/jinja2cpp/, src/internal_value.h, src/]
---
# A narrow-only build: JINJA2CPP_WITH_WIDE_STRINGS=OFF

**Decision.** Ruslan, 2026-12-26 (0699's decision card): build it before the 2.0 API freeze.
**Changed 2026-12-27** (Ruslan, decision card): postponed past 2.0, because the measured gain is half
of the estimate and the option is additive, so the freeze does not wait for it.

**Problem.** After 0699 the static hello world of `bench/footprint` adds 5947 KiB at Release.
Symbols naming `wchar_t` are 0.68 MB of its 4.5 MB of code, and most of them are not `TemplateW`
(about 30 KB with its parser and lexer) but the wide string alternatives of `InternalValue`
(`SmallString<wchar_t>`, `HeapString<wchar_t>`, `StringView<wchar_t>`): every visitor, filter and
string method is instantiated for them, whatever the template's character type. A chat-template
runtime or a WASM module never uses wide text and pays for it.

**Measured (2026-12-27, GCC 13, prototype on 4cd0466).** The estimate above is about twice the
real gain. Half of the 0.68 MB is narrow code whose mangled names mention a wide type (visits over a
variant that also has a wide alternative), and it stays when the wide alternatives go.

| Static hello, stripped | ON | OFF | Saved |
|---|---:|---:|---:|
| Release (-O3) | 6,148,744 B | 5,816,968 B | 324 KiB (5%) |
| MinSizeRel (-Os) | 3,982,152 B | 3,789,640 B | 188 KiB (5%) |

About 110 KiB of symbols naming `wchar_t` remain when OFF, the ceiling of any further cut. With the
option ON all 60 Release objects disassemble as on master, and the default build's public API gains
one macro (`JINJA2CPP_HAS_WIDE_STRINGS` in `features.h`) and nothing else: the option is additive
and can also land after the API freeze.

**Plan.**
- `InternalValue` loses its three wide string alternatives; `AsStringView<wchar_t>` returns nothing;
  the string initialisers convert wide text to owned UTF-8, so no view of host text is left behind.
- `IsWideTarget()` and `OutStream`'s character size become constants; every use of
  `TemplateImpl<wchar_t>` is gated. `TargetString` and the wide `PromptMatcher` stay (little gain).
- Gated headers: `TemplateW`, `ErrorInfoW`, `OutputSinkW`, `TemplateModuleW`, `ResultW`,
  `LoadTemplateW`, `FromString(std::wstring_view)`, with a `static_assert` in `BasicTemplate<wchar_t>`.
  `OpenWStream` stays pure virtual (vtable), `WMarkup` and wide `MakeCallable` parameters stay.
  No public layout may depend on the macro.
- `BUILD.bazel` must substitute the new `features.h.in` variable, or the Bazel build breaks.
- Behaviour when OFF: a wide argument reaches a callable as `std::string`; items inside a host's own
  list or map stay `std::wstring`; converted text counts against the render memory budget.
- Tests: about 190 blocks in 45 files name the wide API and need gates, as do the fuzz and bench
  dispatches. CI: OFF on one existing Linux row and one Windows row (16-bit `wchar_t`).
- Traps: a header that misses `features.h` reads the macro as 0 and hides the wide API;
  `OwnedTextOfView` checks the wide length while UTF-8 can be four times longer.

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
0.3 MB smaller).
