---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1046
priority: medium
area: ci
touches: [test/template_module_test.cpp#StoresIntoModuleContainersStayLinear, test/set_index_test.cpp]
---
# Check linearity by counting work instead of timing it

**Problem.** `TemplateModuleTest.StoresIntoModuleContainersStayLinear` (0450) times n calls
against 8n and fails when the ratio looks quadratic. On shared runners a stall breaks that
ratio. It failed master's macos-26 AppleClang C++23 Release job on 2026-11-27 and 2026-11-28,
and `docs/steward-checklist.md` already lists it as a known flake. The other linearity tests
(`test/set_index_test.cpp`) also rely on timing. A flaky test on master teaches people to
ignore red runs, which is the habit 0612 exists to break.

**Proposal.** Count the work instead of timing it. Add a counter of cell walk steps (or
elements visited) that compiles only in test builds, for example behind the existing
contract-check level. Assert that n calls visit O(n) elements, with an exact bound or a
small constant factor. Keep a single timed smoke row only where no counter can reach.

**Done when.** The tests no longer read a clock, they fail on a quadratic implementation
(checked once by reverting 0450's fix locally), and they pass in the sanitizer jobs.

**Result.** Two always-on counters, never touched per element (the per-node render path gains
nothing): `CycleWalkSteps()` (src/cycle_collector.h), one relaxed `fetch_add` at the end of each walk,
sums the objects each cycle walk visited in `WalkAndClear` and `KeptObjects::WalkCopy`;
`SetIndexSteps()` (src/set_index.h, next to `SetIndexesMade()`), a per-thread plain counter (a
lookup adds to it, and an atomic shared by every rendering thread would be a contended cache line),
counts one per `SetIndex::Find` probe, the slots a rebuild or a compaction visits, the slots
`intersection_update` scans, and the erased slots `First()` skips. No clock is read any more.

- `TemplateModuleTest.StoresIntoModuleContainersStayLinear` runs 200 and 1600 calls per source and
  asserts at most 4 visited objects per call and a 1600-call count under 12 times the 200-call count
  (plus 8). With the live roots every source counts 0 and 0 (the stored-into container is a live
  root, so the walk visits nothing of it).
- `SetIndexLinearTest.*` assert the counted steps over the render: add loop at most 60000 (40003
  counted); `ChangesInALoopAreLinear` at most 240000 (120000 counted at most);
  `IntersectionUpdateWithOneItemInALoopIsLinear` at most 680000 (339993 counted at most), about 2x the
  measured counts. `maxRenderTime` (30 s) stays as a backstop only.
- Checked once that they fail on a quadratic implementation: passing `nullptr` for the live roots in
  `ModuleCallCollector cycles(...)` (src/template_module.cpp, `Run`) gave 20300 steps over 200 calls and
  1282400 over 1600 for the smallest sources (60500 and 3844000 for `cache.append(a.items)`), ratio 63,
  and the test failed on every bound; making `SetIndex::Sync` rebuild on every lookup gave about
  10^8 steps per row (against bounds of 6 * 10^4 to 7 * 10^5) and failed all three set tests. Both
  reverts were undone.
