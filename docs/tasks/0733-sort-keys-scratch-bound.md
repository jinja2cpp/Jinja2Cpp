---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1230
priority: medium
area: api
depends: [0282]
touches: [src/filters.cpp, test/limits_test.cpp]
---
# The keys of a sort by many attributes are held to no limit

**Problem.** `SortedOrderByPaths` (`src/filters.cpp`) reserves one key per item and attribute before it reads any:
`{{ ([{'a': 1}] * 1000)|sort(attribute='a,' * 1000000) }}` asks for 10^9 values (32 GB) and the render ends in
`std::bad_alloc`, the one exception the library lets out. Neither `maxSequenceSize` nor `maxRenderMemory` sees the
table, and both factors come from the template.

**Proposal.** Charge the table to `maxRenderMemory`, and refuse one past the built-in cap of 2^26 values with
`ResourceLimitExceeded`. A lower `maxSequenceSize` should not refuse a sort of a list within it by two or three
attributes, so the cap cannot be compared with items times attributes as it is. `reserve` goes through `ReserveHint`.

**Acceptance.** The template above fails with `ResourceLimitExceeded` with the default limits and under
`UntrustedLimits()`; a sort of `maxSequenceSize` items by two attributes still renders.

**Found by.** The verifier of 0282.

**Outcome.** `SortedOrderByPaths` multiplies in 64 bits, refuses more than 2^26 keys (no field is named: it is the
built-in cap) and counts the table against `maxRenderMemory` while it sorts. It does not use `ReserveHint`, which
would compare the product with a lower `maxSequenceSize`. `pack(by=...)` takes the same path.
The verifier found two more ways past `maxRenderMemory` in the same step, closed too: the objects a missing attribute
makes for each key, which only noted the overdraft until the next step, and the list of attribute paths, which was not
counted. Without `maxRenderMemory` (the default) the keys' own objects are not bounded, as for any list a template
builds.
