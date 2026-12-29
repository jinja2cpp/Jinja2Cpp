---
status: open
priority: high
area: robustness
depends: []
touches: [src/public_host_object.cpp, src/statements.cpp#AssignTo, src/expression_evaluator.cpp#SubscriptExpression, include/jinja2cpp/host_object.h]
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
