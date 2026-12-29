---
status: open
priority: low
area: parity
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
