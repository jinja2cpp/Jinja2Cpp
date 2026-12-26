---
status: open
priority: low
area: parity
depends: [0672, 0675]
touches: [src/name_resolver_resets.cpp, src/statements.cpp#BlockStatement, src/statements.cpp#EnterEndedTemplateFrame]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept closures: a name a block only reads, and three rare shapes

**Problem.** What the random comparison with Python of 0672, 0675 and 0693 still finds, about one template set in 1000
of nested blocks, macros, includes and imports; all the same on master db80756.
- A name a block reads and never stores is a local of the block function in Jinja2, resolved as it starts, which the
  macros of the block read. Here they find what the template sets later:
  `{% block y %}{% macro m() %}{{ c }}{% endmacro %}{% set ns.h = m %}{{ c }}{% endblock %}{% set c = 5 %}{{ ns.h() }}`
  prints 5, Jinja2 nothing. Most of what is left. Pinned by `statements.block_macro_reads_name_block_read` and
  `statements.block_macro_reads_name_scoped_block_read`.
- A scoped block in a macro kept past a child template's loop, called by the parent, reads the child's value of a name
  the loop stored; Jinja2 the parent's, from the context. Pinned by
  `statements.extends_child_loop_macro_scoped_block_reads_context`.
- A macro of an ended include renders a block through `self`, and that block calls a macro of the running template that
  holds a block: that block renders nothing. Pinned by `statements.kept_include_block_calls_macro_with_block`.
- A kept macro of an included child that reads a name the child's top level only read, and includes a template: the
  include gets that alias, Jinja2 passes the context's value. Pinned by
  `statements.include_extending_kept_child_macro_alias_include`.

**Approach.** For the first, what 0672 does for a child template (`NameResolver::TopLevelAliases`,
`RenderContext::BindChainAliases`): the names the block reads outside its macros that a macro of it reads too, kept beside
the block's scope, so that an include and a nested block pass over them. Only blocks that have such names pay. For the
last, keep the aliases of an ended child apart from its names in the capture as well.

**Done when.** The five divergence lines are gone, with `bench/count.py` flat on the block rows.
