---
status: open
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
