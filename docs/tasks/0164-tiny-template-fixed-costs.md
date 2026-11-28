---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1038
priority: low
area: perf
depends: []
touches: [src/template_impl.h, src/render_workspace.h, src/render_workspace.cpp, src/render_context.h]
---
# Tiny templates: the last places another engine is ahead

**Problem.** The 2026-10-12 engine comparison (master 587e5ed, median of 3 `bench/run.py`
runs, /mnt/project-files/perf-track/2026-10-12-engines.md) has Jinja2C++ ahead of MiniJinja
on every Render case, and ahead of Tera 2 on 9 of 11. What is left is fixed cost on tiny
templates:

| Benchmark | Jinja2C++ | Tera 2 | MiniJinja |
|---|---:|---:|---:|
| `Render/substitute` | 215 ns | 165 ns | 443 ns |
| `Render/plain_text` | 93 ns | 91 ns | 329 ns |
| `Load/strings` | 8.38 µs | | 7.07 µs |
| `Load/plain_text` | 360 ns | 1.4 µs | 319 ns |
| `Load/config_file` | 9.98 µs | | 8.98 µs |

`Render/substitute` (`{{ message }} from Parser! - {{ number }}`, 2,208 instructions) spends
its time outside the two lookups. `callgrind_annotate`, self cost:
- `ValueRefExpression::EvaluateRef` 15.5%
- `TemplateImpl::Render` 12.3%
- the user `ValuesMap` robin_hood lookup 11.3%
- `RenderWorkspace::EmptyMaps` 8.6%, which clears the lent tables even when nothing was
  written; this is 0160's lazy-lend idea
- `TemplateRenderer::RenderBody` 6.2%
- a `std::string` construction per render 3.3%
- `RenderContext` construction and destruction 5.4%

`Load/strings` is 13% in `TagLexer::LexToEnd`. The rest is spread across the parser, the
arena moves and filter-name lookup (`FindBuiltinFilter` 1.9%).

**Proposal.** Profile `Render/substitute` and `Render/plain_text` first. Make the workspace
lend lazy, so `EmptyMaps` runs only for tables a render wrote. Find and drop the per-render
string. Fold `RenderContext` setup into `TemplateImpl::Render`. Then look at `Load/strings`
for per-tag costs that MiniJinja does not pay.

**Done when.** `Render/substitute` is at or under 1,700 instructions (-23%, about Tera's
time) and `Render/plain_text` is under 900, with no Render case worse than +0.3%. Load is a
stretch goal: `Load/strings` within 5% of MiniJinja's time.

**Scout 2026-11-09 (master 8a573d2,
/mnt/project-files/perf-track/2026-11-09-scout.md).** The per-render fixed cost grew again
in the week of 11-02: `Render/plain_text` went from 1,007 to 1,021 Ir (+14) and
`Render/substitute` from 2,223 to 2,254 (+31). The new items:
- #784 and #801 each copy one field into the `IRendererCallback` base on every render:
  `promptEscaper` and `sandboxPolicy` (src/render_context.h:160-170, set at
  src/template_impl.h:877-878). +2 Ir each.
- #733's three RenderContext fields and #751's closure-frame state (`m_endsBeforeRender`,
  `m_captures`). +5 Ir each.
- #774's print path. +18 Ir on `substitute`.

Fold them in this task's first step:
- give `IRendererCallback` one `const LoadSettings*` instead of a field per feature;
- initialise the closure and capture fields with one store, or on first use;
- re-check #774's `ValueRenderer` layout.

Expected: -6..-10 Ir on `plain_text` and up to -20 on `substitute`. Without this, every new
per-template feature keeps adding a store to every render. Tera still renders `substitute`
faster (0.92x).

**Result 2026-11-28 (master 7171afd; `bench/count.py`, pinned hash key).** 0513 already took
`Render/substitute` past this task's bar (1,652 Ir on master). This step:
- `IRendererCallback` keeps one `const LoadSettings*` instead of a field per feature: the
  settings, dialect, sandbox policy and prompt escaper are read through it, and
  `GetSettings`/`GetDialect` are no longer virtual. A new per-template feature reads its
  `LoadSettings` field and adds no store to the render.
- The built-in globals (`GetBuiltinGlobals`, a call with a guard per render) are chosen by
  the first render of a `LoadSettings` and kept there; later renders pay a load and a test.
  Not chosen when the settings are made: building the built-ins before the first Load
  changed the heap every later Load allocates from (`Load/mitsuhiko_table_wide` +0.63% in
  `_int_malloc`).
- One empty map for the external scope and absent globals (one guard test less).

`Render/plain_text` 971 to 950 (-2.2%), `Render/substitute` 1,652 to 1,631 (-1.3%), the
RenderTo/RenderSink rows of both -1.7..-3.4%. The `plain_text` bar (under 900) is not met. Where its
950 go now: the returned string's reserve and malloc (~125) and the host's free (~85),
`Flush`'s append (~78), `RenderBody`'s frame and guards for one node (~128),
`RenderContext` construction and destruction (~125), the globals snapshot's shared_ptr copy
and release (~30, task 0611), the three stack protectors (~18, hardening) and a tail of
2-5 Ir pieces in `RenderCore`. Skipping the reserve for outputs that fit the stream's
buffer was tried: the growth path of `append` costs more (+26).

