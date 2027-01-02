---
status: open
priority: low
area: parity
depends: []
touches: [src/python_format.cpp, src/value_methods.cpp]
shares: [test/parity/cases/methods.py, test/parity/divergences/methods.txt]
---
# `dict.fromkeys` is no method, and `%c` of a surrogate breaks in wide templates

**Problem.** Two small differences from Python Jinja2, older than 0752, whose review found them:
- `{{ {}.fromkeys([1, 2]) }}` renders `{1: None, 2: None}` in Python and is an unknown attribute here. It is an alternate
  constructor, as `float.fromhex` is, which stays out on purpose (0403); but it takes template values and is a usual way to make a
  dict or drop duplicates from a list in order (`{}.fromkeys(l)|list`).
- In a wide template `{{ '%c' % 55296 }}` gives three replacement characters: `python_format.cpp` writes the code point as UTF-8 and
  widens it, and a lone surrogate does not survive that. `{:c}` and narrow templates are right.

**Acceptance.**
- `fromkeys` works on a dict as in Python (unhashable keys raise, the size cap holds) and `methods.dict_fromkeys` leaves
  `divergences/methods.txt`, or the entry there says why it stays out.
- A wide test renders `%c` of a surrogate as the one unit.
