---
status: done
priority: medium
area: robustness
depends: []
touches: [src/internal_value.cpp#UserCallableBody, include/jinja2cpp/value.h#UserCallable, include/jinja2cpp/sandbox_policy.h]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1114
---
# A host callable that returns a string_view into its own arguments is a use after free

**Problem.** Found by the verifier of 0412 (batch 24 B), outside that diff. A `UserCallable` that returns a
`std::string_view` (or a `Value` holding one) into one of its own parameters, for example the last part of a string
argument, leaves the view pointing into a temporary the engine frees when the call returns: ASan reports a
heap-use-after-free in `OutStream` for `{{ last(s ~ s) }}` with such a callable. `ISandboxPolicy::CallOperator` (0412)
gets its operands the same way and inherits the hazard.

REVIEW.md ranks memory corruption reachable from template text as P0 when the host code is ordinary; here the host
must return a view into what it was lent, which the API does not forbid in writing.

**Proposal.** Either copy a string view a host callable returns into an owned string at the call boundary
(`Value2IntValue` of a result) when it points into the call's own arguments or always, measured on the callable
bench rows; or document in user_callable.h and sandbox_policy.h that a returned view must outlive the call and add
a debug-mode check. Copying is the safe default; decide with the cost numbers.

**Done when** an ASan test of a callable returning a view into its argument passes, and the contract is written in
the public headers.

**Decision (2026-12-23, as built).** Copy. `UserCallableBody` owns the text of a `std::string_view` or
`std::wstring_view` a host's call returns, alone or anywhere in a `ValuesList` or `ValuesMap` it built (an iterative
walk, no stack per level), before the result is converted. That covers host callables, filters and tests, host-object
calls and the sandbox policy's `CallOperator` and `Format`, which all go through it. Only a result that holds a view
pays (one string copy); a result that is no list or map allocates nothing more. A returned `GenericList` or
`GenericMap` is reflected host data and stays borrowed, as before: the contract in `value.h` (`UserCallable`) says it
must not refer to the arguments. Not chosen: copying only views into the call's own arguments, which would mean
tracking every buffer the arguments lent, nested ones included, for the same copy. Tests:
`UserCallableTestSingle.ReturnedViewIntoOwnArgument` (narrow, wide, nested list and map) and
`PublicSandboxPolicyTest.AViewIntoAnOperandOutlivesTheCall`, both a heap-use-after-free under ASan before the fix.
