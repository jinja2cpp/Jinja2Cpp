---
status: open
priority: medium
area: robustness
depends: [0751]
touches: [src/value_visitors.h, src/internal_value.cpp]
shares: [test/]
---
# A repeated list and a `dictsort` pair hide what they hold from the cycle collector

**Problem.** The collector sees a cycle only through objects whose `Traverse` shows what they hold. Two do not, so a cycle through them
is never freed, in a render that untrusted template text controls:

- `seq * n` makes a lazy list over a function that captured the items (`RepeatList` in `src/value_visitors.h`), which has no `Traverse`:
  `{% set ns = namespace() %}{% set ns.a = [ns] * 2 %}` leaks the namespace in a render and in a template module.
- In a template module only, a `dictsort` pair that holds a loop kept in the list it walks:
  `{% set l = [1] %}{% for x in l %}{% do l.append({'a': loop}|dictsort) %}{% break %}{% endfor %}`. A render frees it. The cause is not
  known yet.

LeakSanitizer may stay silent on a cycle this small. A host object that the template stores in it, watched through a `std::weak_ptr`, tells
in any build, as `ExpressionTest.KeptLoopsHoldingOneAnotherAreFreed` does.

**Proposal.** Give the repeated list an accessor of its own that holds its items as a value and traverses them, and look at the other
callers of `ListAdapter::CreateAdapter(size, function)` whose function captures template values. For the pair, find which reference the
walk at the module's end does not count.

**Done when.** Both templates free a host object they hold, in a render and in a module, under a unit test, and the instruction gate holds.

**Found by.** The review of 0751's fix. Both are older than it.
