---
status: in-progress
priority: high
area: robustness
depends: [0095, 0744]
touches: [.github/workflows/fuzz.yml, fuzz/README.md]
shares: [docs/release-2.0.md, fuzz/regressions/, src/decimal_number.cpp, src/python_format.cpp, src/value_methods.cpp, test/parity/cases/]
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

**Second run (from 2027-01-01, Centipede, two targets at a time, 4.5 hours each, four processes).**

| target | million inputs | result |
|---|---|---|
| `untrusted` | 20.8 | nothing |
| `host` | 15.7 | nothing |
| `loader` | 10.0 | nothing; six batches ended by Centipede's own time limit, see below |
| `c_api` | 10.9 | nothing |
| `embed` | 8.4 | one bug, below |
| `alloc_failure` | 9.1 | nothing |
| `data` | 14.3 | nothing |
| `tools` | 51.2 | nothing |

The `loader` job was green although its log had six failures. Centipede gives a batch of 1000 inputs about 19 minutes and then ends
it, and keeps none of its inputs. Each input of that target may load twice and render twice, 2 seconds each, so a few hundred
slow mutants of one slow template are enough. The 43,000 inputs the run added were replayed: each stops at its limits. But
`centipede.sh` counted only the inputs Centipede keeps as a file, so it would also have missed a crash that needs the inputs
before it, which Centipede keeps as a directory. Now a batch has the time its inputs may take, a kept batch is a finding, and a
failure that left no input fails the job. The logs of `untrusted`, `host` and `c_api` have no such failure.

`embed` found a template of 322 bytes that took 3.2 GB under a 64 MB `maxRenderMemory` and over 25 s under a `maxRenderTime` of 0.5 s. A
module notes each container that the host let go of, and walks it when the module goes or is called again. A call that hands the
host one growing list in a loop (to any host function, or to a sandbox policy that is asked about `l.append`) noted it at
every turn, and each note was a walk of all its items, after the render and past its limits: 10,000 turns took 5.2 s and 1 GB
in `MakeModule` against 0.05 s for the render. Now the items are walked once, in 0.06 s and 21 MB. The related case of a host
that keeps every value is task 0767, and two older leaks that the review of the fix found are 0768.

**Third run (from 2027-01-01, libFuzzer, two targets at a time, 4.5 hours each, four processes).** The targets without limits, on
master with the fix above.

| target | million inputs | result |
|---|---|---|
| `parse` | 21.8 | nothing |
| `metadata` | 30.6 | nothing |
| `render` | 3.3 | no crash; 325 slow or large inputs kept, see below |
| `render_wide` | 2.9 | no crash; 284 slow or large inputs kept, see below |
| `prompt_escape` | | running |

`render` and `render_wide` have no limits, so a template like `{% for i in range(10**9) %}` is a legal timeout there. All 609 inputs they
kept as slow, timed out or out of memory were rendered again in a build without sanitizers under a `maxRenderTime` of 0.5 s and a
`maxRenderMemory` of 64 MB: each stops within 0.7 s and 137 MB for the whole process.

`render_wide` fuzzed for its whole time, but one of its processes then never ended, and the job ran into its 6-hour cap. The process had
started a symbolizer, so most likely it locked up while it reported a timeout. No kept input hangs. The job now stops the
fuzzer 10 minutes after its time and keeps the last logs of the processes.

Comparing those inputs with Python showed that `'%.*f' % (2**40, 1.0)` rendered where Python raises. Three causes, all fixed
with parity cases:
- A precision past a C `int` (for a float, past 2**31 - 1025), or a literal width past `Py_ssize_t`, was no error.
- A legal precision past 2**20 was cut to 2**20, so `'%.2000000d' % 1` came out with half of its digits.
- fmt (12.2.1) leaves out a zero of an `f` or `#g` conversion past 767 significant digits, so `'%.800f' % 1.0` and
  `'{:.800f}'.format(1.0)` were one character short.
