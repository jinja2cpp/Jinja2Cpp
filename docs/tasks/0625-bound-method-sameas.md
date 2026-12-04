---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1059
priority: low
area: parity
depends: []
touches: [src/internal_value.cpp#Callable::IsSame, src/internal_value.h#Callable, src/expression_evaluator.cpp#SubscriptExpression, src/global_functions.cpp#UtilsObjectReceiver, src/filters.cpp#GetAttributeByPath]
shares: [test/parity/divergences/tests.txt]
---
# A bound method read twice is one object (`is sameas`)

**Problem.** Python makes a new bound-method object on each attribute read, so with Jinja2 3.1.6
`{% set c = cycler(1, 2) %}{{ c.next is sameas c.next }}` and `{{ loop.cycle is sameas loop.cycle }}` are `False`
(`==` is `True`). Jinja2C++ prints `True` for both: a cycler's methods are stored once in its map (each read gives
the same callable), and `Callable::IsSame` treats two reads with the same `SetBoundMethod` object and name as one.
The same holds for a module's cycler or joiner read in another render since 0610. Pinned by
`tests.sameas_bound_method` (test/parity/divergences/tests.txt).

**Proposal.** Let `IsSame` of a bound method (one with `GetBoundMethod()`) be false between two reads: give each read
its own identity for `sameas` while `IsEqual` keeps comparing the object and the method name. A cycler's stored
`next`/`reset` then need a per-read copy, or a read-count stamp on the callable that `IsSame` compares.

**Done when.** The corpus case matches Python and its divergence line is deleted; `c.next == c.next` stays `True`.

**Done (batch 18 B).** `Callable` carries which read of a bound method a copy is (`m_read`, in the padding after
`m_kind`). `IsSame` of a bound method needs the same function, read and object; `IsEqual` compares only the object and
the name. A template's attribute or item read (`SubscriptRead`, `NoteItemRead` in `SubscriptExpression`) copies a stored bound method whose
box another value shares as a new read; a method made for the read (`loop.cycle`) is one already, and a call
(`c.next()`) reads no value, so it allocates nothing more. A module's cycler or joiner read in another render
(`BindLiveObjectMethod`) is a new read each time; the `attr` filter and `map(attribute=)` read as `x.name` does.
A module's variable that holds such a method is not exported at all: filed as 0640. Tests: `UserCallableTest.BoundMethodReadsAreNewObjects`,
`TemplateModuleTest.ObjectMethodsAreBoundInAnotherRender`, corpus case `tests.sameas_bound_method`.
