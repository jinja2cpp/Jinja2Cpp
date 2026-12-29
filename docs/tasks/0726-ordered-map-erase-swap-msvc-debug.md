---
status: done
priority: low
area: performance
depends: [0565]
touches: [include/jinja2cpp/utils/ordered_map.h]
shares: [test/limits_test.cpp]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1210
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

**Result.** Measured on MSVC Debug (windows-latest, `_ITERATOR_DEBUG_LEVEL` 2) with `OrderedMap<std::string, int>`:

| Entries | erase every key, before | after | 1000 moves and 1000 swaps, before | after |
|---|---|---|---|---|
| 2 000 | 28 ms | 3 ms | 3.5 ms | 3.1 ms |
| 10 000 | 602 ms | 16 ms | 3.5 ms | 3.2 ms |
| 40 000 | 22 069 ms | 66 ms | 3.3 ms | 3.0 ms |

`swap()` only exchanges the container proxies, so moves were already constant. `erase()` was quadratic: the list
walks its chain of tracked iterators on each erase, and the index held one per entry. The index now holds the STL's
untracked iterator when `_ITERATOR_DEBUG_LEVEL` is 2; other builds store `list::iterator` as before. This also makes
the teardown order of 0565 unnecessary. A raw `value_type*` would not do, because no `list::iterator` can be made from
it, so the fix relies on `_Unwrapped()` and `_Seek_to()` of the MSVC STL. Pinned by
`LimitsScalingTest.DictEraseAndMoveAreLinear`.
