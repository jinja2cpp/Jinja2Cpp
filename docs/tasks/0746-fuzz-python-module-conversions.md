---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1246
priority: medium
area: robustness
depends: [0744]
touches: [fuzz/python/, .github/workflows/fuzz.yml, python/src/adapters.cpp]
---
# Fuzz the Python module's conversion of Python objects

**Problem.** The Python module turns arbitrary Python objects into values and back: subclasses of `str`, `int`, `dict` and `list`, objects whose `__getattr__`, `__len__`, `__iter__` or
`__eq__` raise or change the container, generators, recursive containers. No fuzz target reaches `python/src` (0744's map); its tests are the upstream suite and hand-written cases.
libFuzzer does not fit well, as the interpreter would have to run inside the target.

**Proposal.** A script instead of a libFuzzer target: random object graphs from a fixed seed, some of whose methods raise or change what is being read, rendered with templates of
`fuzz/generate_templates.py` by Jinja2 and by the module built with ASan and UBSan, and compared: same output or same error class, no reference count left over.

**Done when.** It runs nightly for a fixed number of cases with a seed it prints, and what it finds is fixed or filed.

## Result

`fuzz/python/fuzz_module.py` and the `python` job of `fuzz.yml`. About 50,000 cases under ASan and UBSan gave no crash and no
reference left over. Found and fixed: `__html__` was looked up with `PyObject_HasAttrString`, which swallows every
exception of a `__getattr__`, a `KeyboardInterrupt` included. The other differences are filed (0755, 0756), fixed
elsewhere (0752) or documented.
