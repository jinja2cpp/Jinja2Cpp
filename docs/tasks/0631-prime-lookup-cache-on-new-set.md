---
status: dropped
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1097
priority: low
area: perf
depends: [0628]
touches: [src/statements.cpp#AssignTo, src/render_context.h]
---
# Prime the lookup cache when a set adds a new name

**Problem.** A `set` that adds a name starts a lookup epoch for its bucket, so the first
read after it misses the cache: 124 Ir in `Render/many_tags` (6.13% of the row), where a
cached hit costs about 33. Root slots (0117 P4) were declined as too costly for this
gain; "stop forgetting the bucket" gains nothing, since each new name's entry is from an
older epoch anyway (docs/design/0117-p4-plan.md section 7).

**Proposal.** Prototype: after `ForName` inserts a new name, store that symbol's cache
entry using the cache slot 0628 adds to targets. The existing Debug assert in
`FindValueCached` (src/render_context.h) cross-checks every primed hit.

**Done when.** Kept only if many_tags <= -3.5% (estimate -4%; chat/hf -0.2..-0.8%) and no row
above +0.3%, no new allocations; otherwise record the measurement here and drop it.

**Result: dropped** (batch 23 P3, measured on 0628+0629 base). Prototype: the parser interned
every name of a `set` target, and `ScopeRef::ForName` stored the new name's entry
(`RenderContext::PrimeLookup`, only when the scope is the innermost one and the lookup walks
no views). `Render/many_tags` -2.70% (bar -3.5%), `hf_deepseek_v31` -0.32%, `hf_gpt_oss`
-0.36%, `hf_mistral_small` -0.37%; costs `Load/chat_mistral` +0.25%, `Module/keep` +0.25%,
`Load/big_int_radix` +0.21%, `Load/chat_llama` +0.15% (interning every set name). Below the
bar, so not landed. The patch is in /mnt/project-files/0631/prototype.patch.

**Reopen when** a real template shows first reads after `set` above 5% of a render, or
interning gets cheaper at Load (the many_tags gain stays about -2.7% then).
