---
status: done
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

## Outcome

`Render/minijinja_map_items` went from 32.7 M to 9.46 M instructions (946 Ir an item) and from 40,005 to 10,004
allocations (one an item); 0.78 ms against Python Jinja2's 1.11 ms on the same machine (1.4x; it was 0.45x).
- An item of `items()` (`DictView::Item`) is a `KeyValuePair` marked `isTuple`, one boxed allocation where a two-item
  list took three (adapter, shared storage, vector), and the loop's existing pair path binds both names without the
  list enumerator `AssignTo` made. The mark keeps it a tuple to the host (`IntValue2Value`, module exports) and drops
  dictsort's `key`/`value` attributes, which a tuple has not; `std::tuple_size` keeps `auto& [key, value]` over pairs.
- A walk over a host mapping reads its entries once and makes each item when it reaches it, instead of making every
  tuple up front, and no longer asks the host for its size and storage at each step (a host's dict cannot change in a
  render). Peak memory of the case: 2.97 MB to 0.81 MB.
- Pinned by `methods.dict_items_pairs`, `_first_last`, `_pair_key`, `_pair_no_attrs`, `_unpack_other`, `_loop_peek`,
  `dict_literal_items_pairs`, and `UserCallableTestSingle.DictItemsPairReachesTheHostAsATuple`.
- `Render/minijinja_tuple_ops` (a literal tuple per item) is unchanged apart from layout: a literal tuple is a list,
  which this change does not touch.
