---
status: open
priority: low
area: perf
depends: [0628]
touches: [src/statements.cpp#AssignTo, src/internal_value.cpp#SharedDictAdapter]
---
# Store a namespace attribute without building a std::string and hashing it again

**Problem.** After 0628 finds `ns`, the store itself goes through
`SharedDictAdapter::SetValue(std::string, ...)`: 157 Ir per write (3.33% of
`Render/hf_deepseek_v31`) plus about 1.4% building the `std::string` from the attribute
name, whose hash is already known at Load. All of `set ns.attr` is 10.56% of that row
(advisor measurement, docs/design/0117-p4-plan.md section 7).

**Proposal.** Measure first on the 0628 base. Then pass the attribute's Load-time name
(string view plus hash) to a namespace store entry point, so a store to an existing key
neither allocates nor rehashes; a new key still copies the name once.

**Done when.** hf_deepseek_v31 a further <= -1.5% after 0628, no row above +0.3%, no new
allocations; existing namespace corpus cases unchanged, narrow and wide.
