---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1171
priority: low
area: parity
depends: [0453]
touches: [include/jinja2cpp/host_object.h, src/serialize_filters.cpp, python/src/adapters.cpp, python/src/module.cpp]
shares: [python/tests/test_values.py]
---
# `pprint` of `UserDict`, `OrderedDict`, `defaultdict` and `ChainMap` wider than a line

**Problem.** Found by the verifier of 0453. Python's `pprint` has a layout of its own for several `collections` types,
which it finds by their `__repr__`: `UserDict`, `UserList`, `UserString`, `OrderedDict`, `defaultdict`, `Counter`,
`ChainMap`, `deque`. The module prints each as its `repr()`, which is right while it fits in 80 columns. A longer one stays
on one line where Jinja2 breaks it, and a `UserDict` is not sorted. Before 0453 a `UserDict` had the dict layout, which
matched Jinja2 for a wide one but not for one that overrides `__repr__`, whose items it showed.

**Approach.** For an object of exactly one of these types (not a subclass, whose own `__getitem__` may show what its
`repr()` hides) let the module answer for the layout. `HostReprKind` has no value for them and is part of the frozen API,
so either the adapter builds the text in Python with the pinned rules, or it calls Python's `pprint` for the object, whose
indentation then has to follow the column the object starts at.

**Done when.** Narrow and wide rows for these types in python/tests/test_values.py match Jinja2.

**Result.** `IHostObject::Items()` and `IHostObject::PrettyPrint()` (approved by Ruslan 2026-12-26); the module answers both. Layout for exact types only; subclasses are 0708, leftovers 0707.
