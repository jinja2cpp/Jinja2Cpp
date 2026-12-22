---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#ForStatement, src/name_resolver.cpp]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A closure kept past a loop reads a global the body read; Jinja2 reads it as missing

**Problem.** Found by the verifier of 0651 (batch 22 A); the same on master bb851ef. Jinja2 resolves a name the loop
body reads from the context into the loop's frame (`l_1_x = resolve('x')`) and resets it to `missing` as the loop
ends, so a macro defined in the body, stored and called after the loop, reads it as missing (a global such as `range`
then fails with `'range' is undefined`). Jinja2C++ keeps reading the global or render param:
`{% for i in [1] %}{{ x }}{% macro m() %}<{{ x }}>{% endmacro %}{% set ns.f = m %}{% endfor %}|{{ ns.f() }}` with
`x=3` prints `3|<3>`; Jinja2 prints `3|<>`. Names set at the template's top level are not affected when the loop is at the top level too; read by a loop in an
included template or a scoped block, they are. Also applies to a
recursive loop with a non-empty `else` (0651). Pinned by `statements.macro_of_loop_reads_global_the_body_read`.

**Proposal.** Decide first whether this is worth matching or a deliberate divergence like 0165 (the `missing`
sentinel): it is a code-generation artefact, and matching it means hiding globals from such closures. If matched,
add the context names the body reads to the loop's resets (NameResolver::NamesResetAtEnd).

**Done when.** The divergence line is gone or reworded as deliberate with a recorded decision.
