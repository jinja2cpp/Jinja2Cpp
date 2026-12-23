---
status: open
priority: medium
area: robustness
depends: []
touches: [src/recursion_guard.cpp, test/recursion_limits_test.cpp]
---
# Template recursion overflows a thread stack of 128 KiB or less

**Problem.** Found by the 0618 phase 2 check. `src/recursion_guard.cpp` keeps `StackReserve`, 128 KiB, free
below every check. A thread whose whole stack is no larger gets no check, so a template crashes the
process, `UntrustedSettings()` included:

```
{% macro f(n) %}{% if n %}{{ f(n-1) }}{% endif %}{% endmacro %}{{ f(100000) }}
```

on a pthread with a 128 KiB stack segfaults through the C++ and the C API; with 256 KiB it fails with
`RecursionLimitExceeded`. 128 KiB is musl's default for threads, and hosts of the C API bring threads of
their own.

**Proposal.** Never leave a known stack unchecked: fail at once with `RecursionLimitExceeded` when the stack
cannot hold the reserve, or scale the reserve down to a part of a small stack if measurements show the work
between two checks fits. Document the smallest supported stack (docs/api-2.0.md 3.10); the C header says
256 KiB.

**Done when.** The template above returns an error on threads of 64, 128 and 256 KiB in a test, and
`bench/count.py` shows no change on the render rows.
