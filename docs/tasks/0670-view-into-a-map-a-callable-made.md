---
status: open
priority: medium
area: robustness
depends: [0665]
touches: [src/internal_value.cpp#LendGenericItem, include/jinja2cpp/value.h]
---
# A string view read from a map a callable made can outlive the map

**Problem.** Found by the verifier of 0665, outside that diff. An `IMapItemAccessor` that owns its text and returns
`std::string_view`s into it follows the usual advice, but when a host callable makes the map, the engine may free it
while a value read from it is in use. With `Find("n")` returning a view into the accessor's own 40-character
`std::string` and `make` returning `GenericMap(std::make_shared<OwnMap>())`:

```jinja2
{{ [make()]|map(attribute='n')|list }}
```

ASan reports a heap-use-after-free in `ValueRendererBase<char>::AppendString`, freed by `~OwnMap`. `{% set v = make().n %}`
did not fault. `LendGenericItem` gives a nested `GenericList` or `GenericMap` the owner of the map it came from, but a
string view gets none. An item of a `GenericList` a callable made is likely the same.

**Proposal.** Where the adapter owns its map or list (not a borrowed param or global), anchor a string view to the owner, or
copy it; measure both with `bench/count.py --data reflect`, as params and globals must stay borrowed. Then drop the
sentence in `value.h` that puts the burden on the host.

**Done when** an ASan test of the template above, and of its list twin, passes, narrow and wide, with no reflect row over
the instruction gate.
