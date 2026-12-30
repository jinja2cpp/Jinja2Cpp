---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1229
priority: low
area: perf
depends: [0713]
touches: [python/src/adapters.cpp, src/public_host_object.cpp, src/internal_value.cpp, src/filters.cpp, include/jinja2cpp/host_object.h, bench/cases/]
---
# The Python module's other walks over pairs are slower than Jinja2's

**Problem.** 0713 made `{% for k, v in d.items() %}` over a Python dict faster than Jinja2. Three walks near it, which no
bench case has, are not. Measured per item over 10,000 string pairs (`{{ k }}` as the body, 2026-12-28, one machine):

| Walk | Jinja2 | Module |
|---|---:|---:|
| `for k, v in pairs` (a Python list of tuples) | 47 ns | 146 ns |
| `for k, v in d\|items` | 71 ns | 364 ns |
| `for k, v in d\|dictsort` | 206 ns | 321 ns |

A list of tuples makes a host object for each tuple (`HostResult::SetHostObject`), as `d.items()` did. `|items` and
`|dictsort` read a host mapping's keys and look every value up again. A loop with an empty body over `d.items()` also stays
slower (25 against 82 ns): each key and value is copied into the engine, where Python binds a reference.

**Proposal.** Read the pairs of a host sequence in place in the pair walk; read an exact dict's items in one pass for
`|items` and `|dictsort`. Add a bench case for a list of pairs first, so that the gain is held.

**Done when.** The three rows are above 1.00 of Jinja2, or the reason one cannot be is recorded in `docs/python.md`.

**Outcome (2026-12-30).** Per item over 10,000 string pairs, on another machine and Python 3.13, before and after:

| Walk | Body | Jinja2 | Before | After |
|---|---|---:|---:|---:|
| a list of tuples or lists | `{{ k }}` | 34 ns | 138 ns | 43 ns |
| `d\|items` | `{{ k }}` | 44 ns | 247 ns | 84 ns |
| `d\|dictsort` | `{{ k }}` | 185 ns | 225 ns | 190 ns |

- **A list of pairs.** `IHostObject::PairAtTo`, a new optional read next to `ItemAtTo`, writes the two items of a pair into the
  engine; no host object is made for a pair that a loop over two names only takes apart.
- **`|items`, `|dictsort`.** The module reads an exact dict in one pass (`PyHost::Items`). `|items` keeps the pairs and hands
  the loop each key and value; the tuples are made at the first read of anything else. Its result can still be read again, as
  the other filters' (0101).
- **Bench.** `pair_list` and `pair_filters` print both names; the module renders both faster than Jinja2.
- **Not above 1.00.** With a body that prints one short name, the list of pairs and `|items` stay behind Jinja2, and `|dictsort`
  is level with it. `docs/python.md` gives the reason: both strings of a pair are copied into the engine, where Python binds a reference.
- **Found on the way.** `groupby` with a NaN key never ended and took all memory; the first item of a group is now its own. Filed 0737 (one
  NaN object is two groups) and 0738 (`xmlattr` and `urlencode` over a dict that a value changes).
