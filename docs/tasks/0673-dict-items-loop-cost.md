---
status: open
priority: medium
area: perf
depends: [0247]
touches: [src/statements.cpp#ForStatement, src/internal_value.cpp#DictItems, bench/cases/minijinja_map_items/]
shares: [bench/README.md]
---
# `for k, v in dict.items()` over a large dict costs 3,300 instructions and 4 allocations an item

**Problem.** `Render/minijinja_map_items` (MiniJinja's `loop_map_items`: 10,000 entries, `{% for id, name in
employees.items() %}{{id}},{{name}}`) takes 3.07 ms in Jinja2C++, 3.12 ms in MiniJinja and 1.37 ms in Python Jinja2
(0.45x; the only common row where Python is clearly ahead besides `big_int_radix`'s 1.3x). `bench/count.py` gives
32.7 M instructions and 40,005 allocations for one render: 3,270 Ir and 4 allocations per item. The same loop over a
list of 10,000 numbers, or `for_range`, costs a fraction of that, so the cost is in producing the (key, value) pair and
unpacking it, not in writing the two values. `Render/minijinja_tuple_ops` (3 allocations per `(i, i + 1)` tuple) shows the
same pair cost on a smaller scale (459 k Ir for 200 iterations; 1.14x Python).

**Proposal.** Profile with callgrind (the method of 0579), then let a `for` with two targets over `items()` walk the
dict's entries without building a tuple per item, as the single-target and indexed loops already walk without one.
Keep the lifetime rules for items lent from a host dict (0572, 0573).

**Done when.** `Render/minijinja_map_items` is at least level with Python Jinja2 and under 1,000 Ir per item, with no
more than one allocation per item, and the instruction-count gate shows no other row above its bar.
