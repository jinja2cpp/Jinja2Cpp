---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1243
priority: medium
area: robustness
depends: [0752]
touches: [.github/workflows/fuzz.yml, fuzz/CMakeLists.txt, fuzz/README.md, fuzz/centipede.sh, sbom/components.json]
---
# Try Centipede, FuzzTest's engine, on the targets we have

**Problem.** The authors of libFuzzer stopped active work on it (it gets important bug fixes only) and moved to Centipede, which is now part
of [FuzzTest](https://github.com/google/fuzztest). Two engines with different feedback find different bugs, and ours is one engine only.

**What fits (read at FuzzTest `fbeeaca`, 2026-12-30).**
- Centipede runs an ordinary `LLVMFuzzerTestOneInput`, and its runner calls `LLVMFuzzerCustomMutator` and
  `LLVMFuzzerCustomCrossOver`, so our targets and the mutator of 0095 need no new code. It also uses data flow between
  globals and loads as feedback, which libFuzzer does not by default, groups crashes by signature and runs the target in
  its own process.
- It wants a build without sanitizers for the feedback and a second one with them to look for bugs, and it is built with
  Bazel. Its README still calls it work in progress and says that small, fast targets may do better with libFuzzer.

**What does not.** Moving the targets to FuzzTest's `FUZZ_TEST` macro: it needs Clang on Linux (GCC is not supported yet) and
brings Abseil, RE2 and the ANTLR runtime, while our replay runs in every CI build, MSVC included. Its typed input domains
would suit new property tests of the C++ API; `PromptEscapeProperty` does that by hand today. Its grammar support
is for grammars written for ANTLR; `template_mutator.cpp` and `generate_templates.py` cover that here.

**Plan.** Run Centipede on `untrusted`, `host`, `embed` and `render` from the same corpus and for the same time as the two libFuzzer
runs of 0752, then replay all three corpora through one coverage build.

**Acceptance.** The bugs and the lines each engine reached alone are written down here, and either a nightly or weekly job runs
Centipede, or this task says why not.

**State.** `fuzz/centipede.sh` builds the engine and runs it, alone or beside libFuzzer; the `engine` input of `fuzz.yml` selects it. The
first runs, on one machine with two processes per engine and the same seeds, edges counted by the same libFuzzer build:

| target | minutes | seeds | with Centipede's inputs | with libFuzzer's |
|---|---|---|---|---|
| embed | 4 | 54,650 | 63,046 | 61,004 |
| untrusted | 4 | 72,425 | 74,481 | 73,456 |

Centipede alone found one bug in them: the name of a missing attribute was copied into the undefined value of every item and
counted against no limit, so a 65-byte template took 3 GB under a 64 MB `maxRenderMemory` (fixed in the same PR).

The first hour in CI on `embed` gave three inputs, one from Centipede and two from libFuzzer, and all three were the target's own
checks being too strict: a module's exports or a suspended render met the recursion limit where the plain render had not,
and the text of a template quoted in an error read as a failed contract. The checks are corrected.

One hour in CI on `untrusted`, two processes per engine, from 72,346 edges: 78,795 with Centipede's inputs (+6,449), 76,253 with
libFuzzer's (+3,907), 79,727 with both. Neither found a bug.

4.5 minutes on one machine on `host`, from 76,229 edges: 78,507 with Centipede's inputs (+2,278), 76,812 with libFuzzer's (+583). `render`
gave no answer: it has no limits, so both engines spent the time on heavy seeds, and Centipede had not finished loading them.

**Decision.** Centipede takes the long runs of the targets that run under limits. The targets without limits (`parse`, `render`,
`render_wide`, `metadata`, `prompt_escape`) stay with libFuzzer until a run there says otherwise, and so do the nightly
run and the replay of pull requests.
