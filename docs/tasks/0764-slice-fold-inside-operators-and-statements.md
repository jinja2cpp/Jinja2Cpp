---
status: open
priority: low
area: parity
depends: []
touches: [src/expression_parser.cpp, src/expression_evaluator.cpp, test/parity/divergences/subscripts.txt]
---
# A literal slice with a bound that is no index raises inside an operator or a statement

**Problem.** Jinja2 folds `[1, 2][2.0:]` to an undefined wherever a node around it folds to a value it can write into the
compiled code: `{{ [1, 2][2.0:] ~ 'a' }}` prints `a`, and `{% set y = [1, 2][2.0:]|default(9) %}` sets 9. The engine does so only
for a printed slice and a filter or test chain over it (0747), and raises in the other places. Pinned as
`subscripts.slice_bound_no_index_operator`.

The rule needs the result of the fold, not only constant operands: `{% set y = [1, 2][2.0:]|first %}` raises in Jinja2,
because the fold gives an undefined, which it cannot write. Marking by constant operands alone (tried in 0747) turned such
errors into empty output, and was quadratic on a long `~` chain. The reverse gap also exists and predates 0747: a slice of a
value with no items, as `5[1:]` inside a list or a call argument, gives an undefined where Jinja2 raises.

**Proposal.** Decide it at Load where the fold checks already evaluate constant expressions (FoldCheck, 0471).

**Done when.** The case leaves the divergence list and `{% set y = [1, 2][2.0:]|first %}` still raises.
