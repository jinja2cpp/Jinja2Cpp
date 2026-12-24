---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1130
priority: low
area: parity
depends: []
touches: [src/statements.cpp#BindUndefinedStatement, src/statements.cpp#ExtendsStatement, src/name_resolver.cpp]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt, test/undeclared_variables_test.cpp]
---
# A parent template's entry bindings keep names the child set at its top level

**Problem.** Found by the verifier of batch 24 A (0654/0656/0658); the same on master 1572dde. Jinja2 renders the
parent of an `extends` in a root function of its own, so a name the parent stores at its top level is the parent's
own local, `missing` until stored: a frame inside that reads it first (a `with`, a `set a.v` there, or the namespace
test of `set a, a.v = ...`) reads it as undefined, whatever the child set. Jinja2C++ renders the parent in the scope
the child's top level set its names in, and BindUndefinedStatement binds only a name the scope does not hold yet, so
the child's value shows through. Child `{% extends 'base' %}{% set a = namespace(v=2) %}`:
- base `{% with %}[{{ a.v }}]{% endwith %}{% set a = 1 %}`: Jinja2 raises `'a' is undefined`, Jinja2C++ prints `[2]`;
- base `{% set a, a.v = namespace(), 7 %}[{{ a.v }}]`: Jinja2 raises "cannot assign attribute on non-namespace object",
  Jinja2C++ prints `[7]`.
Pinned by `statements.extends_parent_entry_binding_hides_child_set` and
`statements.extends_parent_tuple_namespace_hides_child_set` (kind `accepts`).

Also found alongside (verifiers of batch 24 A; the same on master 1572dde), smaller and unpinned:
- FindUndeclaredVariables leaves out `self` used as a namespace attribute target (`{% set self.x = 1 %}`) everywhere,
  `caller` and `kwargs` inside a macro and `super` inside a block; jinja2.meta reports them. Add rows to
  test/undeclared_variables_test.cpp.
- A block `set` into an attribute of a dict, `{% set d = {} %}{% set d.v %}x{% endset %}`, renders in Jinja2 (its block
  assignment does not test for a namespace); Jinja2C++ rejects it. `set n.true = 1` is rejected by Jinja2C++ only.
- NameResolver::MakeEntryBinding walks back over the stores of one hash for each of them: quadratic for many stores of
  one name in a frame (about 0.25 s at 40000 `{% set a = 1 %}`).

**Proposal.** Have the parent's entry binding bind its names over what the child's top level set (the child's names
stay readable through the context once the parent stores none), or render the parent's top level in a scope of its
own. Check blocks the child overrides still see the child's top-level names, as Jinja2's blocks read the context.

**Done when.** Both divergence lines are gone, narrow and wide; no `bench/count.py` row above +0.3%.

**Outcome.** RenderAsParent gives the parent's top level a scope of its own above the child's when the child set a name.
So a parent's entry bindings hide what the child set, blocks and includes pass over them to it, and a macro of the child
no longer reads what the parent stores under a name of the child's. A name the child does not store its macros read from
the chain's context, as in Jinja2 (RenderContext::VisitChainOfLink). The three extras are fixed too. What is left, a
chain inside an imported module above all, is 0672.
The +0.3% target is missed on a few rows by at most +0.67% (Module/keep; Render/int_arith +0.58%): GCC stops inlining a
std::string constructor into AssignTo and lays the name lookup out differently. The CI gate (3%) passes.
