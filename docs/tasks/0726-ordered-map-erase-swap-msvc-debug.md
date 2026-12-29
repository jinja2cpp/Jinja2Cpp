---
status: open
priority: low
area: performance
depends: [0565]
touches: [include/jinja2cpp/utils/ordered_map.h]
shares: [test/limits_test.cpp]
---
# OrderedMap erase and swap may still walk MSVC's iterator chain in Debug builds

**Problem.** Task 0565 made the teardown of an `OrderedMap` linear under MSVC checked iterators
(`_ITERATOR_DEBUG_LEVEL != 0`) by destroying the list before the index that holds its iterators. The verifier of #1199
noted two paths that may stay O(n) per call there and were not measured: `erase()` of one entry (the list node's
iterators, including the one the index holds, unlink by walking the list's iterator chain) and `swap()`, which every
move uses. An erase-all loop over a big dict, or moving a big map, would then be quadratic in an MSVC Debug build.

**Proposal.** Time `erase` of every key of a 40000-entry `ValuesMap`, and a chain of moves of one, on MSVC Debug in CI
(the cloud has no MSVC; a temporary probe workflow worked for 0565). If either is superlinear, hold raw `value_type*`
in the index instead of `list::iterator`, or release in a way that unlinks in one pass. Pin it with a ratio test
next to `LimitsScalingTest`.

**Acceptance.** Time of 4n entries over n entries is under 10 for erase-all and for move on MSVC Debug.
