---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1097
priority: low
area: perf
depends: [0628]
touches: [src/statements.cpp#AssignTo, src/template_dict.cpp#SetString]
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

**Result** (batch 23 P3, on 0628). Measured on the 0628 base: the store was
`SharedDictAdapter::SetValue` (a virtual call, a copy of the value) then
`TemplateDict::SetString`'s two lookups under a counted render. Passing the Load-time hash
down would need a string_view lookup in `OrderedMap` (a public header, and `KeyRef` holds a
`const K*`): not done. Instead `AssignTo` stores into the namespace's dict directly: one
`FindString` for an existing attribute, which takes the moved value in place (and serves the
module-call `NoteDropped` check that looked the key up a second time), and `SetString` only
for a new one; `SetString` itself now looks an existing key up once, and a new one twice
(`find`, then `OrderedMap::try_emplace`'s own), as before. `Render/hf_deepseek_v31` -2.12%
after 0628 (`int_arith` -2.43%, `strings` -1.97%), no other row moved, no new allocations.
