---
status: open
priority: low
area: perf
depends: [0713]
touches: [python/src/adapters.cpp, src/public_host_object.cpp, src/filters.cpp]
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
