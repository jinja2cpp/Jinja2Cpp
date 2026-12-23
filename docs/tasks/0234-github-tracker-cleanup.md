---
status: in-progress
priority: medium
area: release
depends: [0221]
touches: []
---
# Close GitHub issues that master already fixes, before 2.0

**Problem.** The 0221 scout (2026-10-18) read all 49 open issues and milestones 3
("Release 1.2") and 7 ("Release 1.3"). About 35 open issues are fixed on master, mostly by
parity tasks 0012-0030 and the fuzzing work (0003): for example the crash reports #264,
#268, #252, #287, #288 and the parity reports #261-#267, #273, #290. The tracker still shows
them as open bugs, and both milestones are open. Nothing in the registry or the release
gates asks for the tracker to reflect master. External PRs #284 (CMake typo, still
applicable), #199 (dead `LogicalExprTest` fixture, idea still valid, diff stale) and #197
(Conan RapidJSON target, obsolete since the Conan 2 rewrite) are untouched.

**Proposal.** Before the RC, per issue: re-run its repro on the candidate, close it with a
comment naming the task/PR and "fixed in 2.0.0"; close obsolete ones (#61 `flip`, #85,
#195, #204) as not planned with the reason. Retarget or close milestones 1.2 and 1.3. Land
#284's typo fix and a fix for #199's dead fixture (instantiate a truthiness subset or delete
the fixture) as our commits crediting the authors, and close #197 with thanks. Closing
issues and PRs is an outward action: Ruslan approves the list before anything is closed.

**Done when.** Every open issue either names an open task or is closed with a pointer to
its fix; milestones 1.2 and 1.3 are closed; #284/#199/#197 are resolved; the 0221 RC
checklist has this as a step.

**Sweep 2026-12-23 (master 38e2c57, before the G1 freeze).** 48 open issues and 8 open PRs read.
Repros re-run on master against Python Jinja2 3.1.6 where the issue has one.

*Public C++ headers:* no open issue or external PR asks for a change to `include/jinja2cpp/`.
The two that sound like API requests are already served: #255 (Environment + Loader workflow:
`TemplateEnv`, filesystem handlers, `TemplateEnv::FromString`) and #30 (line statements:
`Settings::lineStatementPrefix`; case-insensitive comparison is not Jinja2 behaviour). #257's
fmt formatter is internal (`src/error_info.cpp`) and `format` is const. The C API (0618) adds
`include/jinja2cpp/c/` and changes no C++ header.

| Issue | Verdict | Pointer |
|---|---|---|
| #119, #120, #134, #135, #172, #173, #174, #178, #193, #247, #252, #261-#268, #273, #287-#290, #111 | fixed on master, repro matches Jinja2 | parity tasks 0012-0030, 0091, 0003 fuzzing |
| #123 | fixed (parse-time constant folding; loop unrolling not planned) | 0088 and the fold tasks, e.g. 0505, 0546 |
| #160 | fixed (include depth limit) | 0097 |
| #255 | served (`TemplateEnv`, filesystem handlers, `FromString`) | 0056 |
| #203, #248, #257, #260, #282 | fixed by the dependency rework (FetchContent internal mode, external mode, installed package config finds fmt) | 0068, 0163 |
| #196, #204 | obsolete (C++17 floor, VS2019 era build) | 0070 |
| #224 | open task | 0238 |
| #32 | open task | 0619 |
| #256 | open task (module built, PyPI publication follows the tag) | 0248 |
| #194 | postponed: registries follow the tag | docs/release-2.0.md section 5 |
| #286 | fixed in this PR (README "Passing values to a template") | 0234 |
| #31 | web sample done; cppast code-generation sample not planned | |
| #61 (`flip`), #85 (`{%*` was never merged upstream), #30 item 2 | not planned: not Jinja2 behaviour | |
| #149, #195 | README rewritten; status answered by 2.0 | |
| #395, #1095 | bot-managed (benchmark drift, nightly-red), stay open | |

External PRs: #284's typo is already fixed on master (close with thanks); #199's dead
`LogicalExprTest` fixture is instantiated in this PR with a truthiness table checked against
Jinja2 3.1.6 (close crediting the author); #197 is obsolete since the Conan 2 rewrite.
Dependabot #807 (pytest in python/tests/upstream) and #1085 (transformers in
test/chat_templates) are left to the merge steward. Milestones 1.2 and 1.3 close with the
issues. Posting and closing wait for Ruslan's approval of this list.
