---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1193
priority: low
area: parity
depends: [0672, 0675]
touches: [src/name_resolver_resets.cpp, src/statements.cpp#BlockStatement, src/statements.cpp#EnterEndedTemplateFrame]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept closures: a name a block only reads, and a block called from one

**Problem.** What the random comparison with Python of 0672, 0675 and 0693 still finds, about one template set in 1000
of nested blocks, macros, includes and imports; all the same on master db80756.
- A name a block reads and never stores is a local of the block function in Jinja2, resolved as it starts, which the
  macros of the block read. Here they find what the template sets later:
  `{% block y %}{% macro m() %}{{ c }}{% endmacro %}{% set ns.h = m %}{{ c }}{% endblock %}{% set c = 5 %}{{ ns.h() }}`
  prints 5, Jinja2 nothing. Most of what is left. Pinned by `statements.block_macro_reads_name_block_read` and
  `statements.block_macro_reads_name_scoped_block_read`.
- A macro of an ended include renders a block through `self`, and that block calls a macro of the running template that
  holds a block: that block renders nothing. Pinned by `statements.kept_include_block_calls_macro_with_block`.

**Approach.** For the first, what 0672 does for a child template (`NameResolver::TopLevelAliases`,
`RenderContext::BindChainAliases`): the names the block reads outside its macros that a macro of it reads too, kept beside
the block's scope, so that an include and a nested block pass over them. Only blocks that have such names pay.

**Done when.** The three divergence lines are gone, with `bench/count.py` flat on the block rows.

**Resolution (batch 32 P).** The three divergence lines are gone.
- `NameResolver::MakeAliases` lists, in one pass over the frames, the names a block reads (or stores in a branch) that a
  macro of it reads too; the block's node holds them (`BlockStatement::SetAliases`). When the block's call ends with a
  closure kept, `RenderContext::AddBlockAliases` puts their values in the copy that the closures read and marks them as
  aliases, so that an include and a nested block pass over them. A block with no such name pays nothing.
- `TemplateFrame::copy` is the scope a call of a kept `self` or super() sees. A block that a macro of the running
  template holds leaves that frame when the macro does not see the scope (`RenderContext::IsOutsideFrame`), and finds
  its own template's blocks.

What a wider random comparison still finds is 0716.
