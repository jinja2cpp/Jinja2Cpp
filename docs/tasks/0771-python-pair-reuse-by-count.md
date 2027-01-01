---
status: open
pr:
priority: low
area: robustness
depends: [0770]
touches: [python/src/adapters.cpp, scripts/use_count_check.py]
---
# The Python module reuses a pair after reading a `shared_ptr` count

**Problem.** `PyIteratorItems::Enumerator::MoveNext` (`python/src/adapters.cpp`) empties and fills again the pair it
lent for the last item of `dict.items()`, `zip` or `enumerate` when `m_tuple.use_count() == 1`, then issues an acquire
fence. This is the pattern 0770 removed from `src/`. It is right today, because nothing makes a `std::weak_ptr` to the
pair, but the type does not say so. `scripts/use_count_check.py` reads only `src/` and `include/`, so it does not see it.

**Proposal.** Make the pair anew for each item and recycle only its memory, as the context map of a host's call does
(`SpareAllocator` in `src/host_call_context.cpp`), or keep the pair's items behind a count of their own. Let the check
cover `python/src`, whose compile commands the clang-tidy job already has.

**Done when.** The count and the fence are gone from `python/src`, the check covers it, and `bench/python_bench.py` shows
no loss above the perf bar on a loop over `d.items()`.
