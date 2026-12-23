---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1103
priority: low
area: parity
depends: []
touches: [src/statements.cpp#AssignTo, src/name_resolver.cpp, test/parity/divergences/statements.txt]
---
# A namespace attribute store ignores that a later `set` makes the name local

**Problem.** Python Jinja2 compiles every name a template (or a `with`/`for` body inside it)
assigns anywhere into a local of that scope, so a `set n.attr` that runs before the
assignment reads the unassigned local and fails with "cannot assign attribute on
non-namespace object". Plain reads in that position already fail in both engines; the
attribute store does not, in Jinja2C++, which finds the namespace the store reaches at run
time. Found by the batch 23 P3 verifier (same output on master 8ebe1ea):

- `{% set n, n.v = namespace(), 7 %}{{ n.v }}`: Jinja2 raises; Jinja2C++ prints `7`.
- main `{% set a = namespace(v=2) %}{% include 'i' %}`, `i` =
  `{% with %}{% set a.v = 5 %}{% endwith %}{% set a = 1 %}{{ a }}` (a `for` in place of the
  `with` too): Jinja2 raises; Jinja2C++ prints `1`.

Pinned by `statements.namespace_attr_store_same_statement_rebind` and
`statements.namespace_attr_store_before_include_local_set` (kind `accepts`).

**Proposal.** Give the attribute target the same "local not yet assigned" treatment the name
resolver gives a plain read of that name (the rule that already makes the plain read fail),
so `AssignTo` raises the non-namespace error there. Keep the store's lookup-cache path
(0628) for the common case.

**Done when.** Both divergence lines are deleted and the cases match, narrow and wide; no
`bench/count.py` row above +0.3%.
