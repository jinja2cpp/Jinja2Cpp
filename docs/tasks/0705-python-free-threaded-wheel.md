---
status: open
priority: low
area: build
depends: [0356]
touches: [python/, pyproject.toml, .github/workflows/python-wheels.yml, .github/workflows/python.yml]
---
# Python module: free-threaded (cp314t) wheel after a TSan run

**Problem.** 0356 builds one `cp312-abi3` wheel per platform and records that there is no free-threaded wheel:
the module does not declare `Py_MOD_GIL_NOT_USED`, so importing it into a free-threaded interpreter turns the GIL
back on, and no run has shown that the adapters (which use `PyDict_GetItemRef` and critical sections) are safe
without it.

**Proposal.** Run the module's pytest suite on a free-threaded CPython 3.14 build with ThreadSanitizer (a CI-python
job next to the ASan one). If it is clean, declare `Py_MOD_GIL_NOT_USED` (nanobind `nb::mod_gil_not_used()`),
add `cp314t` (non-abi3, so `wheel.py-api` is set per build) to the wheel matrix and to the smoke test.

**Done when.** Either the TSan run is clean and the `cp314t` wheels build and pass the smoke test on every platform,
or the findings are filed and this task records why the module stays GIL-bound. Not blocking 2.0 (PyPI publication
follows the tag; docs/release-2.0.md section 5).
