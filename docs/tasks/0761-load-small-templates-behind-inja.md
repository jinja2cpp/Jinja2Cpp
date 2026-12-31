---
status: open
priority: low
area: perf
depends: [0760]
touches: [src/template_impl.h, src/template.cpp, src/template_parser.h]
---
# inja loads the two smallest templates faster than we do

**Problem.** On bare metal (task 0758, median of three rounds, master c772e7e) inja is ahead on `Load/for_range` (we are
at 0.89x) and `Load/plain_text` (0.90x), and `Load/tera_big_table` is level (1.02x). Such templates cost mostly the
fixed part of a load: settings, metadata, the arena and its seal. Tasks 0515 and 0516 took the first pieces, 0634 and
0711 undid some of the later growth.

**Proposal.** After 0760, count what is left of the fixed cost of `Load/plain_text` (the template has no tag at all)
and list it by step. Look for steps that a template without tags, or without `set`, can skip.

**Done when** both rows are at 1.00x or better on bare metal, or this file records the fixed cost as the price of named
features; no row more than 0.5% up in `bench/count.py`.
