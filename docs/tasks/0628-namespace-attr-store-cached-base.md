---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1097
priority: medium
area: perf
depends: [0117]
touches: [src/statements.cpp#AssignTo, src/node_arena.h#TargetNode, test/parity/cases/statements.py]
---
# Find a namespace attribute store's base through the lookup cache

**Problem.** `{% set ns.attr = v %}` finds `ns` with an uncached `values.FindValue(...)`
(`AssignTo`, src/statements.cpp:164 on 7171afd), while every read of `ns` goes through the
lookup cache. In `Render/hf_deepseek_v31` that is 192 `FindValueWithViews` calls at about
186 Ir each, 3.95% of the row; chat_mistral, hf_qwen3 and hf_gpt_oss pay 0.3-0.4%.
Measured by the 0117 P4 planning round (docs/design/0117-p4-plan.md sections 2 and 7).

**Proposal.** Give the attribute `TargetNode` a lookup-cache slot (it has padding for a
`uint32_t`) and resolve the base like a read, sharing the symbol's cache entry. Bodies run
with `readsSlotsOnly` (`HomeCall::Run`) must make no cached lookup: `SetStmt` is not in
`NeedsNoContext` today; pin that with a test row so a later change cannot break it.

**Done when.** `bench/count.py`: hf_deepseek_v31 <= -3%, no row above +0.3%, no new
allocations. Corpus rows: `{% set ns = namespace(c=0) %}{% for i in [1] %}{% set ns = namespace(c=5) %}{% set ns.c = 7 %}{% endfor %}{{ ns.c }}`
gives `0` (Jinja2 3.1.6); `set ns.x` in a macro body called in a loop; `ns` as a macro
argument and as a loop target. Lands in one PR with 0630 (both in `AssignTo`).

**Result** (batch 23 P3, base 8ebe1ea). The parser interns the namespace name of `set ns.attr`
(`NodeArena::Intern`), so the target shares its reads' symbol and cache slot
(`TargetNode::cacheSlot`), and `AssignTo` finds the base with `FindValueCached`. A
`static_assert` in src/statements.cpp pins that no set statement kind is in `NeedsNoContext`,
and the corpus row `namespace_attr_store_macro_in_loop` runs a store in a macro body under the
FULL contract check of `FindValueCached`. `bench/count.py` with 0630: `Render/hf_deepseek_v31`
-4.01%, `chat_mistral` -2.38%, `hf_gpt_oss` -0.76%, `hf_mistral_small` -0.49%, `hf_qwen3`
-0.46%; worst row `Load/hf_deepseek_v31` +0.21% (the interning); no new allocations.
