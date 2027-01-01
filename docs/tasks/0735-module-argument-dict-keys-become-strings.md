---
status: done
priority: low
area: parity
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1226
depends: []
touches: [python/src/template_module.cpp]
shares: [python/tests/test_module.py]
---
# A dict given to a module macro gets its keys turned into strings

**Problem.** `ModuleParams` copies a dict key by its `str()`:

```python
mod = env.from_string("{% macro echo(x) %}{{ x }}{% endmacro %}").module
mod.echo({(1, 2): 3, 4: 5})
```

Jinja2 prints `{(1, 2): 3, 4: 5}`, the module `{'(1, 2)': 3, '4': 5}`. Older than 0721, which made tuple values
stay tuples. Found by its verifier.

**Done when.** The keys keep their types, with a row in `python/tests/test_module.py`.

**Result (2026-12-30).** A dict with a key that is not exactly a `str` is no longer copied to a `ValuesMap`: it goes in
as itself, as a tuple does, in a macro call and in `make_module(vars)`. The keys keep their types, and a macro that
changes such a dict changes the caller's, as in Jinja2. A dict with `str` keys only is still copied.
