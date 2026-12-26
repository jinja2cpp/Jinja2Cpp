---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1171
priority: low
area: parity
depends: [0453]
touches: [include/jinja2cpp/host_object.h, src/host_object.cpp, src/internal_value.h, src/public_host_object.cpp, src/serialize_filters.cpp, src/filters.cpp, src/string_converter_filter.cpp, python/src/adapters.cpp]
shares: [python/tests/test_values.py]
---
# A host `dict` subclass that overrides `items()`

**Problem.** Found by the design of 0453. The engine reads a host mapping's entries as the keys its iteration gives, each
with `x[key]` (HostObjectAccessor::GetEntries). Python's `pprint`, and Jinja2's `items`, `dictsort`, `xmlattr` and
`urlencode`, call `x.items()`. For `class D(dict): items = lambda self: [("q", 1)]` and `d = D(a=1)`, `{{ d|pprint }}` prints
`{'a': 1}` where Jinja2 prints `{'q': 1}`.

**Approach.** In the module only: a `dict` subclass or `Mapping` whose type overrides `items` gives its entries from it. The
engine asks a host object for `Iterate` and `GetItem`, so either the adapter answers both from one `items()` call, or
GetEntries reads the attribute `items`, which must not take a data attribute of a C++ host object for the method nor pass
through the sandbox's `is_safe_attribute`. Check first what each filter calls at the pinned Jinja2.

**Done when.** Rows for the five filters in python/tests/test_values.py match Jinja2.

**Result.** `IHostObject::Items()` and `IHostObject::PrettyPrint()` (approved by Ruslan 2026-12-26); the module answers both. Layout for exact types only; subclasses are 0708, leftovers 0707.
