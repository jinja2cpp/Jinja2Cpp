---
status: open
priority: low
area: parity
depends: []
touches: [src/testers.cpp, src/filters.cpp, src/value_methods.cpp, src/expression_evaluator.cpp, test/parity/]
---
# Engine differences from Jinja2 that the module fuzzer found

**Problem.** Found by `fuzz/python/fuzz_module.py` (0746). All are in the engine, so C++ users see them too.

1. `is lower` and `is upper` are false for anything that is no string. Jinja2 asks `str(value).islower()`, so `['a'] is lower`
   is true. Pinned as `tests.lower_upper_containers`.
2. `int` of an infinite float gives the default, where Jinja2 raises `OverflowError` (a text `'inf'` gives the default in
   both). Pinned as `operators.int_filter_of_infinity`.
3. Error classes: a filter given an undefined value (`missing|filesizeformat`, a `sort(attribute=)` of an item that is not there)
   or wrong arguments (`1|reverse`, `dictsort(false, x)`) raises `TemplateRuntimeError`, where Jinja2 raises `UndefinedError` or
   `FilterArgumentError`. The parity corpus does not compare classes.
4. `'{a[0]}'.format(a=obj)` of a host object that is not subscriptable raises `KeyError`, Python `TypeError`. `IHostObject` cannot
   say whether an object has items.
5. `l.append(l[:1])` where `l` has no `append`: the engine reports the undefined callee before it evaluates the argument, Jinja2
   the argument's `TypeError`. A call of a macro that is not defined there does the same
   (`{% call %}`, or `{{ m(7|first) }}` after `m` was defined inside a `{% set %}` block).

**Proposal.** Fix 1 and 2. Decide for 3 to 5 between a fix and a documented difference.

**Done when.** The two parity lines are gone and `KNOWN` in `fuzz_module.py` has no entry for this task.
