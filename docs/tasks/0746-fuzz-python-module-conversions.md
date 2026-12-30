---
status: open
priority: medium
area: robustness
depends: [0744]
touches: [fuzz/python/, .github/workflows/fuzz.yml]
---
# Fuzz the Python module's conversion of Python objects

**Problem.** The Python module turns arbitrary Python objects into values and back: subclasses of `str`, `int`, `dict` and `list`, objects whose `__getattr__`, `__len__`, `__iter__` or
`__eq__` raise or change the container, generators, recursive containers. No fuzz target reaches `python/src` (0744's map); its tests are the upstream suite and hand-written cases.
libFuzzer does not fit well, as the interpreter would have to run inside the target.

**Proposal.** A script instead of a libFuzzer target: random object graphs from a fixed seed, some of whose methods raise or change what is being read, rendered with templates of
`fuzz/generate_templates.py` by Jinja2 and by the module built with ASan and UBSan, and compared: same output or same error class, no reference count left over.

**Done when.** It runs nightly for a fixed number of cases with a seed it prints, and what it finds is fixed or filed.
