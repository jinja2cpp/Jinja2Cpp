---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1148, https://github.com/jinja2cpp/Jinja2Cpp/pull/1162
priority: medium
area: perf
depends: [0247]
touches: [src/statements.cpp#ForStatement, src/internal_value.cpp#DictItems, src/internal_value.cpp#DictViewEnumerator, src/internal_value.h#IListAccessorEnumerator, bench/cases/minijinja_map_items/]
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


## Progress (batch 28 P)

`Render/minijinja_map_items` went from 32.7 M to 16.4 M instructions (1,640 Ir an item) and from 40,005 to 30,004
allocations (three an item); 1.22 ms against Python Jinja2's 1.10 ms on the same machine (0.90x; it was 0.45x).
- A walk over a host mapping reads its entries once and makes each item when it reaches it, instead of making every
  tuple up front (peak memory of the case 2.97 MB to 0.81 MB).
- A two-name target over a tuple of two the template made binds both items in place (`RenderLoopInSlots`), and
  `AssignTo` reads a plain list's items without making an enumerator (`PlainListItems`): one allocation and about
  1,000 Ir an item fewer, for every `for a, b` and `set a, b` over a template's own list or tuple.

- Found on the way (the Python module's corpus run): `truncate` of a host sequence (a Python tuple, a deque, the
  pair of a Python dict's `items()`) raised "has no len()"; it reads the host's `len()` now, as `length` does.

**Tried and dropped.** Making the item a `KeyValuePair` (dictsort's pair, one allocation, 946 Ir an item, 1.4x Python)
broke the item as a tuple wherever a consumer asks `AsList`: `%` formatting, `truncate`, `startswith`, `urlencode`,
lending a macro inside it to a host callable, and module exports (verifier round 1). Those gaps exist for dictsort pairs
already and are filed as 0689.

**Still open.** The three allocations are the tuple itself (`CreateValuesAdapter`: the adapter, its shared storage, the
vector). A two-item tuple with its items inline would be one allocation, but it is a list accessor of its own that every
`GetMutableItems` reader would have to accept: a value-model change for a design review, not this perf round.

## Done (batch 29 P)

`Render/minijinja_map_items` is at 6.85 M instructions (685 Ir an item; it was 16.4 M after batch 28 P and 32.7 M
before) and 4 allocations a render (30,004): 0.53 ms against Python Jinja2's 1.15 ms on the same machine (2.2x
Python; it was 0.45x). No other row of `bench/count.py` moved by more than +0.2%.
- A loop over two names whose walk yields pairs (`IListAccessorEnumerator::YieldsPairs`, a walk of dict.items()) and
  whose body cannot reach `loop` (it does not name it and the loop has no filter) takes each key and value from the
  walk (`MoveNextPair`) and binds them to the names (`RunPairWalk` in statements.cpp): no pair is made. Anything that
  could see the item (`loop.previtem`, `loop.nextitem`, a filter, an include that names `loop`) keeps the walk that
  makes pairs. The two step functions share one `Step` in `DictViewEnumerator`, so they read the dict the same way.
- `CreateValuesAdapter` makes its adapter with `new` where GCC had put `MakeRef<Adapter>` out of line once the walk
  changed (+1.1% on `minijinja_tuple_ops`).
- `ForLoopPairWalkTest` renders every body over a host dict, a template dict, a nested host dict and an empty one
  three ways (the pair walk, the filtered walk, the unpacking of `p`) and compares; parity cases
  `statements.for_items_pair_*`.

The two-item tuple a template makes (`minijinja_tuple_ops`, three allocations a tuple) is 0692.
