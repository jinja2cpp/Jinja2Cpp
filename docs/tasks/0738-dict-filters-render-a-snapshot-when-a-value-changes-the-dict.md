---
status: open
priority: low
area: python
touches: [python/src/adapters.cpp, python/tests/test_values.py]
---
# `xmlattr` and `urlencode` do not raise when a value changes the dict

**Problem.** Jinja2 walks the dict while it writes each value, so a value that adds a key while it is read (a `str` subclass with
a `__class__` property that writes to the dict) makes `{{ d|xmlattr }}` and `{{ d|urlencode }}` raise `RuntimeError: dictionary
changed size during iteration`. The module reads the whole dict first (`PyHost::Items`, 0722) and renders what it held at the
start: ` a="x" b="y"` and `a=x&b=y`. `items` and `dictsort` give the same text in both engines.

**Proposal.** Either compare the dict's size after the held values are converted and raise the same error for the two filters, or
record it in `docs/python.md` as a deliberate difference. No memory is at risk: the pass holds a reference to every item.

**Done when.** A test in `python/tests/test_values.py` holds the behaviour chosen.
