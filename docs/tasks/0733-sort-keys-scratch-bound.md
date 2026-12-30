---
status: open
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
