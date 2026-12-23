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

**Resolution.** Steps 1 and 2 of /mnt/project-files/0663/plan.md. A capture records what its copy stands for
(CapturedFrame: Locals, Reset for a FrameEnd::Soft, Context for a template's top level, Derived for a scoped block
call, with the names the block's own scopes set). A call of a kept closure whose frames reset names enters a scope
below its copies holding, for each reset name, what Jinja2's context has: the copied top level or derived context
(less the block's own names), else the context of an outer kept closure the call runs in, else the live top level or
derived context, the params and globals, else undefined. The kept record lists the reset names, which an include or
import with context passes over (IsPassedOverAt, beside the entry bindings) in lookups, in-place writes,
CollectVisibleNames and CollectNamesDownTo; the closure's own reads stay undefined. The readsAll skip of 0655 is gone,
which also fixes the readsAll union over sibling closures and `with x = x`. Both divergence lines are gone; 22 corpus
rows added. A 12000-seed differential fuzz (verifier) went from 5422 to 9058 of 11414 matching Jinja2, with no case
that master matched now differing. Left over: copies of the reset name and sibling-macro stores, and the ResolveResets
load-time index, filed as 0668; the namespace copy of an entry binding as 0669.
