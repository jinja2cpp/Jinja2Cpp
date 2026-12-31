---
status: open
priority: low
area: robustness
depends: [0731]
touches: [src/recursion_guard.h, src/recursion_guard.cpp, test/limits_test.cpp, docs/security.md]
---
# A step on a long string costs `maxRenderSteps` as much as one on a letter

**Problem.** `maxRenderSteps` counts a filter call as one step whatever it reads, so the budget of `UntrustedLimits()`
allows hours of work: 100,000 rounds of `upper` on 2^20 characters take 16 s and a few percent of it. Since 0731
`maxRenderTime` stops such a render at 30 seconds, but where it stops depends on the machine and its load.

**Proposal.** Let the work that long steps count for the deadline (`CountWork`, `WorkMeter`, docs/tasks/0282) use up
steps too, one for some thousands of characters or items, so that the budget bounds the work the same way everywhere.
Steps are documented as an approximate unit that may change, so this needs no API change. It makes every render with a
step limit count its work, which costs about what a deadline does (1% to 4% in small loops): measure that first.

**Acceptance.** The loop above fails with `maxRenderSteps` at the same step on every run; the chat-template benchmarks
stay far below the budget; `bench/count.py` is unchanged without limits.

**Found by.** The measurements of 0731.
