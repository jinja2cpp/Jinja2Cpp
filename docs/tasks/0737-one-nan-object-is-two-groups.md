---
status: done
priority: low
area: parity
touches: [src/filters.cpp, test/parity/cases/filters.py]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1252
---
# `groupby` puts two items with the same NaN object in two groups

**Problem.** `{% set n = s|float %}{{ [[n], [n]]|groupby(0)|length }}` with `s = "nan"` gives 1 in Jinja2 and 2 here. Python's
`itertools.groupby` takes two keys as equal when they are one object, before it asks `==`; the engine asks `==` only, which NaN
answers false. Until 0722 the engine never ended on such a key.

**Proposal.** Decide with the rule for a set's NaN items (each NaN is an item of its own, a deliberate divergence): either list
`groupby` under it, or compare a host object's identity first, where the engine has one.

**Done when.** A corpus case holds the template above and either matches or is in `test/parity/divergences/filters.txt`.
