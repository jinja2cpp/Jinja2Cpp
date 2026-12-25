---
status: done
priority: medium
area: robustness
depends: [0665]
touches: [src/internal_value.cpp#LendGenericItem, src/host_views.h, src/host_views.cpp, include/jinja2cpp/value.h, docs/api-2.0.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1137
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

**Decision (2026-12-24, as built).** Anchor, with a copy only where it costs no allocation. When the adapter owns its
list or map, `LendGenericItem` copies a text that fits in the value itself (`SmallString`) and gives a longer view an
object of its own that holds the owner (`ViewOwner`); a view that has one needs no second anchor from the expression
that read it (`NeedsParent`). A container nested in the params has such an adapter too, so a copy of every view would
copy a large text of the host's own data at each read and hold it to `maxSequenceSize`; the anchor does neither. The
top-level params stay borrowed with no object at all.

In a `ValuesList` or `ValuesMap` that an accessor builds, the engine cannot attach an owner to a view, so it copies the
text there (bounded by `maxSequenceSize`), and gives the owner to a nested `GenericList` or `GenericMap`, which had the
same fault. `value.h` now asks only that a view point into data that lives as long as the accessor.

Each nested container keeps the one it was read from, so a template that walks host data level by level makes a chain;
freeing it recursed, and overflowed the stack at some 100,000 levels (before this change too, for a map returned
directly). `LentItemHolder` now defers past a fixed depth, as `DestroyValueObject` does
(`ALongWalkOfNestedHostDataIsFreedWithoutDeepRecursion`).

Tests: `PublicHostObjectTest.ATextReadFromAContainerACallableMadeOutlivesIt` (narrow and wide; a heap-use-after-free
under ASan before the fix) and `ALongTextOfNestedHostDataStaysBorrowed`.
