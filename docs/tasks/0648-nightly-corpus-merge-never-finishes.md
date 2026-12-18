---
status: open
priority: medium
area: robustness
touches: [.github/workflows/fuzz.yml]
---
# The nightly corpus merge never finishes in its 20 minutes, so the fuzz corpora only grow

**Problem.** Found while triaging 0647. In the scheduled `fuzz loader` job of 2026-12-17 (run 50010034739) the
"Minimize corpus" step was killed at its 20-minute `timeout` after processing about 16k of 31041 files (the merge runs
at 25-80 executions a second under ASan), so the unminimized corpus was saved again. Each night adds inputs and none
are removed: the loader corpus went from 27562 seeds to 31041 files in one night, the render corpus the differential
check reads from 18965 inputs (12-10) to 20828 (12-17). A larger corpus makes the next merge slower still, raises
the resident size of each fork child as it loads more inputs, and lengthens the differential check (0647 caches
Python's side only).

**Proposal.** Make the merge resumable across nights with `-merge_control_file=` kept in the corpus cache (libFuzzer
continues where the last run stopped), or merge in slices that each fit the budget, or run the merge with
`-fork`/several jobs. Report the step's processed/total count in the summary so that a stalled minimization is seen.

**Done when.** Three scheduled runs in a row print "corpus minimized" for every target, and the loader and render
corpora shrink or stay flat over a week.
