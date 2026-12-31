---
status: in-progress
priority: high
area: robustness
depends: [0095, 0744]
touches: [.github/workflows/fuzz.yml, fuzz/README.md]
shares: [docs/release-2.0.md, fuzz/regressions/, src/value_methods.cpp, test/parity/cases/]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1243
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

**Findings.**
- 2026-12-31, 108,000 generated templates against Python Jinja2 3.1.6: 5 differ, from two causes, both fixed with parity cases.
  `'{:c}'.format(n)` kept only the low byte of the code point in a narrow template (the low 16 or 32 bits in a wide one), so
  every character past ASCII came out wrong and a number past `0x10FFFF` was no error. `{}.pop([1], 0)` raised on the
  unhashable key, which Python does not look at when the dict is empty.

**First run (2026-12-31, libFuzzer, structure-aware).** Stopped early to give the runners back to the pull requests: `data`
1.9 h, `untrusted` 1.8 h, `embed` 1.4 h and `tools` 1.4 h, four processes each, 5.8, 2.9, 0.5 and 46.7 million inputs, no crash,
timeout or out-of-memory input. The other nine targets have not run long yet. Long runs go on two at a time when the
queue is short.
