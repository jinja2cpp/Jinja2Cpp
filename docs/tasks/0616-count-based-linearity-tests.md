---
status: open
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
