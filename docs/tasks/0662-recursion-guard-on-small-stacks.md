---
status: done
priority: medium
area: robustness
depends: []
touches: [src/recursion_guard.cpp, test/recursion_limits_test.cpp]
shares: [src/template.cpp, src/template_parser.cpp, docs/api-2.0.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1114
---
# Template recursion overflows a thread stack of 128 KiB or less

**Problem.** Found by the 0618 phase 2 check. `src/recursion_guard.cpp` keeps `StackReserve`, 128 KiB, free
below every check. A thread whose whole stack is no larger gets no check, so a template crashes the
process, `UntrustedSettings()` included:

```
{% macro f(n) %}{% if n %}{{ f(n-1) }}{% endif %}{% endmacro %}{{ f(100000) }}
```

on a pthread with a 128 KiB stack segfaults through the C++ and the C API; with 256 KiB it fails with
`RecursionLimitExceeded`. 128 KiB is musl's default for threads, and hosts of the C API bring threads of
their own.

**Proposal.** Never leave a known stack unchecked: fail at once with `RecursionLimitExceeded` when the stack
cannot hold the reserve, or scale the reserve down to a part of a small stack if measurements show the work
between two checks fits. Document the smallest supported stack (docs/api-2.0.md 3.10); the C header says
256 KiB.

**Done when.** The template above returns an error on threads of 64, 128 and 256 KiB in a test, and
`bench/count.py` shows no change on the render rows.

**Decision (2026-12-23, as built).** Scale. A thread stack no larger than twice the reserve (256 KiB, 1 MiB under
ASan) keeps half of itself free instead of going unchecked; a stack whose half is below 32 KiB (128 KiB under ASan)
fails at its first check. So 64 KiB is the smallest thread stack that renders (256 KiB under ASan), and musl's 128 KiB
renders with a 64 KiB reserve. On Linux without glibc (musl), the main thread's bounds come from `RLIMIT_STACK`: musl reports only the
mapped part of a stack that grows to the limit, which the half rule would have capped at 64 KiB. A fiber's stack
(`RenderSuspension`) keeps the 0457 rule (no larger than the reserve:
fails at once). Measured: with `-O2 -fstack-usage` the largest frame of the library is about 10 KiB
(`SequenceAccessor::Filter`, `RandomItem`); the one outlier, a 64 Ki-character buffer in
`BasicTemplate::Load(std::istream&)` (256 KiB for `wchar_t`, every `LoadTemplate` from a file handler), now reads
4 KiB at a time. The full Debug suite on a main stack of 104 KiB (52 KiB reserve) crashed only in test code (deep
host `Value` copies, the tests' own file reads, the toy JSON parser), never in a load or a render. Found on the way:
`{% if %}` and `{% elif %}` turned a too-deep condition into `ExpectedExpression`; they now keep
`RecursionLimitExceeded`, as Python raises RecursionError. Test `RecursionLimitsTest.TinyThreadStacks` (64, 128 and
256 KiB: the recursive template, renders nested through a host callable, a plain template) and two rows of
`DeepExpressionIsParseError`. Smallest supported stack written in docs/api-2.0.md 3.10 (threads, item 9).
