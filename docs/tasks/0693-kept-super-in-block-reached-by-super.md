---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1175
priority: low
area: parity
depends: []
touches: [src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#SuperBlockCall]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept super(): a block rendered through super(), a block that also stores `self`, a nested block after an include

**Problem.** Found by the verifier of 0687; both the same on master 92420f2.
- 0687 gave a scoped block's super() a copy of the derived context only, split from the names the block's body sets.
  A block that is itself rendered through super() (its context is SuperBlockCall's `superContext`) ends with one copy
  of everything, so a super() stored there still renders the parent block with that block's names:
  `mid: {% block b %}{% set z='M' %}{% set ns.s = super %}{% endblock %}`, `main: {% block b %}{{ super() }}{% endblock %}`
  over a scoped `b` in a loop prints `|[1M]`, Jinja2 `|[1]`. Pinned by
  `statements.super_stored_in_block_reached_by_super_sees_its_names`.
- A kept macro's super() renders the parent block with no names when the block also stored `self`
  (`{% set ns.f = self %}{% macro m() %}{{ super() }}{% endmacro %}{% set ns.h = m %}`): `[]`, Jinja2 `[1]`. Pinned by
  `statements.kept_macro_super_with_stored_self`.
- A super() of an included template's block, kept past the include, loses the include's names in a block nested in the
  parent block: `base: {% set a='A' %}{% block b scoped %}{% block n1 %}[{{ a }}]{% endblock %}{% endblock %}`,
  `l: {% block b %}{% set ns.h = super %}{% endblock %}`, `{% include 'l' %}{{ ns.h() }}` prints `[]`, Jinja2 `[A]`
  (right without the nested block, or with `extends`). Pinned by
  `statements.kept_super_of_include_nested_block_reads_include_names`.

**Approach.** For the first, split the copy of a context that ends (CaptureClosuresImpl with `end.count == 0`) the same
way when the closures ending include a super() homed at the context's first own scope: that capture takes the scopes
below, the body's captures hold it. Check that 0677's adoption is then still needed (the `*_reached_by_super` cases).
For the second, trace which capture the `self` stored makes super() read through first.

**Done when.** The three divergence lines are gone and the 0529/0542 memory tests pass unchanged.

**Resolution (batch 30 P).** The three divergence lines are gone. The frame of every block, not only of a scoped one's own
context, ends with two copies when a capture sees only what the block's call sees: that part, and the names the body set
over it. A block of a stored `self` or super() runs in a context that ends before the render, so what is kept from it
takes a copy of its own, and its frame's top level is the copy it entered, which a block nested in it sees. 0677's
adoption stays.
