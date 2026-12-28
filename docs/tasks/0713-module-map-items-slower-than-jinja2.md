---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1205
priority: medium
area: perf
depends: []
touches: [python/src/, src/statements.cpp, src/internal_value.cpp, src/internal_value.h, src/public_host_object.cpp, src/host_object.h]
---
# The Python module is slower than Jinja2 on `minijinja_map_items`

**Problem.** 0248's performance gate says the module beats Python Jinja2 on Load and Render for
every bench case. `docs/comparison.md` shows it does not on `minijinja_map_items`: 0.46x at
`d1ec9d946` and 0.39x in the refresh on `ae9f88b86` (#1185). The C++ engine is at about Python's speed
or better on the same case (0673), so the cost is likely in the crossing of the host dicts. The 2.0
launch quotes the module's speed (0623). Found by 0623.

**Proposal.** Profile the case in the module, cut the crossing cost, or record with Ruslan why the gate
does not hold here.

**Done when.** The module's ratio for the case is above 1.00 in the comparison run, or the exception is
recorded in `docs/python.md`.

**Result (2026-12-28).** The case runs at 1.2x to 1.3x of Jinja2 through the module, from 0.39x to 0.44x on the same machine;
the walk took 4,140 instructions an item and takes about 1,750. Each pair of `d.items()` was a host object of its own (an
allocation), then a list of the engine, then two names. Now:

- `for k, v in ...` over an iterator of the host reads a host tuple of two where it is (`UnpackHostPair`, in the pair walk
  of 0673), when the body cannot reach `loop`. Any other item is unpacked as before (`PairStep::Item`).
- `a, b = x` of a host list or tuple of two, everywhere else, reads the two items with no list made (`UnpackPair`).
- The module's iterator keeps one object for the tuples of a walk (`HeldTuple`) and fills it again while nobody else holds
  it; the first pair the template keeps ends that. It carries the tuple through `IMapItemAccessor::AsHostObject`, which the
  engine reads from any accessor, though the header says only the library's own overrides it.

The item is held while the body runs, as a C++ host's items may borrow from it. The same for a temporary object outside a loop
is older and is 0723. No public header changed. The other pair walks are 0722.
