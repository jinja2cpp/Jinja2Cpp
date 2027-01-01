---
status: open
priority: low
area: robustness
depends: [0480]
touches: [src/template_module.cpp, src/internal_value.cpp, src/cycle_collector.cpp]
pr:
---
# Two small leaks of a cycle that a template module handed the host

**Problem.** Found by the review of the fix in 0752, and older than it.

1. A cycler that holds the namespace it is stored in, handed to a host function that keeps it. Make the module, call `m`, let go of
   the kept value, then of the module: LSan reports 4,840 bytes.

   ```
   {% macro m() %}{% set ns = namespace() %}{% set ns.c = cycler(ns) %}{% set _ = keep(ns.c) %}{% endmacro %}
   ```
2. Kept values let go of on one thread while the module ends on another leak now and then. The values are then in neither the
   list the module closes nor a walk of their own.

**Acceptance.** Row 1 joins `KeptSelfHoldingExportGoesWithTheHostsValue` and passes under LSan in its three orders. For 2, a stress
test in the sanitizer job is clean, or this task says why the leak is accepted.
