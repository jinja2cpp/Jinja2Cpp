---
status: done
priority: low
area: perf
depends: []
touches: [bench/README.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1156
---
# Refresh the engine tables in bench/README.md

**Problem.** Found by the batch 23 P1 engine comparison
(`/mnt/project-files/perf-track/2026-12-22-engines.md`). The two tables in `bench/README.md`,
"Where the engines stand" (master 698f881: inja 0.26x on `Load/plain_text`, minja column) and
"Where the Rust engines stand", date from October. Since then `Render/substitute` against Tera
went from 0.72x to 1.18x and `Load/plain_text` against inja from 0.26x to 0.95x, so the README
tells an embedder weighing the engines the wrong story, and the claim "inja parses small
templates two to four times faster" no longer holds.

**Proposal.** Replace both tables with the 2026-12-22 medians (same selection of rows), update the
prose below them (inja and minja render counts, where another engine is still level), and give the
master commit and the noise caveat as now. Docs only; no engine change.

**Done when.** Both tables name master 8ebe1ea or later, every ratio matches a `run.py` run with
`--engines` on the cited commit, and the prose says no row is clearly lost to another engine.

**Landed.** Both tables now carry the 2026-12-22 medians (master 8ebe1ea) from `perf-track/2026-12-22-engines.md`, the same rows, and the prose says no row is clearly lost to another engine (Load/plain_text against inja is level, 0.95x with a CV of 12%).
