---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1148
priority: low
area: perf
depends: [0247]
touches: [src/statements.cpp#RenderAsParent, src/template_env.cpp, bench/cases/tera_realistic/]
shares: [bench/README.md]
---
# Small `extends` + macro pages render 1-13% behind Tera

**Problem.** The cases added from Tera's and MiniJinja's own suites (0247) show three small renders where Jinja2C++ is
not ahead of the fastest rival (median of 3 runs of 3, Release GCC 13, 4-core container, CV under 4%):

| Row | Jinja2C++ | Rival | Ratio |
|---|---:|---:|---:|
| Render/tera_realistic (`extends` + imported macros, 20 items) | 4.47 µs | Tera 3.96 µs | 0.89x |
| Render/tera_teams (4-item loop) | 832 ns | Tera 826 ns | 0.99x |
| Render/minijinja_comparison (loop, `include`, `upper`) | 2.41 µs | Tera 2.90 µs | 1.20x |

`bench/count.py`: `tera_realistic` is 53.9 k Ir with 32 allocations, `tera_teams` 9.6 k Ir with 4. The exit criterion of
0247 (Render at least on par with the fastest rival within noise) fails on `tera_realistic`. Not a regression: the rows
are new, and the older `inheritance` row is at 1.0x as well.

**Proposal.** Callgrind `tera_realistic` against `inheritance` to see what a parent/child render pays per call that a
flat template does not (the per-render setup of `RenderAsParent`, block lookups, the imported macros). Take the
cheapest pieces first; each phase must hold the instruction-count gate.

**Done when.** `Render/tera_realistic` is within 3% of Tera, or this file records the cost as a design limit.

## Outcome

`Render/tera_realistic` went from 53.9 k to 43.3 k instructions and from 32 to 22 allocations; 3.12 µs against Tera's
3.25 µs on one machine (median of 5, `rust_engines_bench`; it was 3.85 µs, 0.84x, on the same machine before).
- 10 k of the 54 k was escaping `{{ loop.index }}` under autoescape: an int went through `MarkupEscape`, which made its
  `str()`, escaped it into a second string and wrote that. `WriteEscaped` now writes a bool, an int or a float as it is
  (outside prompt mode), as their text has nothing to escape. `html_autoescape` -4.8%, `minijinja_all_elements` -21%.
- `BlocksStack::blocks` is a flat map (ankerl, keyed `HashName`) with the chains inline (`SmallVector<Entry, 2>`),
  reserved per template: the node and vector per block name took 14 allocations a render of a page that extends.
  `inheritance` -0.6% and 6 allocations fewer.
- `Render/tera_teams` stays at 0.94x-0.99x Tera (700 ns against 659 ns here): its cost is spread over the loop and the
  host map's lookups (`team.name` through `ValuesMapAdapter::GetItem`), with no single piece to take.
