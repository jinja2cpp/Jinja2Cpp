---
status: open
priority: medium
area: robustness
depends: [0752]
touches: [src/internal_value.cpp, src/cycle_collector.cpp]
pr:
---
# A host that keeps every value a render gave it pays for each release with a walk of all items

**Problem.** A host function may keep its arguments (a log, a collector). Each is a `HostCopy` that shares the items of the
template's list or dict, and after the render each walks all of them when it goes, to free a container that holds itself
(0424). So a template that passes one growing list to such a function makes the release quadratic, after the render and
outside its limits:

```
{% set l = [] %}{% for i in range(1000000) %}{% set _ = l.append([i]) %}{% set _ = keep(l) %}{% endfor %}
```

With `maxRenderTime` of 1 s the render ends in time, and letting go of what the function kept takes more than 24 s. The
same holds for a namespace, a list inside a new list, and the values of a module. 0752 fixed the values a host lets go of during the
render or the module's life; here they go one by one later.

**Plan.** Only the last copy has to walk: while another `HostCopy` of the same items lives, nothing can be freed.
The items' own reference count does not tell, as a container that holds itself counts too, so the copies of one storage need a count of
their own. They may go on different threads.

**Acceptance.** Releasing n kept copies of one container takes steps that grow as n (`CycleWalkSteps`), and
`KeptSelfHoldingExportGoesWithTheHostsValue` and the tests of 0424 still pass under LSan.
