---
status: open
priority: low
area: perf
depends: [0673]
touches: [src/internal_value.cpp#CreateValuesAdapter, src/internal_value.cpp#BySharedMutable]
---
# A tuple of two the template makes costs three allocations

**Problem.** Found while finishing 0673 (batch 29 P). `(i, i + 1)`, and an item of dict.items() wherever the item is
seen (a filter, `loop.previtem`, `set p = ...`), is `CreateValuesAdapter`: the adapter, its shared storage
(`BySharedMutable<InternalValueList>`, a ValueObject the memory budget counts) and the vector's buffer. 0673 took the
pair out of the common `for k, v in d.items()` loop, but `Render/minijinja_tuple_ops` (`{% set pair = (i, i + 1) %}
{{ pair[0] }}`, 453 k Ir and 603 allocations for 200 iterations, 1.14x Python) still pays three allocations a tuple.
A tuple is never changed in place, yet it has a list's storage, shared by its copies so that an append is seen through
each name. Every `GetMutableItems`/`HasMutableItems` reader (about 60 sites) relies on that storage being a
`std::vector`.

**Proposal.** In order of risk:
1. Put the storage inside the adapter when the list is made (one object, with the vector's buffer the second
   allocation); copies made by `CreateGenericList` and `MakeHostCopy` keep the adapter instead of sharing the storage.
   Two allocations a tuple, no reader changes.
2. Only after a design review: an inline two-item tuple accessor (items in the object, `HasMutableItems` false), with an
   audit of every reader that asks for mutable items or a tuple (the readers that broke for the KeyValuePair attempt in
   0673 are the list to start from: `%` formatting, truncate, startswith, urlencode, reverse, module exports, host
   lending).

**Done when.** `Render/minijinja_tuple_ops` makes at most two allocations a tuple, with no other row above the gate.

**Update 2026-12-28 (perf scout).** On ae9f88b this is the Render row closest to Python: 1.08x (three runs, 1.06x to
1.08x, CV under 2%), with `big_int_radix` next at 1.34x. 452,400 Ir and 603 allocations; `malloc`, `free`, `_int_free`
and `operator new` are about 20% of it.
