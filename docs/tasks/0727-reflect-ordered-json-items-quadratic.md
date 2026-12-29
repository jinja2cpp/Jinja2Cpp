---
status: open
priority: medium
area: perf
touches: [include/jinja2cpp/json_adapter.h, src/internal_value.cpp]
---
# `d.items()` over an `ordered_json` object is quadratic

**Problem.** A walk of `items()` over data bound with `jinja2::Reflect` looks every key up
again by name. `nlohmann::ordered_json` keeps its members in a vector, so each lookup is a
linear search. `bench/count.py --data reflect --filter 'map_items'` (10,000 keys), master
faeec09, GCC 13, Release:

| Case | Converted data | Bound data |
|---|---:|---:|
| `Render/minijinja_map_items` | 6.8M instructions | 1.6G (235 times as many) |

58% of them are `memcmp` and 36% `ObjectAccessor`'s own code. The cost grows with the square
of the key count, so a large host object in a prompt template can stall a render. No other
`Render/*` case is more than 3 times its converted cost.

**Proposal.** Give the engine's pair walk a way to read a bound object's members in order, or
let the adapter find a member without scanning the vector. The first is internal; the second
may be too (the adapter can index the keys when it first lists them). A change to
`IMapItemAccessor` is public API and needs a decision.

**Done when.** The `Render/minijinja_map_items@reflect` row of the trend is within a small
multiple of `Render/minijinja_map_items`, and doubling the keys about doubles it.
