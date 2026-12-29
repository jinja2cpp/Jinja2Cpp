---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1218
priority: low
area: parity
depends: [0686]
touches: [python/src/adapters.cpp, python/tests/test_values.py]
---
# `pprint` layout of a subclass of OrderedDict, Counter, deque and the rest

**Problem.** Found by the verifier of 0686. `PyHost::PrettyPrint` answers for the exact types only. Python's `pprint` finds the layout by
`type(x).__repr__`, so `class MyOD(OrderedDict): pass` wider than a line is broken as `MyOD([('key0', ...),\n      ('key1', ...)])`,
where the module prints the one-line repr.

**Approach.** Compare `type(x).__repr__` with the `__repr__` of each layout type instead of the type itself (the exact-type rule was
chosen because a subclass may hide in its `__getitem__` what its repr shows; pprint's layout reads `.data` and `.items()`, so
check what each layout reads before widening).

**Done when.** Wide rows for subclasses that keep and that replace `__repr__` match Jinja2.

**Result (2026-12-29).** `PrettyPrint` picks the layout by `type(x).__repr__`, as pprint does. The exact `set`,
`frozenset`, `bytes`, `bytearray` and `types.SimpleNamespace` were not broken over lines either; they are now.
