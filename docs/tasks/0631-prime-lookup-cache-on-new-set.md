---
status: open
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
