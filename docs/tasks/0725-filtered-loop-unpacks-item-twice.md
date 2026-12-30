---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1218
priority: low
area: parity
depends: []
touches: [src/statements.cpp#ForStatement]
shares: [python/tests/test_values.py]
---
# A filtered loop unpacks a one-shot item twice

**Problem.** `{% for k, v in it if k %}` unpacks each item for the filter, then again for the body. An item that can be
iterated once, a Python generator of two, is empty the second time:

```python
env.from_string("{% for k, v in it if k %}{{ k }}{{ v }}{% endfor %}").render(it=[(c for c in "ab")])
```

Jinja2 prints `ab`, as its filter hands the unpacked names on. Jinja2C++ raises `not enough values to unpack (expected 2,
got 0)`. Found by the tests of 0713; older than it.

**Proposal.** Keep what the filter unpacked for the body when the target is a tuple, instead of the item alone.

**Done when.** The skip in `test_pairs_of_an_iterator_unpack_as_in_jinja2` (python/tests/test_values.py) is gone.

**Result (2026-12-29).** A filtered loop over a tuple of names now yields what Jinja2's does, a tuple of the unpacked
names, unless the item is such a tuple already (`TupleForTarget`). `loop.previtem` and `loop.nextitem` of such a loop
print tuples too, as in Jinja2; before, they printed a list or a dict item as it was.
