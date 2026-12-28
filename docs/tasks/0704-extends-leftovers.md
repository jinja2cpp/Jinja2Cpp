---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1193
priority: low
area: parity
depends: []
touches: [src/statements.cpp#RenderAsParent, src/render_context.h, src/template_parser.h]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# `self` of a child template, `super.super`, a tuple block set with an attribute, and the cost of 0659

**Problem.** The items 0672 listed without a case, checked again on 2026-12-26:
- A macro of a child that reads a `self` the child set at its top level gets the template's `self` while the parent runs:
  `{% extends 'b' %}{% set self = 'S' %}{% macro m() %}{{ self }}{% endmacro %}` over `{{ m() }}`. Pinned by
  `statements.extends_child_macro_reads_self_child_set`. After an include it is right.
- A `self` the child stores (`{% set s = self %}`) has only the blocks of the templates loaded by then: over a parent that
  extends a third template, `s.q()` for a block of the third fails; Jinja2 renders it. Pinned by
  `statements.extends_child_stored_self_block_of_third`.
- A block `set` of a tuple with an attribute of a dict, `{% set a, d.v %}xy{% endset %}`, is rejected; Jinja2 renders it.
  Pinned by `statements.set_block_tuple_dict_attribute`.
- A macro of a child that includes a template before it stores a name the child's top level only reads: Jinja2 passes the
  include the child's alias, a local of the macro then; here the alias is in no scope an include sees and it finds the
  parent's value. Pinned by `statements.extends_child_macro_include_before_store_of_alias`.
- A kept macro of a scoped block of an included template reads the includer's variable named `self`, not the block's.
  Pinned by `statements.include_scoped_block_kept_macro_includer_self`.
- `super.super()`, the block two levels up, is rejected. Pinned by `statements.super_of_super`.
- `caller` read only by a block inside a macro called with `{% call %}`: Jinja2 raises a TypeError (two values for the
  argument), the engine renders the block without it. Pinned by `statements.caller_read_in_block_in_macro`.
- FindUndeclaredVariables leaves out `loop` used only as a namespace target in a loop that has no other read of it
  (`{% for i in z %}{% set loop.x = 1 %}{% endfor %}`); jinja2.meta reports it.
- Performance: 0659 left five `bench/count.py` rows 0.44% to 0.67% higher (Module/keep +0.67%, Render/int_arith +0.58%),
  accepted by the merge steward with the win-back due. GCC stopped inlining a std::string constructor into AssignTo and
  lays the name lookup out differently; compare 92ee5da with b157ada.

**Approach.** For the first, keep the child's `self` with its aliases (`RenderContext::BindChainAliases`) and let FindSelf
read it for code linked to the child's scope.

**Done when.** The seven divergence lines are gone, and the rows are back at or below 92ee5da or the note says why not.

**Resolution (batch 32 P).** The seven divergence lines are gone.
- The `self` a child's top level set is kept with its aliases (`RenderContext::BindChainSelf`), and a macro of the child
  reads it or the template's own, never one the parent set (`RenderContext::FindChildSelf`). A child that has no `self`
  of its own, as it stores the name first, reads the context.
- `extends` adds the blocks of the parent it loads to a `self` already made (`CompleteSelfs`).
- `self.b` and super() have the attributes of Jinja2's BlockReference: `name`, and `super`, the block a level up
  (`BlockReferenceAttribute`). With none left, the error is "there is no parent block called 'x'.".
- A block set of a tuple stores each attribute as a block set of one does (`BlockTupleSink`).
- A name only read by an include in a macro counts as read there before the macro stores it (`NotePassOfNames`).
- The copy that a scoped block's closures keep has the block's own `self` over a variable of the includer.
- `caller`, `varargs` and `kwargs` read in a block are none of the macro's around it, as Jinja2's find_undeclared stops
  at a block.
- FindUndeclaredVariables reports `loop` used only as a namespace target.
- Performance, `bench/count.py` against 92ee5da, the commit before 0659: Render/int_arith is 1.0% below it (a store
  into a namespace attribute that exists makes no string of the name). Module/keep is won back in part: 0.4% below
  master, 1.1% above 92ee5da. What is left is not one place: the name lookup is laid out otherwise by GCC (32 of the 79
  instructions a call), and later tasks added the rest.

What a wider random comparison still finds is 0716.
