---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1199
priority: medium
area: performance
depends: [0545]
touches: [include/jinja2cpp/utils/ordered_map.h, test/limits_test.cpp]
shares: [test/limits_test.cpp]
---
# Set methods over a big range are thousands of times slower in MSVC Debug than in a GCC Debug build

**Problem.** In merge train #973, `Limits/LimitsTest.DefaultsRender/MemorySetSubsetOfRange`
(`{% set s = {1: 0, 2: 0}.keys() - [] %}{{ s.issubset(range(300000)) }}`, default limits) took 1,116,342 ms on
"MSVC C++23 Debug /MD shared=false", and `MemorySetUnionOfRange` ran past the 2400 s ctest timeout. The same tests take
442 ms and 1051 ms in a Linux GCC Debug build (libstdc++ debug mode on: about 4 minutes for the whole suite). With the
old sizes (range(3000000)) the two MSVC Debug jobs ran for 6 hours. A gap of about 2500x is more than Debug iterator
checks explain, so a step of `SetEntries` (building the `InternalDict` of hash tokens from `ConvertToList(range)`,
`MakeDictKey`, `try_emplace`, `ChargeRenderMemory`) is probably quadratic or close to it under MSVC's Debug CRT or
`_ITERATOR_DEBUG_LEVEL=2`. It may also hit MSVC Release with smaller constants, and it reaches any template that
calls a set method on a big iterable.

The 0545 tests were cut to range(20000) under a 256 KiB budget in #971 to unblock the train, so the corpus no longer
shows the problem; this task pins it.

**Proposal.** Time `s.issubset(range(N))` for N = 10^4, 10^5, 3*10^5 on an MSVC Debug and a Release build (a CI
job step, since the cloud has no MSVC) to see how it scales, find the step that grows faster than linear and fix it.
Then add a limits or bench case with a size that fails if the time grows again.

**Acceptance.** MSVC Debug runs `s.issubset(range(300000))` within 20x of a GCC Debug build, and the scaling is
linear.

**Cause (measured on MSVC Debug and Release in CI, PR #1199).** Release is linear. In Debug, `issubset(range(20000))`
spent 52 ms building the table of hash tokens and 711 ms destroying it (7.7, 28, 112 and 711 ms at 2500 to 20000
items). `InternalDict` is an `OrderedMap`: a `std::list` plus a `std::unordered_map` index whose values are list
iterators. With checked iterators (`_ITERATOR_DEBUG_LEVEL != 0`, the Debug default) each live iterator is registered in a
chain of its list, and one that dies while the list lives unlinks itself by walking that chain, so releasing an index of
n entries is O(n^2). `SetEntries`, the hash and the memory charges were never the problem. Every dict and `ValuesMap`
of a Debug build had it.

**Fix.** `~OrderedMap` and `clear()` empty the list first; its destruction unlinks every iterator in one pass, so the
index then releases them in O(1). Test: `LimitsScalingTest` (time of 4n over n for three set methods and a dict).

**Result (MSVC Debug /MD, CI of PR #1199).** `issubset(range(20000))` 1024 ms before, 64 ms after; `range(300000)`
1225 ms, against 403 ms in the GCC Debug build here (3x, acceptance 20x). Time of 4n over n: x4.1 to x4.3. MSVC Release
was linear before and is unchanged.

Filed 0726: `erase()` and `swap()` of a large map on MSVC Debug were not measured.
