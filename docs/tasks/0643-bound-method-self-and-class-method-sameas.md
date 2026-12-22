---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1088
priority: low
area: parity
depends: [0625]
touches: [src/internal_value.cpp#Callable::IsSame, src/global_functions.cpp#UtilsObjectReceiver, src/value_methods.cpp]
shares: [test/parity/divergences/tests.txt]
---
# A bound method's `__self__` and a class's method read twice are not `sameas`

**Problem.** Found by 0640 (batch 19 A). With Jinja2 3.1.6
`{% set c = cycler(1, 2) %}[{{ c.next.__self__ is sameas c }}][{{ cycler.next is sameas cycler.next }}]`
prints `[True][True]`: `__self__` is the object the method was read from, and `cycler.next` is the class's one
function. Jinja2C++ prints `[False][False]` (master 9abdc02 and after 0640).

**Proposal.** Give a bound method's `__self__` the receiver value it holds (the object, not a copy), and make a
method read from a class object one stored callable per class and name, so Callable::IsSame (0625) finds them equal.
Pinned by `tests.sameas_bound_method_self` and `tests.sameas_class_method` (test/parity/divergences/tests.txt): delete those lines.

**Done when.** Both reads match Jinja2 3.1.6, narrow and wide.
