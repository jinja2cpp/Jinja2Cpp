---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1037
priority: low
area: parity
depends: [0594]
touches: [src/internal_value.cpp#GenericMapAdapter, src/internal_value.cpp#ListAdapter, test/template_module_test.cpp, test/borrowed_cells_test.cpp, test/user_callable_test.cpp]
shares: [python/tests/test_module.py, docs/python.md]
---
# A module object's method read in another render prints empty, and a cycler's items is a list

**Problem.** Since 0594 a module's namespace, cycler or joiner passed to another render is that object there. Two reads
still differ from Jinja2 3.1.6, with `m = Template("{% set c = cycler(1, 2) %}{% set j = joiner('-') %}").make_module()`:

| template, `c=m.c`, `k=m.j` | Jinja2 | Jinja2C++ |
|---|---|---|
| `{{ c.reset }}` | `<bound method Cycler.reset of <jinja2.utils.Cycler object at 0x...>>` | empty |
| `{{ c.next }}`, `{{ k.__call__ }}` | the bound method | empty |
| `{{ c.items }}` | `(1, 2)` | `[1, 2]` |

The module's view (`ModuleObjectView`) copies each attribute for the host: a method becomes a host callable, which
prints empty in the other render, and the cycler's tuple of items becomes a list. In the module's own render both print as
Jinja2's.

**Proposal.** Let the copy of a method of a live object keep its bound-method name (as `SetBoundMethod` does for
`loop.__call__`), and the cycler's `items` a tuple, in Objects mode.

**Done when.** A `python/tests/test_module.py` row renders the three templates above as Jinja2 does (addresses
normalised), and the docs/python.md sentence naming 0610 is gone.

**Resolution.** In `src/internal_value.cpp`: the host's view of a live cycler or joiner (GenericMapAdapter) binds a
method it reads (`next`, `reset`, `__call__`) to the object again, on the cell path too; and a host `GenericList` that
`IsTuple()` is a tuple in a render, as a param and as a global (`ListAdapter::CreateAdapter`, `LendHeldItem`), as the
public docs of `IsTuple` promise. Two older unit rows that printed a host tuple as a list now print Python's tuple.
Left as is: a cycler's `items` read twice in another render is two equal tuples (`is sameas` false), a copy per read.
