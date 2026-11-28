---
status: open
priority: high
area: robustness
touches: [fuzz/differential.py, fuzz/replay_main.cpp, fuzz/make_corpus.py, .github/workflows/fuzz.yml, timeout-ebcfce85e15736a561ef7fe8e6ab8b181e1abada]
---
# Make the nightly differential check survive memory-hungry seeds

**Problem.** The nightly "differential check against Python Jinja2" job in
`.github/workflows/fuzz.yml` has been red or cancelled on every scheduled run since
2026-11-11 (18 nights by 2026-11-28; last green 2026-11-10). Release gate G8
(`docs/release-2.0.md`) needs that workflow to pass on the candidate, so the gate can't be
met. Meanwhile the check that compares fuzz-found templates with Python has been blind.

The failing runs die 11-12 minutes into the Compare step with "The runner has received a
shutdown signal" (exit 143), so the hosted runner itself is lost. Four runs (11-19, 11-24,
11-26, 11-27) instead hit the 60-minute job cap with Compare unfinished. Measured on
7171afd (audit 2026-11-28):
- `fuzz/make_corpus.py` seeds the corpus with unit-test literals, and `--known seeds-parity`
  excludes only the parity seeds. 11 of the 4346 other seeds drive Python Jinja2 to about
  2 GB or more within its 5-second `signal.alarm`, for example the 40-step `ns.s ~ ns.s`
  doubling in `test/recursion_limits_test.cpp`. Neither side runs under a memory cap.
- One C++ replay batch of 200 inputs (`fuzz/differential.py`, `subprocess.run(...,
  timeout=600)`) times out, which drops all 200 inputs (`cpp_missing=200`). This was
  already happening on the last green night. The likely culprit is the exponential-macro
  `f(40)` seed.
- The repository root also holds a stray tracked file,
  `timeout-ebcfce85e15736a561ef7fe8e6ab8b181e1abada`, a crash artifact committed by the
  train for #946.

**Proposal.**
1. Render each Python input in a worker process under `RLIMIT_AS` (about 1 GB), with a
   parent-side SIGKILL after the deadline. Report a killed worker as a `resource` outcome,
   not as a divergence.
2. Run the replay under the same memory cap, flush one JSON line per input, and on a timeout
   restart after the last reported input, so a hang costs one input and not 200.
3. The report counts `resource` per side. The job fails when `cpp_missing > 0` or when a
   case that was rendered before now fails with `resource`.
4. Delete the stray `timeout-*` file.

**Done when.** A `workflow_dispatch` run of `fuzz.yml` on the branch finishes the
differential job green within its cap. Its summary shows `cpp_missing=0` and a separate
`resource` count, and the 11 heavy seeds appear there instead of killing the runner.

**Next.** 0612 adds an alert so a red scheduled run is not missed again.
