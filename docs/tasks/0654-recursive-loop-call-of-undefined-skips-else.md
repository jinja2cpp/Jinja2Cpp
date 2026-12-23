---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1103
priority: low
area: parity
depends: []
touches: [src/statements.cpp#MakeLoopRecursion]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# loop(undefined) skips the level's `else`

**Problem.** Found by the verifier of 0651 (batch 22 A); the same on master bb851ef. `loop(x)` with an undefined `x`
returns an empty string at once (ForStatement::MakeLoopRecursion), so the level never runs and its `else` body is not
rendered: `{% for i in [1] recursive %}[{{ loop(nothing) }}]{% else %}E{% endfor %}` prints `[]`; Jinja2 3.1.6 iterates
the undefined as empty and prints `[E]`. Pinned by `statements.recursive_loop_call_of_undefined_renders_else`.

**Proposal.** Run the level over an empty list for an undefined (keeping the None rejection), so its `else` renders as
for any empty iterable; check strict undefined still raises as Jinja2 does.

**Done when.** The divergence line is gone, narrow and wide.
