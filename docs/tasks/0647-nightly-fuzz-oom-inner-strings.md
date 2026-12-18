---
status: in-progress
priority: high
area: robustness
touches: [src/out_stream.h, src/out_stream.cpp, src/template_impl.h#GetStreamOnString, test/limits_test.cpp, .github/workflows/fuzz.yml, fuzz/differential.py]
---
# Nightly fuzzing red since 2026-12-06: inner render strings pass the limits, ASan keeps freed memory, the differential check outgrows its cap

**Problem.** Every scheduled `fuzz.yml` run from 2026-12-06 to 2026-12-17 (12 nights, all on master 462abaf) failed:
`fuzz loader` and `fuzz alloc_failure` each reported one out-of-memory input under `-rss_limit_mb=2560` every night,
and `differential check against Python Jinja2` passed its 30-minute Compare cap on 12-11, 12-15 and 12-16. Replaying
the eight distinct reproducers alone showed three causes:

1. **A real limit bypass.** A string a render makes inside itself (a macro or call result, a `{% set %}` capture, a
   filter block; `RenderToString`) grew without any check until it became a value: a macro looping 700 times over
   `'x' * 100000` built a 100 MB buffer (and its doubling copies) under `maxOutputSize` 1 MiB, `maxSequenceSize`
   1 Mi characters and `maxRenderMemory` 64 MiB. Only the render's own output string was bounded (maxOutputSize).
   Reproducer `oom-56167ed3539cfe8a3d685f0d81e4cc3986d23fa5` (alloc_failure) peaked at 1477 MB alone.
2. **ASan's allocator retention, not the library.** `oom-3f5ea1a8848a9bf00bcf66dc07cfff11dae1c028` (loader, 7 of the
   12 nights) appends to `l` while looping over it and does `ns.s = ns.s ~ x` until `maxRenderTime`: 12 GB allocated,
   at most 4 MB live, as in Python. ASan's quarantine (256 MB) and then its per-size free lists, which it never
   returns to the system, left 1.6 GB resident (89 MB with no quarantine). In a fork child that runs thousands of
   inputs this ratchets: 17.5k seeds in one process reached 1814 MB, and whichever input ran next took the blame.
   The other six reproducers take 80-330 MB alone: innocent bystanders of that ratchet.
3. **The differential corpus grows nightly** (18965 inputs on 12-10, 20828 on 12-17) and Python rendered every
   input every night, 148 of them to the 20 s deadline: Python's share rose from 1045 s to 1393 s.

**Proposal / as built.**
1. `OutStream(target, OutStream::InnerString{})`, made by `GetStreamOnString` (so every `RenderToString`): after each
   append to the target the stream checks its length against `maxSequenceSize` and charges the target's capacity to
   the memory budget, giving it back when the stream goes (the string is charged again when it becomes a value).
   The render's output string and the module renders keep `maxOutputSize` only. Test
   `LimitsEnvTest.InnerStringsCountAsTheyGrow` (macro, capture, filter block, call block; narrow and wide; fails on
   master with the body's later error instead of the limit).
2. `ASAN_OPTIONS=quarantine_size_mb=64` for the fuzz jobs: 3f5ea1a8 alone 663 MB, the 17.5k seeds 890 MB.
3. `differential.py --python-cache`: Python's outcomes keyed by the input's SHA-256 and the oracle's fingerprint (this
   file, the interpreter, jinja2 and markupsafe versions), kept in the Actions cache from master runs, red ones too.
   Compare's cap goes to 45 minutes so that a run with an empty cache still fits.

**Done when.** The regression test passes, the eight reproducers stay under 700 MB each, and three scheduled fuzz
runs after the merge are green (also counts towards 0612).
