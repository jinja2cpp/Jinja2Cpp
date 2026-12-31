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

**Proposal.** Fix 3 and 4. Fix 1 in `PyHost::Items`, or document it. Document 2.

**Done when.** `KNOWN` in `fuzz_module.py` has no entry for this task.
