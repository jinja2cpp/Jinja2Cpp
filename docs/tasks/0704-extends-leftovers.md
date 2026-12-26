---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#RenderAsParent, src/render_context.h, src/template_parser.h]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# `self` of a child template, a tuple block set with an attribute, and the cost of 0659

**Problem.** The items 0672 listed without a case, checked again on 2026-12-26:
- A macro of a child that reads a `self` the child set at its top level gets the template's `self` while the parent runs:
  `{% extends 'b' %}{% set self = 'S' %}{% macro m() %}{{ self }}{% endmacro %}` over `{{ m() }}`. Pinned by
  `statements.extends_child_macro_reads_self_child_set`. After an include it is right.
- A `self` the child stores (`{% set s = self %}`) has only the blocks of the templates loaded by then: over a parent that
  extends a third template, `s.q()` for a block of the third fails; Jinja2 renders it. Pinned by
  `statements.extends_child_stored_self_block_of_third`.
- A block `set` of a tuple with an attribute of a dict, `{% set a, d.v %}xy{% endset %}`, is rejected; Jinja2 renders it.
  Pinned by `statements.set_block_tuple_dict_attribute`.
- FindUndeclaredVariables leaves out `loop` used only as a namespace target in a loop that has no other read of it
  (`{% for i in z %}{% set loop.x = 1 %}{% endfor %}`); jinja2.meta reports it.
- Performance: 0659 left five `bench/count.py` rows 0.44% to 0.67% higher (Module/keep +0.67%, Render/int_arith +0.58%),
  accepted by the merge steward with the win-back due. GCC stopped inlining a std::string constructor into AssignTo and
  lays the name lookup out differently; compare 92ee5da with b157ada.

**Approach.** For the first, keep the child's `self` with its aliases (`RenderContext::BindChainAliases`) and let FindSelf
read it for code linked to the child's scope.

**Done when.** The three divergence lines are gone, and the rows are back at or below 92ee5da or the note says why not.
