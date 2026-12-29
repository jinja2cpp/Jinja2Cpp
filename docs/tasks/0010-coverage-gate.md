---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1208
priority: medium
area: ci
touches: [.github/workflows/linux-build.yml#coverage, cmake/coverage.cmake, cmake/code_coverage.cmake, scripts/diff_coverage.py]
---
# Coverage as a gate, not a number

**Problem.** The coverage job (PR #291) reports library line coverage (about 74% in a
local Debug run) but nothing acts on it, so it can drift down unnoticed.

**Proposal.** Publish per-PR coverage of changed lines (diff coverage) and fail when new
code in `src/` is under a threshold, rather than gating on the global percentage.
Uncovered areas list feeds 0001/0003.

**Done when.** A PR that adds untested code in `src/` gets a failing or flagged check.

## Outcome

The `coverage` job runs `scripts/diff_coverage.py` on a pull request: it fails when less
than 80% of the executable lines the PR changes in `src/` ran and more than 5 of them did
not, and annotates the lines that did not run. The job now builds the C API too, and counts a
source file that no test links as not run. Over the merges before this one the changed lines
ran at 90%, and only #1146 (66%) would have failed. `include/` is not checked: the report
covers the library's objects, where a template that only users instantiate looks uncovered.
The unused `cmake/code_coverage.cmake` is deleted.
