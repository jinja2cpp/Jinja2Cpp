---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1218
priority: low
area: parity
depends: [0685]
touches: [src/serialize_filters.cpp, python/src/adapters.cpp, python/tests/test_values.py]
---
# Leftovers of the host `items()` reading (0685)

**Problem.** Found by the verifier of 0685; each is a rare input.

- An empty dict whose own `items()` is not empty: Jinja2's `pprint` and `tojson` return `{}` (CPython tests `not x` first), we print
  the items. Repro: `class E(dict): items = lambda s: [("a", 1)]`, `E()`.
- A dict subclass that keeps `dict.items` but overrides `__getitem__` or `__iter__`: `dict.items()` ignores both, the engine reads
  the keys of `iter(x)` with `x[key]`. Fix: read `PyDict_Items` for it.
- A malformed `items()` result (`[("q",)]`, `[5]`, `["ab"]`) is rejected or unpacked where Jinja2's `dictsort` and `items` pass it on.
- An instance-level `d.items = ...` is ignored (the type's `items` is cached).

**Done when.** Rows in python/tests/test_values.py match Jinja2, or a line in the module divergences says why not.

**Result (2026-12-29).** An empty dict subclass prints `{}` in `pprint` and `tojson`; a subclass that keeps
`dict.items` is read with it; an `items` set on the object is called. A malformed `items()` result stays rejected:
docs/python.md records it.
