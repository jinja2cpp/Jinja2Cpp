---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1218
priority: low
area: parity
depends: []
touches: [src/template_module.cpp, python/src/template_module.cpp]
shares: [python/tests/test_values.py]
---
# A Python tuple given to a macro of a module object prints as a list

**Problem.** A tuple of the host passed by a template to a macro of a module that the render got as a variable reaches the
macro as a list:

```python
mod = env.from_string("{% macro echo(x) %}{{ x }}{% endmacro %}").module
env.from_string("{{ m.echo(p) }}").render(m=mod, p=(1, 2))
```

Jinja2 prints `(1, 2)`, the Python module `[1, 2]`; also inside a list or a dict (`m.echo([p])`), and in what the macro stores.
A tuple the template prints or loops over itself is right. Found by the security review of 0713; the walk of 0713 has no
part in it, a plain variable shows it.

**Done when.** The rows above render as in Jinja2, with a test in `python/tests/test_values.py`.

**Result (2026-12-29).** `ModuleParams` no longer copies a tuple: it goes in as itself, as a tuple subclass already did,
so the macro gets a tuple. Nothing walks it, so a tuple nested past the copy's depth no longer raises `RecursionError`
(Jinja2 does not either).
