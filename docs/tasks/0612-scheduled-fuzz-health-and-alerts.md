---
status: in-progress
priority: high
area: robustness
depends: [0624]
touches: [.github/workflows/fuzz.yml#fuzz, .github/workflows/scheduled-health.yml, docs/steward-checklist.md, fuzz/regressions/]
---
# Triage the nightly fuzz findings and alert on red scheduled runs

**Problem.** Nobody reads the scheduled workflows, so 18 red nights of the differential check
(0624) went unnoticed. The audit of 2026-11-28 also found:
- libFuzzer targets failing their Fuzz step on master's nightly runs: `host` (2026-11-19),
  `untrusted` (2026-11-13 and 2026-11-24) and `alloc_failure` (2026-11-27). The logs of the
  last three show LeakSanitizer reports; the 2026-11-13 log was not read. No task covers
  them, and their artifacts expire
  (90 days, or sooner under the repository's retention setting).
- The "Minimize corpus" step hit the 90-minute job cap on at least five nights. Those
  corpora were never saved, so later runs start from older ones.

A gate that nobody reads gives no protection. G8 also asks for "no new crash, leak or silent
wrong value" on the candidate.

**Proposal.**
1. Download the failing inputs from those runs, reproduce each one under ASan/LSan, and add
   a regression input to `fuzz/regressions/` for every real leak. Fix each leak here, or file
   it as its own task when the fix touches files another open task owns.
2. Give minimization its own time budget (`-max_total_time`, or a cap on corpus size), so the
   save step always runs.
3. Add a `scheduled-health.yml` workflow (daily, after the nightlies). It lists the
   scheduled runs on master and opens or updates one issue per red workflow, labelled
   `nightly-red`, then closes the issue when the workflow is green again.
4. Add a line to `docs/steward-checklist.md`: the steward reads open `nightly-red` issues
   at every wake.

**Done when.** Every failing input from 2026-11-11 to 2026-11-28 is reproduced and then
either fixed with a regression input or filed. Three consecutive nights of `fuzz.yml` are
green, with the corpus saved. A deliberately red dispatch opens a `nightly-red` issue, and
a green rerun closes it.
