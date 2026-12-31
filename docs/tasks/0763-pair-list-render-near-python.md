---
status: open
priority: medium
area: perf
depends: [0758]
touches: [src/statements.cpp, src/value_visitors.h, bench/cases/pair_list/]
---
# A loop over a list of pairs renders only 1.07x faster than Python

**Problem.** `Render/pair_list` (`{% for k, v in pairs %}{{ k }}={{ v }}{% endfor %}`, added by 0722) is the case with the
smallest lead over Python Jinja2: 1.07x in each of three bare-metal rounds (task 0758, master c772e7e), where the average
case is 6.8x. `big_int_radix` (1.17x, task 0757) is next. 0722 made the walk cheap for the Python module, where the pair
is a Python tuple read in place; the C++ row reads the pairs from JSON data.

**Proposal.** Profile the C++ row: how many allocations and copies a pair costs from the bound JSON array to the two loop
names, and whether the walk of `dict.items()` (0673, 0727) can serve a two-item array too.

**Done when** `Render/pair_list` is at 2x of Python or better on bare metal, or this file records what the time is.
