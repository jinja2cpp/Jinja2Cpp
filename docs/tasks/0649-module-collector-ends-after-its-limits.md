---
status: open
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
