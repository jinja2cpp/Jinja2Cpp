---
status: open
priority: low
area: parity
depends: []
touches: [src/name_resolver.cpp#BindUndefinedStatement, src/name_resolver_resets.cpp#ResolveResets, src/statements.cpp#CaptureClosuresImpl]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A closure past its loop: copies of a reset name, a sibling macro's store, ResolveResets load time

**Problem.** Left over from 0663 (steps 3 and 4 of /mnt/project-files/0663/plan.md). A loop, `with`, `filter`,
`autoescape` or block `set` body resets the names it stores and the context names it reads to Jinja2's `missing` as
it ends; since 0663 an include or import with context in a closure kept past it passes over the reset as over
`missing`. Still different, each as master renders it (template `i` is `[{{ x is defined }}]` or `[{{ x }}]`, `x` a
render parameter 3):
- A closure that stores a copy of the reset name, `{% set x = x %}`, `{% set x = x|default(x) %}`, hands an include
  the context value as defined: `{% for k in [1] %}{{ x }}{% macro m() %}{% set x = x %}{% include 'i' %}{% endmacro %}...`
  prints `[True]`, Jinja2 `[False]` (it copies `missing`, which the include leaves out). `with x = x` already matches.
  Pinned by `statements.macro_of_loop_sets_copy_of_reset_includes`.
- A name that a sibling macro in the body stores is kept for every closure of the body (0655's rule "a macro inside
  stores the name keeps it"): `{% macro o() %}{% set x = 1 %}{% endmacro %}` beside the kept `m` makes `m` print
  `<3>`, Jinja2 `<>`. Pinned by `statements.macro_of_loop_reads_reset_a_sibling_macro_stores`.
- A scoped block whose body sets a name of its derived context: the copy of the block call keeps only the body's value,
  which is no name of the derived context (ClosureCapture::bodyNames), so an include in a closure kept past a loop in
  the block, called after the block, reads the render parameter: `{% set x = 'TOP' %}{% block b scoped %}{% set x = 'X7' %}`
  around the loop prints `[3]`, Jinja2 `[TOP]`. Keeping the derived value beside the body's in the copy would fix it.
  Pinned by `statements.macro_of_loop_in_scoped_block_that_sets_name_includes`.
- NameResolver::ResolveResets walks the frames around each reset name: load time grows with names times nesting depth
  (240 nested `with` with 400 reads each, 1 MB: 25 ms before 0655, 0.75 s after), bounded by the parser's depth limit.

**Approach (architect, 0663 plan).** Replace "a macro inside stores the name keeps it" with BindUndefinedStatement
binding the aliased outer value, as Jinja2's VAR_LOAD_ALIAS does, so that a macro's own store copies the outer value
and the others read the reset. An index of the names bound up each frame's chain makes ResolveResets linear.

**Done when.** The three divergence lines are gone, the 0655 and 0663 corpus rows stay as they are, and the nested-`with`
load time is back near the pre-0655 figure.
