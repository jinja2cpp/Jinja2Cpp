---
status: open
priority: low
area: perf
depends: [0731]
touches: [src/filters.cpp]
---
# `sum(start=[])` copies the list it builds for each item

**Problem.** `{{ ([[1]] * n)|sum(start=[]) }}` adds two lists for each item, and each addition makes a new list of all
the items so far: 0.09 s for 4,096 items, 1.4 s for 16,384 (Release), so hours for the 2^20 that `UntrustedLimits()`
allows. It is one step to `maxRenderSteps`; only `maxRenderTime` stops it. Python's `sum` is quadratic there too.

**Proposal.** The sum owns its running list after the first addition, and nothing else can see it: append the next
list's items to it in place when both are plain lists. An operand with an operator of its own (a host object, a tuple,
a user's list type in the Python module) keeps the addition it has, and so does every error.

**Acceptance.** A `LimitsScalingTest` row; the parity corpus unchanged; the `start` list a template passes is not
changed by the sum.

**Found by.** The sweep of 0731.
