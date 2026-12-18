---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#BlockStatement::Render, src/statements.cpp#RenderContext::CaptureClosuresImpl]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A macro a scoped block of an include defines reads a name the include's top level sets after the block

**Problem.** Found by the verifier of 0644/0645 (batch 20 A); the same on master 462abaf. Jinja2 3.1.6 calls a scoped
block with `context.derived(locals)`, a snapshot of the context at the call, so a macro the block defines and stores
reads the top-level names as they were then. In an included template whose top level sets such a name after the block
(`{% block a scoped %}{% macro m() %}<{{ t }}>{% endmacro %}{% set ns.f = m %}{% endblock %}{% set t = 8 %}`), Jinja2
prints `|<1>` for `{% set t = 1 %}{% include 'y' %}{% set t = 3 %}|{{ ns.f() }}`; Jinja2C++ prints `|<8>`, narrow and
wide: the macro's capture copies the include's top level when the include ends, not when the scoped call ends. The
same with an unscoped block in the scoped body. Pinned by
`statements.macro_in_scoped_block_of_include_reads_snapshot_not_later_set`.

**Proposal.** End the capture of a closure made in a scoped block call of an include with that call
(`BlockStatement::Render`'s derived end), as a top-level scoped call of the main template does (0596, 0626), instead of
the include's end (`EndsBeforeRender`).

**Done when.** The divergence line is gone, narrow and wide, and the 0596, 0626, 0638, 0644 and 0645 corpus cases
still match.
