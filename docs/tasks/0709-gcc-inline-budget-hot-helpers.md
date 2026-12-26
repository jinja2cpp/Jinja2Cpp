---
status: open
priority: medium
area: perf
depends: [0699]
touches: [src/render_context.h, src/params_table.h, src/value_visitors.h, src/internal_value.cpp]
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
(the patch is `/mnt/project-files/0699/throw-unsupported-out-of-line.patch` in the project files, also commit 2c44e0a of 0699's branch). Measure
size with `bench/footprint/run.py --only static` and instructions with `scripts/preflight.sh
--perf`.

**Done when.** The `ThrowUnsupported` message is out of line, the static hello world is at least
300 KiB smaller than 0699 left it, and no Render or Load case of the instruction gate is more
than +0.5% slower with GCC.
