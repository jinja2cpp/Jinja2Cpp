---
status: in-progress
priority: high
area: robustness
depends: [0095, 0744]
touches: [.github/workflows/fuzz.yml, fuzz/README.md]
shares: [docs/release-2.0.md, fuzz/regressions/]
---
# Fuzz for hours before the release, not after it

**Problem.** The site says that Jinja2Cpp has no crash, hang or memory blow-up on its robustness inputs, but those are
inputs we already know. A few minutes of the targets added in 0744 found wrong output and a leak that years of tests had
missed. The nightly run gives each target one hour with two processes, stops the limits-on targets at the first
finding, and the long run of release gate G8 was to start only on the candidate, when each finding costs the most.

**Plan.**
- `fuzz.yml` takes a long run by hand: `seconds`, `targets`, `parallel` (how many targets run at a time, so that pull
  requests keep their runners) and `keep_going` (fuzz on after a finding, with four processes).
- Run it on master now: all 13 targets, 4.5 hours each, four at a time. Fix or file each distinct finding, with its input in
  `fuzz/regressions/`, and repeat until a run finds nothing new.
- Run four template targets with bytes-only mutation for the same time, to see what the structure-aware mutator (0095)
  is worth over hours.
- Compare more generated templates with Python Jinja2 than the nightly 5,000.
- Repeat the run on the release candidate (G8).

**Acceptance.**
- One long run of all 13 targets on master with no new crash, leak, hang or out-of-memory input.
- The findings, and the comparison of the two mutators, are written down here.
- G8 in `docs/release-2.0.md` says how long the run on the candidate is.
