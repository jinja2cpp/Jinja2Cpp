---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1104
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

**As built.**
* A stored read keeps what it was read from in `BoundMethodCall::object`, its `__self__`, instead of a one-entry
  attribute map: 3 allocations per read, from 6 (`AllocationFailureTest.CyclerMethodReadAllocations`). Bench case:
  `bench/cases/cycler_methods`.
* A cycler's or joiner's method answers `__func__` with the class's function, and `__doc__` and `__module__` from it.
  `Joiner.__call__` is a class member of its own, which wins over the `f.__call__` shortcut; `cycler.__call__` stays
  the class. A plain function's repr takes `__qualname__`.
* `loop.cycle.__self__` and `loop.__call__.__self__` are the loop while its frame holds it (`IBoundReceiver::Self`).
* Deliberate differences, recorded in `divergences/tests.txt`: a LoopContext method has no `__func__`, and
  `loop.cycle.__self__` is undefined once the loop ended and nothing else kept it.
