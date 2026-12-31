---
status: open
priority: medium
area: robustness
depends: [0752]
touches: [.github/workflows/fuzz.yml, fuzz/CMakeLists.txt, fuzz/README.md]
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
