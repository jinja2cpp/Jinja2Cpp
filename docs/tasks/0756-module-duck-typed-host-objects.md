---
status: open
priority: low
area: parity
depends: []
touches: [python/src/adapters.cpp, fuzz/python/fuzz_module.py]
---
# The Python module asks an object for less than Jinja2 does

**Problem.** Found by `fuzz/python/fuzz_module.py` (0746).

1. `obj|dictsort` and `obj|xmlattr` of an object that has `items()` and is no `collections.abc.Mapping` work in Jinja2 and
   raise here.
2. Python asks `__len__` as a size hint of `list(obj)` and `cycler(*obj)`, and `keys` of `m(**obj)`; the module does not, so an
   exception those raise is not seen.

3. `obj|urlize` of an object with `__html__` links its `str()`, where Jinja2 takes `__html__()`.
4. `markup + obj` and `obj + markup` of an object with `__html__` raise `TypeError`, where `Markup.__add__` escapes it.

5. A call of an object (`obj()`), `obj is sequence` and `'%(a)s' % obj` ask `__getitem__` or `__len__`, so an exception
   those raise is the template's error where Jinja2 renders.
6. `'{:>5}'.format(x|tojson)` under autoescape escapes the `Markup` of `tojson` again.
7. `tojson` of a dict that contains itself raises `RecursionError`, Python `ValueError`.
8. `x ~ markup`, `markup ~ x` and `[x]|join(markup)` ask `x.__html__`, where Jinja2 takes `str(x)` first: an exception other
   than `AttributeError` from `__getattr__("__html__")` is raised here only.
9. `'%x' % obj` (and `%X`, `%o`, also through the `format` filter) takes an object that has `__int__` and no `__index__`,
   where Python raises `TypeError`.

**Proposal.** Fix 3 and 4. Decide for 5 to 9 between a fix and a documented difference. Fix 1 in `PyHost::Items`, or document it. Document 2.

**Done when.** `KNOWN` in `fuzz_module.py` has no entry for this task.
