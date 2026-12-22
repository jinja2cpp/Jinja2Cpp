---
status: open
priority: low
area: parity
depends: [0643]
touches: [src/global_functions.cpp#MakeClassMethod, src/internal_value.cpp#NoteBoundMethodRead]
shares: [test/parity/divergences/tests.txt]
---
# Leftovers of a class's method functions: `__func__`, Joiner.__call__, loop.cycle.__self__, read allocations

**Problem.** Found by the verifier of 0643 (batch 22 C). Jinja2 3.1.6 against Jinja2C++ after 0643:
* `c.next.__func__ is sameas cycler.next` is True in Python and False here (pinned `tests.class_method_func_sameas`).
* `joiner.__call__(j)` returns '' then the separator in Python; here `joiner.__call__` is the class itself (Callable's
  `f.__call__` shortcut, docs/tasks/0214), so it builds a joiner (pinned `tests.class_method_joiner_call`).
* `loop.cycle.__self__` prints `<LoopContext 1/3>` in Python and nothing here; `cycler.next.__doc__` is empty; a
  `{{ cycler.next }}` repr says `<function next ...>` where Python says `<function Cycler.next ...>`.
* A stored read of a method (`{% set f = c.next %}`) allocates 3 more times than before 0643: the one-entry `__self__`
  attribute map. A `Callable` member for the receiver would avoid them (REVIEW.md: allocation on a render path); no bench
  covers cycler, so add one with the change.

**Done when.** The pinned lines are deleted from `test/parity/divergences/tests.txt` or each remaining difference is
recorded as deliberate; a cycler method read costs no more allocations than on master before 0643.
