---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1217
priority: high
area: robustness
depends: []
touches: [src/public_host_object.cpp, src/host_views.cpp, src/internal_value.cpp#GenericListAdapter, include/jinja2cpp/host_object.h]
---
# A value borrowed from a temporary host object outlives it

**Problem.** `HostResult::Set` leaves a `GenericList` or `GenericMap` borrowed: it is "the object's own data", so an object may
give `Reflect(&m_member)`. When the object itself is a temporary (a callable returned it, and nothing else holds it), the
engine lets go of it and keeps the item. `make()` returns a new object whose two items are lists it reflects of its members:

```jinja
{% set x = make()[0] %}{{ x }}
{% set a, b = make() %}{{ a[0] }}
{% for x in [1] %}{% set a, b = make() %}{{ a|join }}{% endfor %}
{% for a, b in pairs %}{% set ns.kept = a %}{% endfor %}{{ ns.kept[0] }}
```

Each reads freed memory (ASan: heap-use-after-free), before 0713 as well. Found by the verifier of 0713, whose
test `APairOutlivesTheBodyThatReadsItsItems` (test/public_host_object_test.cpp) has the object to use. `pairs` is an iterator that
makes a new object at each step: a loop holds its item while the body runs, but not what the body stores of it. The Python module is not affected: its items own what they hold. Near 0665,
which closed the same for the other results of host calls.

**Proposal.** Give a borrowed container or text the owner of the object it was read from, as `LendGenericItem` does for the items of a
list, where the object is held by a `shared_ptr` or a bridge of its own. Count the instructions of `Render/hf_*` and the host
rows first; if the owner costs too much for every read, only for an object the statement is the last to hold.

**Done when.** The four templates run clean under ASan, as rows of a test in `test/public_host_object_test.cpp`.

**Outcome.** A `GenericList` or `GenericMap` that any operation of a host object returns (attribute, item, slice, call, operator,
iteration, `items()`), alone or in a `ValuesList` or `ValuesMap`, keeps the object: `LendContainers` (src/host_views.cpp) wraps its
accessor with the object as owner, as `LendGenericItem` does for the items of a list. The cost is one allocation for each container
read from a host object, two when the object lives in the library's own block (`MakeHostValue<T>(args...)`); a scalar, a string or
another host object pays for none, and the Python module's items stay as they are. Two older faults next to it are closed too: the default
`ItemAtTo` lent an item of the temporary list `Iterate` gave, and a host's callable that returned a list it read from the `GenericMap` of a
temporary object. An object that stores a list it is handed back holds itself (a cycle, as when it stores itself); a leak
there is preferred to the read of freed memory. No public signature changed: `HostResult` still points to a value of the library's, now with
the object beside it, and `host_object.h` documents the rule. A `UserCallable`, or a host object that
shows a member of another, must own or share what it reads, as before.
