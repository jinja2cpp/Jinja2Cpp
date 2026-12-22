---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1097
priority: medium
area: perf
depends: [0117]
touches: [src/statements.cpp#AssignTo]
---
# Unpack tuple loop and set targets without a heap vector

**Problem.** A tuple target (`{% for k, v in items %}`, `{% set a, b = ... %}`) collects the
item into an `InternalValueList` with `push_back` and no reserve (src/statements.cpp:213-235
on 7171afd). `_M_realloc_insert<InternalValue const&>` is 1.44% of `Render/chat_mistral` and
the frees 0.33%; hf_gpt_oss pays about 0.46% (docs/design/0117-p4-plan.md sections 2 and 7).

**Proposal.** Use a `SmallVector<InternalValue, 4>` (128 bytes of stack) in the
`AssignTo` instantiations; fall back to the heap past four leaves.

**Done when.** chat_mistral <= -1.5% and fewer than its 392 allocations; no row above
+0.3%; corpus rows for a 2-, 4- and 5-leaf tuple target and for a too-short / too-long
unpack error (Python's message), narrow and wide; ASan+UBSan clean.

**Result** (batch 23 P3, with 0628). `AssignTo` collects a tuple target's items in a
`SmallVector<InternalValue, 4>`. `Render/chat_mistral` -2.38% with 0628 (the tuple part is
most of it) and 356 allocations instead of 392; `hf_gpt_oss` 145 instead of 149;
`mitsuhiko_table` 6 fewer. Corpus rows for 4- and 5-leaf targets, nested, and too short /
too long unpack errors.
