---
status: open
priority: low
area: parity
depends: []
touches: [src/value_visitors.h, src/internal_value.cpp, src/expression_evaluator.cpp]
---
# Operator errors name Markup 'str' and a groupby group 'tuple'

**Problem.** Found by the before/after check of 0709, and older than it. The TypeError of an operator names its
operands by `visitors::PythonTypeName`, which sees the converted operand: a Markup arrives as its text, a group of
`groupby` as a list reference. Jinja2 3.1.6 names the class:

| Template (`m` is a Markup) | Jinja2 | Jinja2C++ |
|---|---|---|
| `{{ m - 1 }}` | unsupported operand type(s) for -: 'Markup' and 'int' | ... 'str' and 'int' |
| `{{ m + 1 }}` | unsupported operand type(s) for +: 'Markup' and 'int' | can only concatenate str (not "int") to str |
| `{{ m < 1 }}` | '<' not supported between instances of 'Markup' and 'int' | ... 'str' and 'int' |
| `{{ ([1]\|groupby('real'))[0] - 1 }}` | unsupported operand type(s) for -: '_GroupTuple' and 'int' | ... 'tuple' and 'int' |

Both engines fail in the same places; only the message differs, so the corpus, which does not compare messages,
cannot pin it. The same check found undefined values in `sort` that raise another error than Python's in some
forms (`{{ [u, 1]|sort }}` is UndefinedError "'u' is undefined" there): list those first, they may be a different
exception class and not only a text.

**Proposal.** Pass the operands' own values to the error path, where nothing is hot: the caller that catches the
unsupported pair still has the two InternalValues, which know IsMarkup() and the group's kind. The names then come
from there and not from the converted pair. No new work before the throw.

**Done when.** The four messages above match in a unit test for narrow and wide templates, the `sort` cases are
listed and fixed or recorded as deliberate, and `bench/count.py` is flat.
