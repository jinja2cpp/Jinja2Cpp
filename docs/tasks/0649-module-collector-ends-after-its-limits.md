---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1079
priority: low
area: robustness
depends: []
touches: [src/template_module.cpp#Run, src/template_module.cpp#MakeModule, src/template_module.cpp#TemplateModuleState]
---
# A template module's call collector ends after its limits, crediting the budget in place then

**Problem.** Found by the verifier of 0646 (batch 20 B); the same on master 462abaf. 0646 made `RenderCore` end its
`CycleCollector` while the render's own limits are in place. The module paths in `template_module.cpp` still declare
`ModuleCallCollector cycles` before their `RenderLimitsScope` (`Run`, `MakeModule`), so `~ModuleCallCollector`
(`FreezeCallScoped`, `DropUnheld(true)`, the collector's `Finish`) runs after the limits went back to those of the
render that called; `TemplateModuleState::~TemplateModuleState` makes its own collector, which may finish inside
another render's limits. Measured in a budgeted outer render calling a module's macro from a host callable: at most
about 1 KiB credited once per call loop (256 to 1072 bytes); net 0 over 300 garbage-producing calls and 192 bytes over
100 calls with big arguments. Bounded and small, so no bypass is known, but it is the bug class of 0646.

**Proposal.** Make the module call's collector after its limits scope (as 0646 did in `RenderCore`, naming it in
`RenderLimits::collector` when the scope installed limits), or credit only the charge's owner; find where the residual
credit comes from.

**Done when.** A test with a module macro called many times from a host callable inside a budgeted render shows the
outer budget unchanged by each call's end, and the LimitsEnvTest module rows still pass.

**Resolution.** `Run` and `MakeModule` make their `ModuleCallCollector` after the limits scope and name it in
`RenderLimits::collector` when the scope installed limits (`Installed()`, not `scoped`: the 0646 trap), as `RenderCore`
does. `~TemplateModuleState` installs no poll and default limits of its own before its collector, so a module that a
host callable lets go of inside a budgeted render gives that render nothing back. The residual credit was the module's
end: dropping a module there credited the outer render up to its whole budget (2094976 to 2097152 bytes of 2 MiB).
`LimitsCachesTest.ModuleCallEndCreditsNoOuterBudget` checks 400 calls (of a module made outside the render and one made
in it), a MakeModule in the callable and the module's drop; on master only the drop fails. The call-path reorder is not
measurable from the outer budget in this test (each call already left it unchanged on master), and the naming is pinned
by `TemplateModuleTest.HugeHostItemConvertsOncePerCall`.
