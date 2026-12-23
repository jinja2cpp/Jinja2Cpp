---
status: open
priority: low
area: parity
depends: [0412]
touches: [src/filters.cpp, src/testers.cpp]
---
# A filter's argument expression runs once per item, or never, instead of once

**Problem.** Found by the verifier and security review of 0412 (batch 24 B). Jinja2 evaluates every argument of a
filter call once, before the filter runs. Jinja2C++ evaluates some arguments lazily, per item: `select`'s test
arguments and `map`'s keyword arguments, among others. Nothing reads a different value, so plain templates render
the same, but an argument with a side effect shows it. With a sandbox that intercepts `+` (0412), the hook is called:

| Template | Jinja2C++ | Jinja2 |
|---|---|---|
| `{{ [1,2,3]\|select('gt', 0+1)\|list }}` | 3 times | once |
| `{{ []\|select('gt', 0+1)\|list }}` | never | once |
| `{{ [1]\|map('int', default=-1)\|list }}` (unary `-`) | never | once |

A hook that refuses the operator raises in Jinja2 and not here; one that counts sees other numbers. The same holds
for a host callable or macro call inside such an argument.

**Proposal.** Evaluate the argument expressions of a filter or test call once, when the call starts, as Jinja2's
compiled code does, and hand the values to the per-item work. Check the cost on `bench/count.py` (select/map rows).
Pin it with a corpus case that counts calls of a macro or `loop.cycle`-style side effect in an argument, and a
Python module test with an intercepting sandbox.

**Done when** each argument expression of a filter or test call runs exactly once per call, the cases above match
Jinja2, and no bench row regresses past the gate.
