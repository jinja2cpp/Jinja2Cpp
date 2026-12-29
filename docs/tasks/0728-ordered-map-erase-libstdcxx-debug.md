---
status: open
priority: low
area: performance
depends: [0726]
touches: [include/jinja2cpp/utils/ordered_map.h]
shares: [test/limits_test.cpp]
---
# OrderedMap erase is quadratic under libstdc++'s debug containers

**Problem.** With `_GLIBCXX_DEBUG`, `std::list::erase` visits every safe iterator attached to the list, and the index
of an `OrderedMap` holds one per entry, so erasing every key of n entries takes O(n^2): 20 ms at 2 000, 450 ms at
10 000 and 7 100 ms at 40 000 (GCC, `-O0`). `swap()` repoints each of them, so one move is O(n) there too (1 000 moves
and 1 000 swaps: 17, 65 and 637 ms). Only debug-mode builds are affected, among them the debug-containers CI job.

**Proposal.** As 0726 did for MSVC: let the index hold the unchecked `list` iterator (`base()` of the safe one) and make
a safe one on the way out. That uses a libstdc++ internal constructor and takes the index's iterators out of the debug
mode's checking, so weigh it against leaving the mode slow.

**Done when.** `LimitsScalingTest.DictEraseAndMoveAreLinear` passes under `_GLIBCXX_DEBUG` with its guard removed, or
this task is dropped.
