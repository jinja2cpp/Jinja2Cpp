---
status: done
priority: medium
area: robustness
touches: [.github/workflows/fuzz.yml, fuzz/merge_corpus.py, fuzz/README.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1087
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

**Done.** `fuzz/merge_corpus.py` runs the merge with `-merge_control_file` kept in its own cache entry
(`fuzz-merge-TARGET-*`, path `corpus-merge/`; the corpus entry keeps its path set, which the differential job restores
by). A merge that passes its 45 minute budget (was 20) is killed as a process group and continues from the first
unprocessed input the next night; inputs the fuzzer added meanwhile are copied back unminimized and merged next. The
control file is dropped when the binary's SHA-256 changed (edge numbering differs between builds) or an input it lists
is gone. The step summary says "corpus minimized: N inputs from M" or "corpus not minimized yet: D of M processed".
Measured locally with a slow libFuzzer target (kill at 2 s: 20 of 43 processed; rerun resumes and finishes). The job
cap rose from 120 to 150 minutes for the longer merge. Remaining: the nightly evidence (three runs printing "corpus
minimized" and the corpora shrinking) is read from the scheduled runs after merge.

**Known limit.** The control file's coverage features belong to one binary, so a night that changes the engine restarts an
unfinished merge. While the corpus is large and the engine changes most nights (perf batches), the 45 minute budget may
never complete. The first merge of a large corpus is therefore best run once by hand: `workflow_dispatch` of fuzz.yml on
master with `seconds=60` and `merge_minutes=120` (job cap 150). After one finished merge the corpus is a fraction of its
size and a night's growth merges within the budget. If scheduled runs still print "binary changed, merge restarted" more
than twice running, file a task to key the state on something steadier.
