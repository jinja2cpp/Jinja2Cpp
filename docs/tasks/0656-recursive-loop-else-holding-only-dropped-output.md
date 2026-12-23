---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1103
priority: low
area: parity
depends: [0651]
touches: [src/template_parser.cpp#ParseEndFor]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A recursive loop's `else` holding only output the parser drops counts as empty

**Problem.** Found by the verifier of 0651 (batch 22 A, round 2); the same on master bb851ef. 0651 treats an `else`
whose body has no nodes as none, as Jinja2's `if node.else_` does, so such a recursive loop keeps its last pass. Two
shapes have no nodes in Jinja2C++ while Jinja2 sees a non-empty `else` (and resets the body's names):
- an `else` holding only text, `{{ }}`, `print` or `trans` in a child template with a root-level `{% extends %}`,
  whose output the parser drops (`OutputCheck::Drop`): with base `{% block b %}{% endblock %}`, the child
  `{% extends "base" %}{% set ns = namespace() %}{% for i in [1,2] recursive %}{% set u = i %}{% macro m() %}<{{ u }}>{% endmacro %}{% set ns.f = m %}{% else %}x{% endfor %}{% block b %}{{ ns.f() }}{% endblock %}`
  prints `<2>`; Jinja2 3.1.6 prints `<>`;
- `{% else %}{% print %}{% endfor %}`: a `print` without arguments is an empty Output node to Jinja2.

**Proposal.** Have ParseEndFor count what the parser dropped in the `else` body (or an argumentless `print`) as
content when it decides `hasElse`. Very niche; add corpus cases and divergence lines first.

**Done when.** Both shapes match Jinja2, narrow and wide.
