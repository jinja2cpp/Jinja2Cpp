---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1118
priority: low
area: parity
depends: []
touches: [src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#EnterCapturedScope, src/statements.cpp#CollectNamesDownTo, src/render_context.h#ClosureKept, src/render_context.h#IsPassedOverAt]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A closure past its loop that includes with context: the names the loop reset

**Problem.** Found while matching 0655 (batch 24 A). A loop, `with`, `filter`, `autoescape` or block `set` body
resets the names it stores, and since 0655 the context names it reads, to Jinja2's `missing` as it ends. A macro or
call block defined there and called after it reads such a name as undefined, while an `include` or
`import ... with context` made in it passes over `missing` to the context (Jinja2 leaves `missing` locals out of the
context it hands the template). Template `i` is `[{{ x }}]`, `x` a render parameter 3:
- `{% for k in [1] %}{{ x }}{% macro m() %}{% include 'i' %}<{{ x }}>{% endmacro %}{% set ns.f = m %}{% endfor %}{{ ns.f() }}`:
  Jinja2 prints `3[3]<>`, Jinja2C++ `3[3]<3>`: a closure that reads every name (one that includes or imports with
  context) keeps the context names the body read, as master did, so that the include sees them.
- The same with `{% set x = 5 %}` in place of `{{ x }}`: Jinja2 prints `[3]<>`, Jinja2C++ `[]<>` (as on master): the
  stored name's reset hides the context value from the include.
Pinned by `statements.macro_of_loop_reads_global_includes_with_context` and
`statements.macro_of_loop_sets_global_name_includes_with_context` (kind `output`).

**Why not in 0655.** A kept closure sees one scope of copies of the frames it was defined in (CopyCaptured merges
them, inner over outer). Marking the reset as an entry binding, which includes pass over, lost the value an outer
kept frame had for the name (a scoped block's or an included template's copy of a template variable): the include
then printed the render parameter or nothing (verifier round 2 of 0655, `{% set x = 'TOP' %}{% block b scoped %}`
around the loop). A fix keeps both: the reset for direct reads, and below it the outer copy or the context for an
include, for instance with resets in a scope of their own above the copies, or the shadowed value kept beside the
reset.

Also found there, unpinned, on master too: `{% set x = x %}` (or `with x = x`, `set x = x|default(x)`) in such a
closure, after the loop reset `x`, hands the include the context's `x` as defined; Jinja2 copies `missing` and the
include sees `x` undefined.

Also found by the 0655 verifier (round 3), each as master renders it, so unpinned:
- The include rule goes by the names all closures of the frame read together: one macro that includes with context
  keeps the reads for every other closure of the loop, `{% macro a() %}<{{ x }}>{% endmacro %}{% macro b() %}{% include 'i' %}{% endmacro %}`
  prints `<3>` from `a`, Jinja2 `<>`.
- A name a macro or call block in the body stores is kept for every closure of the body, though only the closures
  inside that macro read its copy in Jinja2: `{% macro o() %}{% set x = 1 %}{% endmacro %}` beside the kept `m` makes
  `m` print `<3>`, Jinja2 `<>`.
- NameResolver::ResolveResets walks the frames around each reset name: load time grows with names times nesting depth
  (240 nested `with` with 400 reads each, 1 MB: 25 ms on master, 0.75 s), bounded by the parser's depth limit. An index
  of the names bound up each frame's chain would make it linear.

**Done when.** Both divergence lines are gone, with corpus rows where an outer kept frame holds the name (a scoped
block, an include under `set`, `extends` whose layout sets it) staying as they are.

**Resolution.** Step 1 of /mnt/project-files/0663/plan.md (option A). A capture records what its copy stands for
(CapturedFrame: Locals, Reset for a FrameEnd::Soft, Context for a copy from the first scope up). When a reset lies
above a Context copy (a scoped block, an included template, a layout), EnterCapturedScope puts the Context copies in
a scope of their own below and the rest above, and lists on the kept record the names whose innermost copy is a reset.
An include or import with context passes over those (IsPassedOverAt, beside the entry bindings) in lookups, in-place
writes, CollectVisibleNames and CollectNamesDownTo, so it sees the outer copy or the context, while the closure's own
reads stay undefined. The readsAll skip of 0655 is gone, which also fixes the readsAll union over sibling closures.
Both divergence lines are gone; 16 corpus rows added. Left over: copies of the reset name and sibling-macro stores,
and the ResolveResets load-time index, filed as 0668; the namespace copy of an entry binding as 0669.
