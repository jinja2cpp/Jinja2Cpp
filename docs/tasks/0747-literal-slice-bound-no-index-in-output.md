---
status: done
priority: low
area: parity
depends: []
touches: [src/expression_evaluator.cpp, src/expression_parser.cpp, test/parity/divergences/subscripts.txt]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1252
---
# A printed literal slice with a bound that is no index raises

**Problem.** `{{ [1, 2][2.0:] }}` raises TypeError here and prints nothing in Jinja2, which folds the slice through `Environment.getitem`; that
swallows the error and gives an undefined. Jinja2 folds only where the constant is consumed: a printed value, or a filter or test chain over it.
`{% set y = [1, 2][1.5:] %}` raises in both. Found by the extended generator (0744), pinned as `subscripts.slice_bound_no_index_folds`.

`SliceExpression` knows whether its operands are constant, not whether it stands where Jinja2 folds. The first attempt in 0744 used the former, and
turned the error of `set`, `if` and `for` into a silent undefined, so it was taken back. For values with no items (`5[1.5:]`) that is already so today.

**Proposal.** Let the parser mark the slice where a fold makes it go, as `ExpressionParser::FoldRoot` does for `TupleSliceExpression` (0445), and use the
mark for both kinds of value.

**Done when.** The case leaves the divergence list, `slice_bound_no_index_in_set` still raises, and `{% set y = 5[1.5:] %}` raises as in Jinja2.
