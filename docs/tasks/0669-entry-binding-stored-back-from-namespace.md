---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1130
priority: low
area: parity
depends: []
touches: [src/statements.cpp#SetLineStatement, src/render_context.h#IsEntryBinding]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A top-level entry binding stored back from a namespace stays an entry binding

**Problem.** Found by the 0663 architect plan, on master before 0663 too. A template's top level binds `x` at entry
(BindUndefinedStatement) when it stores it later; a macro copies that undefined value into a namespace, and the top
level stores it back under `x`:
`{% set ns = namespace() %}{% macro g() %}{% set ns.x = x %}{% endmacro %}{{ g() }}{% set x = ns.x %}{% include 'i' %}`
with `i` = `[{{ x is defined }}]` and the render parameter `x` = 3. Jinja2 prints `[False]`: `x` is stored, and the
include sees the undefined value. Jinja2C++ prints `[True]`: the stored value is still the entry binding's
UndefinedValue (atEntry, the same name hash), so the include passes over it to the render parameter.
Pinned by `statements.entry_binding_stored_back_from_namespace_includes`.

**Approach.** A store of an entry-binding undefined clears its atEntry mark (a copy without it), or the namespace
attribute store does; check the cost on the `set` path with bench/count.py.

**Done when.** The divergence line is gone and the 0201 include rows stay as they are.

## Outcome

Every store of a name (`set`, a tuple target, a block `set`, `with`) clears the atEntry mark of an undefined value it
stores (`StoreName` in src/statements.cpp). Loop targets and macro arguments bind through slots, which no pass-over asks,
and matched already. The 0201 rows are unchanged. Cost on `set`: one kind test per store.
