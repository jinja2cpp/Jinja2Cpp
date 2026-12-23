---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1113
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

**Decision.** Ruslan, 2026-12-23 (decision card): match Jinja2. With the default undefined the difference is silent
output (`3|<3>` against `3|<>`), and no lifetime or safety reason argues for a deliberate entry.

**Resolution.** NameResolver::NamesResetAtEnd adds the context names a loop, `else`, `with`, `filter`, `autoescape` or
block `set` body reads itself (not `self`, `super`, nor a name the body stores or binds) to the names reset at its
end, when a macro or call block is defined inside; a recursive loop only with an `else`. Resolve blanks the ones a
frame around it, up to a block, reads, stores or binds anywhere, which Jinja2 aliases to the outer frame. A macro or
call block inside that stores the name keeps it too, as its own closures read its copy in Jinja2 (0663 for the rest). A macro's defaults count
as reads of its frame, and the value of `autoescape` is read in the statement's own frame, as Jinja2 compiles them. A
closure that includes or imports with context keeps the names read, as before; the rest of that case is 0663.

**Done when.** The divergence line is gone or reworded as deliberate with a recorded decision.
