---
status: done
priority: low
area: parity
depends: []
touches: [src/expression_evaluator.cpp, test/parity/divergences/operators.txt]
shares: [docs/parity.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1252
---
# `**` with a negative base differs from Jinja2 in two ways

**Problem.** Found by the extended generator (0744). Pinned as `operators.pow_folded_negative_base` and
`operators.pow_negative_base_fraction`.

1. `{{ (-2) ** x }}` with x = 2 is `-4` in Jinja2 and `4` here. Jinja2 folds `-2` to a constant and writes it into the compiled Python
   without parentheses, as `-2 ** x`, which Python reads as `-(2 ** x)`. With a literal exponent, or with the -2 in a variable, Jinja2 gives `4`
   too. It is a bug of Jinja2's compiler: the same expression has two values.
2. `{{ x ** 0.5 }}` with x = -4 is the complex number `(1.2246467991473532e-16+2j)` in Python and `nan` here. The engine has no complex numbers.

**Proposal.** Keep 1 as a deliberate divergence: following it would make `(-2) ** x` wrong on purpose. For 2, either keep `nan` as deliberate or raise
an error, since a `nan` in the output hides the mistake. The Python module could give Python's result.

**Done when.** Both are decided, and the entries in `test/parity/divergences/operators.txt` say so.
