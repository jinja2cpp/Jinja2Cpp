---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1178
priority: medium
area: perf
depends: [0615]
touches: [CMakeLists.txt, src/]
---
# A static Jinja2C++ program adds 9.3 MB; the rivals add 0.3-0.5 MB

**Problem.** Found by the footprint table of 0615 (`bench/footprint/run.py`, `bench/README.md`
"Footprint and portability"). A hello world that loads and renders `Hello {{ name }}!` grows by
9271 KiB stripped at CMake's Release (-O3) and 6475 KiB at MinSizeRel, against 268-549 KiB (176-381
at -Os) for inja, minja, llama.cpp's `common/jinja` and jinja.cpp. A runtime that wants a chat
template engine and weighs size (a phone app, a WASM module) stops reading there. The cause is
code, not data: of the 7.0 MB of `.text`, symbols naming `wchar_t` take at least 1.6 MB (the filters
and string methods exist for `char` and `wchar_t`), `.eh_frame` and `.gcc_except_table` 1.1 MB, and
the Unicode name table is 0.45 MB (the trimmed row of the table, without the name table and the
chat preset, saves only 5%). The program pulls in the whole engine because `Template::Load`
reaches every filter, test and statement through registries, so `--gc-sections` has nothing to drop.

**Proposal.** Measure first, with `bench/footprint/run.py --only static` and `bloaty` or
`nm --size-sort` on the unstripped program: (1) what the wide-string instantiations cost and
whether narrow-only is a build option (`JINJA2CPP_WITH_WIDE_STRINGS`) a chat-template runtime can
turn off, which touches the public header surface, so an architect plan first; (2) whether filters
and tests can be linked only when a template names them (registration by static initialisers is
what defeats gc-sections); (3) -Os or -O2 for cold code (error paths, formatters) with `-O3` kept on
the render path; (4) `-fno-exceptions` is not an option (`src/` has 234 `catch` sites although the library reports errors through
`Result`), so the 1.1 MB of unwind tables stays unless those go. Record each step's gain in the table; no gate on the render
benchmarks may move (`scripts/preflight.sh --perf`).

**Done when.** The static hello world adds at most half of today's 9.3 MB at Release without
a slower render case, or the task records why not and the README names the size as a known cost.

**Result (batch 31 S, 2026-12-26).** Measured with `nm --size-sort -S`, a linker map per object
file and `bench/count.py` (GCC 13.3, the static hello world of `bench/footprint`, stripped, minus
the empty program):

| Step | Release (KiB) | Instructions |
|---|---:|---|
| master 2d75a71 | 9271 | |
| library compiled with `-ffunction-sections -fdata-sections` (shared library also linked with `--gc-sections` / `-dead_strip`) | 6226 | 0.00% on every case |
| `ApplyStringConverter` reads `AsStringView` instead of `std::visit` (1526 dispatch stubs, 160 KB, plus their tables) | ~5990 | 0 to -4.4% |
| generated Unicode tables `inline constexpr` (were internal-linkage `constexpr`, 2-3 copies, 46 KB) | 5947 | unchanged |

MinSizeRel: 6475 -> 3855. Shared row: 9720 -> 6976. Worst case of the gate on the landed set:
+0.22% (Render/big_int_radix), best -4.37%.

Tried and not landed:
- `-O2` for the library: another -350 KiB but +5 to +15% instructions on Load and Render.
- The operator TypeError out of line: `BinaryMathOperation::ThrowUnsupported<L, R>` had 2683
  instantiations (2.2 MB before `--gc-sections`, 391 copies / 335 KB after). Out of line it gives
  -930 KiB but +4 to +8% Render instructions with GCC, whose inline budget shrinks with the unit:
  99 hot helpers stop being inlined. Filed as 0709 with the patch.
- Linking only the filters and tests a template names (item 2): not possible without a public
  API, since templates are only known at run time and `Load` must reach every registry entry.
- Narrow-only build (item 1): after the cuts, symbols naming `wchar_t` are 0.68 MB of the 4.5 MB of
  code, mostly the wide string alternatives of `InternalValue` (`TemplateW` and its parser about
  30 KB). An option would have to drop those alternatives (a host `std::wstring` stored as UTF-8),
  a value-model change; an opt-in OFF switch keeps the default build's exports, so it is additive.
  Ruslan chose on 0699's decision card (2026-12-26) to build it before the freeze: task 0710.
  Correction (2026-12-27): 0710's prototype saves 324 KiB, not 0.68 MB; half of those symbols are
  narrow code whose names mention a wide type. Ruslan postponed it past 2.0 the same day.
- `-fno-exceptions`: unchanged reason above; unwind tables are now 0.5 MB.

So the "half of 9.3 MB" bar (4635 KiB) is not reached at Release (5947; it is at MinSizeRel), and
`bench/README.md` names the remaining size as a known cost with this breakdown. What would close
the rest: 0709 (~0.3-0.9 MB), the narrow-only option 0710 (~0.3 MB, measured), `JINJA2CPP_WITH_UNICODE_NAMES=OFF`
(0.45 MB, already an option).
