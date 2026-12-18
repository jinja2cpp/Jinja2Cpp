---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1071
priority: medium
area: robustness
depends: []
touches: [src/template_impl.h#RenderCore, src/cycle_collector.h#CycleCollector, src/cycle_collector.cpp#Finish]
---
# What a nested render's collector frees at its end credits the outer render's memory budget

**Problem.** Found by the verifier of 0637-0640 (batch 19 A); the same on master 9abdc02. In `RenderCore` the
render's `CycleCollector` is made before its `RenderLimitsScope`, so it is destroyed after the limits went back to the
outer render's. What the collector still holds then (KeepUntilEnd copies, candidates freed by the walk, huge host
ints) is released with `ReleaseRenderMemory` against the outer render's budget, which never paid for it. A host
callable that renders an inner template with an include of 300 blocks, called 80 times by an outer template with a
2 MiB budget, lets the outer render pass its budget (verifier's probe: the outer render makes a second 1.5 MB string
after holding one). 0639's memo of `self` copies is freed under `UncountedMemoryScope` in `Finish`, so it credits
nothing; the rest still credits the outer budget.

**Proposal.** Release what the collector holds, or run `Finish`, while the render's own limits are in place: a scope
made after `limitsScope` that finishes the collector, or credit only the budget that was charged (the charge's owner,
as `ChargeRenderMemoryOf` does for kept trees, 0521).

**Done when.** A test with a nested render inside a budgeted outer one shows the outer budget unchanged by the nested
render's end, and the LimitsEnvTest nested-render rows still pass.

**Resolution.** `RenderCore` makes its `CycleCollector` after its `RenderLimitsScope` (and the poll scope), so the
collector finishes, and its notes go, while the render's own limits are in place: what it frees credits the nested
render's own budget (or none, for a nested render without one), never the outer render's. The limits a render
installed then name its collector (`RenderLimits::collector`, set whenever its `RenderLimitsScope` installed
limits, `RenderLimitsScope::Installed`, also the defaults of a render without limits inside one with them). Test:
`LimitsCachesTest.NestedRenderEndCreditsNoOuterBudget` and `ChargeToOuterCollectorFromUnlimitedNestedRender` (an inner template including 300 macros and blocks, with and
without a budget of its own: on master the outer budget came back to full). The module paths in
`template_module.cpp` keep their collector before their limits; the verifier measured at most ~1 KiB credited per call
loop there, the same on master, filed as 0649.
