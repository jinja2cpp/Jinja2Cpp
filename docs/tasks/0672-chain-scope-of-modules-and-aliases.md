---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#RenderAsParent, src/statements.h#ImportedModule, src/render_context.h]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Inheritance chains in a module, in closures kept past an include, and names a child's top level only reads

**Problem.** Left over from 0659, which gives a parent template's top level a scope of its own above the child's
(TemplateRenderer::RenderAsParent, ParentRender::childScopes). Still different, each as before 0659:
- An imported template that extends another keeps one scope for the chain: ImportedModule::Names, the walk that frees a
  module nothing reaches and its exports all read that scope. So a macro of the child reads what the parent set later
  (`{% set a = 1 %}{% macro m() %}{{ a }}{% endmacro %}` over `{% set a = 2 %}`: `t.m()` prints 2, Jinja2 1), and the
  parent's entry bindings keep the child's names. Pinned by `statements.import_extending_child_macro_reads_child_set`.
- The closures of an included chain kept past the include share one copy of both scopes (FrameEnd with copyFrom 0), the
  parent's names over the child's. Pinned by `statements.include_extending_kept_child_macro_reads_child_set`.
- A name the child's top level reads and never stores is an alias of its own in Jinja2, resolved as the child starts,
  which its macros read; here they find what a parent set later. Pinned by
  `statements.extends_child_macro_name_child_read_first`. Needs the aliases of 0668's approach.

Also, unpinned:
- A macro of a child that reads a `self` the child set at its top level gets the template's `self`
  (RenderAsParent takes the child's out of the scope for the parent).
- FindUndeclaredVariables leaves out `loop` used only as a namespace target in a loop that has no other read of it
  (`{% for i in z %}{% set loop.x = 1 %}{% endfor %}`); jinja2.meta reports it.
- A `self` the child stores (`{% set s = self %}`) has only the blocks of the templates loaded by then: over a parent that
  extends a third template, `s.b()` for a block of the third fails; Jinja2 renders it.
- A macro of the middle one of three templates, kept past an include, reads the third one's names over its own.
- In the Python module a block `set` into an attribute of a dict of the context is rejected: the dict is a host object,
  and IHostObject has no item store. Pinned in python/tests/module-divergences.txt. Jinja2 changes the host's dict.
- A block `set` of a tuple with an attribute of a dict, `{% set a, d.v %}xy{% endset %}`, is rejected; Jinja2 renders it.
- Performance: 0659 left five `bench/count.py` rows 0.44% to 0.67% higher (Module/keep +0.67%, Render/int_arith +0.58%),
  accepted by the merge steward with the win-back due here. GCC stopped inlining a std::string constructor into AssignTo
  and lays the name lookup out differently; compare 92ee5da with b157ada.

**Approach.** For a module, give ImportedModule the scopes of the chain: Names() as their union, and every value of each
scope in ForEachHeldValue, so that no closure of a child is missed when a module is freed (a miss is a use-after-free).
For an include, copy the child's scope first, as a frame of its own (FrameEnd::Call), before the context ends.

**Done when.** The three divergence lines are gone; ASan is clean on the module and include suites.
