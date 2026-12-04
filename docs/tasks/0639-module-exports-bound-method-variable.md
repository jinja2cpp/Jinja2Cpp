---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp, src/template_impl.h]
shares: [test/parity/divergences/loader.txt]
---
# A module's variable that holds a bound method is exported

**Problem.** With Jinja2 3.1.6, `{% import 'bm.j2' as m %}{{ m.f() }}` where `bm.j2` is
`{% set c = cycler(1, 2) %}{% set f = c.next %}` prints `1`, and `m.f is sameas m.f` is `True` (one stored
object). Jinja2C++ fails: `'jinja2.environment.TemplateModule object' has no attribute 'f'`; the import leaves
the variable out of the module (found by the 0625 verifier; the same on master 6109c12). Related reads that
differ as well: `c.next.__self__ is sameas c` (Python `True`) and `cycler.next is sameas cycler.next`
(the class attribute, Python `True`). Pinned by `loader.module_bound_method_variable`
(test/parity/divergences/loader.txt).

**Proposal.** Find where the module's exports skip the callable (the top-level `set` of a value that is a
Callable with `GetBoundMethod()`, likely taken for a macro or the template's own callable) and export it as
the stored value, so its reads stay one object (Callable::IsSame, docs/tasks/0625).

**Done when.** The corpus case matches Python and its divergence line is deleted.
