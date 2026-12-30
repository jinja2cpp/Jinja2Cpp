---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1214
priority: medium
area: perf
depends: [0699]
touches: [CMakeLists.txt, BUILD.bazel, src/render_context.h, src/params_table.h, src/value_visitors.h, src/internal_value.cpp]
---
# Render speed rests on GCC's per-file inline budget

**Problem.** Found by 0699. `visitors::BinaryMathOperation::ThrowUnsupported<L, R>` builds its
TypeError message inline and is instantiated for 2683 (left, right) pairs: 2.2 MB of `.text`
before `--gc-sections`, 391 copies (335 KB) after it in the static hello world of
`bench/footprint`. Moving the message out of line (the template only gathers the two type names
and three flags, then calls one non-template `[[noreturn]]` function) took that program from
6226 to 5294 KiB with GCC 13, and changed no behaviour, but cost +4 to +8% instructions on most
Render cases of `bench/count.py` (Load unchanged). The cause: GCC's `inline-unit-growth` limit
is a share of each translation unit's size, so a smaller `statements.cpp` or
`expression_evaluator.cpp` gets a smaller inline budget, and 99 hot helpers that master inlines
become calls: `RenderContext::UnbindSlots`, `BindSlot`, `EnterScope`, `ExitScope`,
`PushFrameView`, `HidesParentScopes`, `ParamsTable::Find`, `ValuesListAdapter::HostCurrentItem`,
`ListRef::RebindEnumerator`, `UnitCall::UnitCall`, `MacroStatement::CallableBody::operator()`,
the `IsFoldable` family and others (list them with `nm -C` on the two `jinja2cpp_bench` binaries
and `comm -13`). `--param=inline-unit-growth=200` wins the instructions back (every case within
+0.7%, many faster) but grows the program to 6310 KiB; `=80` stays at +4.8% on substitute.
Clang and MSVC have no such budget.

So today the render path is fast partly because dead error code inflates the budget: any change
that shrinks those units can regress it, and the 335 KB stay in every program.

**Proposal.** Mark the hot helpers that the render path needs inlined with
`JINJA2CPP_ALWAYS_INLINE` / `JINJA2CPP_HOT_INLINE` (only those `bench/count.py` shows; check the
callgrind diff per Render case), then land the out-of-line `ThrowUnsupported` message
(commit 2c44e0a, reachable from 0699's merged PR; its `ApplyStringConverter` part landed). Measure
size with `bench/footprint/run.py --only static` and instructions with `scripts/preflight.sh
--perf`.

**Done when.** The `ThrowUnsupported` message is out of line, the static hello world is at least
300 KiB smaller than 0699 left it, and no Render or Load case of the instruction gate is more
than +0.5% slower with GCC.

**Outcome.** The message is out of line, and the static hello world went from 6034 KiB (master ce18fdb)
to 5614 KiB, 333 KiB under what 0699 left (3855 to 3555 KiB at MinSizeRel). No case of `bench/count.py` is more than +0.4% slower with
GCC 13, and `cycler_methods`, `Module/keep`, `int_arith` and the filter cases are 1 to 1.5% faster.

Marking the helpers did not work as proposed: a forced inline spends the same budget, so 15 marks on the
helpers callgrind showed as new calls moved others out of line and made the loops worse (+10% on
`mitsuhiko_table`). What works is to give the budget itself where the time goes: `CMakeLists.txt` sets
`--param=inline-unit-growth` for eight files, each to the smallest value that keeps the gate. Measured on
the way (hello world, rows of 98 over +0.5%):

| Variant | KiB | Rows over +0.5% | Worst row |
|---|---:|---:|---|
| master ce18fdb | 6034 | | |
| message out of line, nothing else | 5114 | 76 | +9.0% |
| plus 100 for `statements` and `expression_evaluator` | 5406 | 46 | +6.0% |
| plus 100 for `internal_value` | 5554 | 21 | +3.9% |
| plus 100 for `filters`, `serialize_filters`, `testers`, `function_base` | 5686 | 6 | +0.9% |
| as landed: each file's value trimmed, `ParamsTable::Find` marked, the rare members of `RenderContext` destroyed out of line | 5614 | 0 | +0.4% |

A larger budget is not always faster: at 100, `statements.cpp` inlines rare code into the loop and costs
it 0.7%; at 80 it does not. `expression_evaluator.cpp` is the same at 100 and 200, so nothing there
hangs on the budget any more. When a later change moves many Render rows at once with no new work in the
callgrind diff, look at these values first.
