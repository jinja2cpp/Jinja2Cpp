---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1116
priority: low
area: parity
depends: [0412]
touches: [src/filters.cpp, src/function_base.h, src/serialize_filters.cpp, test/public_sandbox_policy_test.cpp, python/tests/test_sandbox.py]
shares: [test/parity/cases/filters.py]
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

**Result.** A probe of every builtin filter and test with a counting argument (a `cycler`'s `next()`) on inputs
that take early returns found the forwarded arguments of `select`, `reject`, `selectattr`, `rejectattr` and `map`
(per item, or never for no item), the `map(attribute=..., default=...)` arguments for an input that is not iterated,
the `default` and `base` of `int` and the `default` of `float` (read only on the fallback path), the `autospace` of
`xmlattr` (never read for an empty mapping) and `applymacro`'s arguments (not read when no macro is found). Each is
now evaluated once, before the filter's work: `ForwardedCall` (src/function_base.h) evaluates the passed-on
arguments once when one of them runs code, and the test or filter is made with the values, as for a call that
unpacks; literals and plain variables run no code and read the same value at each item, so they stay expressions
and `select('gt', 1)` or `selectattr('a', 'eq', x)` pays one node-kind check per argument (the verifier measured
+8-17% per call on such small templates before variables were exempted). `int` and `float` read their arguments
up front only when one runs code, so a plain `|int` pays a null check; `int(base=..., default=...)` evaluates them
in the order written. An argument that runs code costs a CallParams per call, and nested `map('map', ..., f())`
holds value copies at each level (charged to the render memory budget as before).
`testers.cpp` needed no change: a test evaluates its arguments once per call, and the per-item tests of `select`
now get values. Pinned by `filters.args_once_select`, `args_once_map`, `args_once_direct` (corpus),
`PublicSandboxPolicyTest.AFilterArgumentIsEvaluatedOncePerCall` (applymacro too) and two sources in the Python module's operator
interception sweep. Left as they are, under the deliberate eager filters of 0399: `[]|items` raises at once
where Python's generator raises when iterated, and `map('map', ...)` shows lists where Python shows generators.
