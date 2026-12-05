---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1066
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

**Result (batch 19 A).** Not a leak. The sequential run of the loader target over the 17,867 seeds `make_corpus.py
--prefix loader --generated 500` makes (clang-18 RelWithDebInfo ASan fuzz build, an in-process driver printing
`__sanitizer_get_current_allocated_bytes` after each input) keeps 2 MB allocated after every input, while its peak
resident size climbs to 1140 MB: single inputs spike, and ASan keeps what they freed (its 256 MB quarantine and
per-size free lists), so the next spike lands on top. libFuzzer's RSS check reads the peak (`ru_maxrss`) once a
second, so it blames whatever input runs after a short spike: the same innocent seed both nights, 3f5ea1a8.
- The worst seed alone, `'a'|map(*(['map'] * 5000 + ['upper']))`, peaked at 856 MB: each `map('map', ...)` level keeps
  a copy of the arguments left, so nested maps hold memory quadratic in them, none of it counted against
  `maxRenderMemory`. `Map::Filter` now counts the arguments it passes on (two InternalValues each) while the filter it
  makes lives (`ScopedRenderMemory`), and `FillExtraArgs` reserves their vector. Under `UntrustedLimits()` the seed now
  fails with maxRenderMemory; a variant with 20,000 arguments stays at 480 MB in the fuzz build (it grew without bound).
  Rows `MemoryNestedMapArguments`, `MemoryNestedMapArgumentsGivenBack` (test/limits_test.cpp).
- The other spikes are renders that fill the 256 MiB budget (`ns.l.append(range(65536)|list)`, `l.extend(l)`): about
  600 MB each under ASan. `FuzzLimits()` now sets `maxRenderMemory` to 64 MiB, which tests the same checks: the
  sequential peak over the seeds went from 1226 MB to 889 MB, the worst single seed from 856 MB to 395 MB.
- A 25-minute local run with the nightly's flags (`-fork=2 -rss_limit_mb=2560 -timeout=25`, `detect_leaks=1`, the
  generated seeds) finished with no finding. The saved CI corpus could not be fetched (Actions caches are out of the
  agent's reach), so the nightly decides: 0612 counts its three green nights from the merge.
