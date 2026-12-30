---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1222
priority: medium
area: perf
depends: [0265]
touches: [src/statements.cpp, src/node_arena.h, src/node_arena.cpp, src/expression_evaluator.cpp, src/expression_evaluator.h, src/internal_value.cpp, src/internal_value.h, src/value_visitors.h, src/recursion_guard.cpp]
---
# Hot frames that gain a stack canary under -fstack-protector-strong

**Problem.** 0265 turned `-fstack-protector-strong` on by default (perf track's hardening
exception). Against a build with no hardening it costs +3.03% on Load and +4.64% on Render
(`bench/count.py`, g++-13 -O3, geomean), worst `Render/expressions` +8.94%
(docs/tasks/0265, per-row data in the project files under 0265/). The flag puts a canary in each
function with a local array, a local whose address is taken, or an aggregate on the stack, which
the evaluator's hot visitors are likely to have.

**Proposal.** Find which hot frames gained the canary: callgrind of `Render/expressions` with and
without the flag, then `objdump -d` of those functions looking for `__stack_chk_fail`. Remove what
triggers it without dropping the flag: a local buffer moved to a member or a caller, an address-taken
local passed by value or returned instead, a large local split out of the hot path into a cold
function.

**Done when** `Render/expressions` and the Render geomean recover most of the +4.6% with the flag on
(target: the canary's share under +1%), measured with `bench/count.py`, and the flag stays on.

**Outcome.** Measured on 56b17a8 (after 0709) against the same tree with `-fno-stack-protector`: the canary cost +4.52% on Render
and +2.81% on Load (geomean), `Render/expressions` +8.80%. With the flag on, this change takes Render to 0.21% *below* the build
without canaries (4.5% faster than 56b17a8; `expressions` -17.3%, `int_arith` -14.2%, the chat templates -4 to -8%) and Load to
+2.06% (0.7% faster than 56b17a8). The worst case of `bench/count.py` is `Load/int_arith` +0.28%.

The proposal's list of causes missed the main one. GCC's `-fstack-protector-strong` also puts a canary in every function that *calls*
a function returning a class by value, even when it only passes the caller's return slot on (`stack_protect_return_slot_p`). Almost
every evaluator frame returns an `InternalValue`, so each level between an expression and its operator paid about six instructions.
Splitting a frame therefore does not help. What does:

- One frame instead of a chain: `BinaryExpression::Evaluate` now holds `EvaluateWithLeft` and the integer path of `Apply`, and
  `SubscriptExpression::Evaluate` holds the read of `x.name` from a map.
- Rare paths that fill an `InternalValue& result` instead of returning one (`ConvertItem`, `LendMapItem`, `LendNested`), so that the
  reads of a host list's or map's usual items call nothing that returns a value.
- One returned object per function: two locals returned from different branches are not constructed in the caller's storage, which
  cost a move besides the canary.
- `{{ name }}` and `{{ constant }}` have a `Render` of their own, which needs no value on the stack.

One frame instead of a chain is a larger frame: a run such as `a + b + c + ...` recurses once per operator, and the longest one that
fits a small thread stack fell by a third. From the third operator on such a run is an `OperatorChainExpression`, whose frame holds
the left operand only, so the depths are those of 56b17a8 again (711 operators on 160 KiB, 9,415 on 1 MiB). A test on the way into
`Evaluate` would not do: GCC never makes a tail call of a function that returns a class in memory.

Left as it is: a run of operators that a sandbox policy intercepts is 5.5% shorter on the same stack (`InterceptedExpression`'s frame grew
by 16 bytes), and a recursion through one operator per level goes up to 16% less deep in a build without optimisation.

To find the frames again: callgrind with `--dump-instr=yes`, then add up per function the instructions that `objdump -d` shows
reading `%fs:0x28`.
