---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1073
priority: low
area: parity
depends: []
touches: [src/statements.cpp#SuperBlockCall, src/statements.cpp#BlockStatement::RenderBody]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A stored `super` called later reads the parent's top-level names as undefined

**Problem.** Found by the verifier of 0638 (batch 19 A); the same on master 9abdc02. A child block that stores `super`
(`{% block b %}{% set ns.f = super %}{% endblock %}`) under a parent `{% set t = 1 %}{% block b %}B{{ t }}{% endblock %}
{% set t = 7 %}{{ ns.f() }}` prints `B`; Jinja2 3.1.6 prints `B7`: the parent block reads the template's context,
which holds `t` when the call runs. Pinned by `statements.stored_super_reads_parent_top_level_later`.

**Proposal.** Find which frame the `SuperBlockCall` site resolves to when the child's block has ended but the parent
template still runs (its `home.kept`), and let the parent block see the running top level as an unscoped block does.

**Done when.** The divergence line is gone, narrow and wide, and the 0501 and 0596 corpus cases still match.
