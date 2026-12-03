---
status: open
priority: medium
area: robustness
touches: [fuzz/fuzz_targets.cpp, src/statements.cpp#LoopFrame]
---
# The loader fuzz target's memory grows until libFuzzer reports out-of-memory

**Problem.** The nightly `fuzz loader` job of 2026-12-01 (run 46724150229, master 1095a70)
failed with one out-of-memory input under `-rss_limit_mb=2560` after 3610 s. Its resident size
grew steadily over the run: 498 MB at 8192 executions, then 1223 MB at 16384. The input it
blamed runs in 4 s and stays under the limit on its own (clang-18 RelWithDebInfo fuzz build),
so the input is not the cause. Memory builds up across executions: a leak the binary cannot
report, since the nightly build has no LeakSanitizer, or a cache that keeps growing. The blamed
input closes cycles through loop frames (`for item in users recursive`, `loop.changed`,
`do l.append(x)` inside `for item in l`, macros, `extends` and `include`), so 0633
(host-held loop cycle leaks) is the first suspect.

**Done when.** The growth is measured: rss per thousand executions on the saved loader
corpus, with and without LeakSanitizer (`-detect_leaks=1` on an ASan build). Its source is
fixed, or filed against 0633. The loader nightly then runs its full budget under the limit.
