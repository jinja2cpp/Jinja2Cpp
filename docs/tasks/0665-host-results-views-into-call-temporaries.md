---
status: done
priority: medium
area: robustness
depends: [0661]
touches: [src/host_views.h, src/host_views.cpp, src/internal_value.cpp#UserCallableBody, src/public_sandbox_policy.cpp#NativeAttribute, src/public_host_object.cpp, include/jinja2cpp/sandbox_policy.h, include/jinja2cpp/host_object.h, include/jinja2cpp/generic_list.h, include/jinja2cpp/value.h]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1125
---
# Other host results can still be string views into the call's temporaries

**Problem.** Found by the verifier of 0661 (PR for 0661/0662), outside that diff. 0661 copies the string views a host
callable, filter, test, host-object call or sandbox `CallOperator`/`Format` returns. The other places where host code
hands a `Value` back to the engine still keep a returned view as a view, and the argument it points into is a
temporary of the call. Each was reproduced as an ASan heap-use-after-free (or stack-use-after-return) with host code
that returns a view into its argument:

| Host method | View into | Template |
|---|---|---|
| `ISandboxPolicy::NativeAttribute` (`public_sandbox_policy.cpp`, `SandboxPolicyBridge::NativeAttribute`) | `obj` / `name` | `{{ (s ~ s).foo }}`, `{{ s.foo }}` |
| `IHostObject::Operate` (`public_host_object.cpp`) | `other` | `{{ obj + (s ~ s) }}` |
| `IHostObject::GetItem` (the default `GetItemTo` passes a temporary `Value(std::string(key))`) | `key` | `{{ obj[s ~ s] }}`, `{% set v = obj["k" * 40] %}{{ v }}` |
| `IHostObject::GetSlice` | `start` | `{{ obj[(s ~ s):] }}` |
| `IHostObject::GetAttr` (`HostResult::Set(Value)` keeps the view) | `name` | `{{ obj["attr" ~ s] }}` |
| `IMapItemAccessor::GetValueByName` of a reflected map | `name` | `{{ m["n" ~ s] }}` |

`sandbox_policy.h` says `NativeAttribute` gets `obj` "as a host callable gets it", and the callable contract (0661)
now promises that a returned view is copied, so a host can reasonably expect the same here. Host code must return a
view to trigger it, hence medium, not P0.

**Proposal.** Apply 0661's rule at each boundary: copy a top-level `std::string_view`/`std::wstring_view` (and views in
a `ValuesList`/`ValuesMap` the host built) in `SandboxPolicyBridge::NativeAttribute`, `EngineBridge::ToEngine` /
`HostResult::Set(Value)` and the host-object operator, item and slice paths; measure the reflected-map read rows with
`bench/count.py` before deciding whether `GetValueByName` copies too or documents that a returned view must not point
into `name`. Write the rule in `host_object.h`, `sandbox_policy.h` and `generic_list.h`/`value.h` for accessors.

**Done when** an ASan test per row above passes (narrow and wide where the path has both), and each public header
states what a returned view may point into.

**Decision (2026-12-23, as built).** Two rules, in `src/host_views.h`, which 0661's callable path now uses too.

1. *Copy every view* where the result belongs to one call: `ISandboxPolicy::NativeAttribute` and everything an
   `IHostObject` returns (`GetAttr`, `GetItem`, `GetSlice`, `Operate`, `ItemAtTo`, `ToInt`, `ToFloat`, and
   `HostResult::Set(Value)`). `HostResult::SetString` already copied, and the object may itself be a temporary of
   the expression, so a view into the object was no safer than one into the argument. `maxSequenceSize` bounds each copy,
   here and in rule 2.
2. *Copy only a view into the name asked for* where an `IMapItemAccessor` answers a read. Reflected strings are read
   through this path and must stay borrowed; whether the view lies inside the name's characters is two pointer
   comparisons. The headers say a view must not point into the name, as a `GenericMap` read from C++ does not copy it.

Found on the way and fixed with the same helpers, each a use after free or a stale view: the default
`IMapItemAccessor::Find` (over the 1.x pair) and `GetItems`, and a host object's `GenericMap::Find` and `GetItems`, which
make the key themselves; params given as a `GenericMap`, whose names move into the render; and the arguments a host
passes to a lent macro, which a `namespace` can keep past the call.

Tests, each a heap-use-after-free under ASan before the fix: `PublicHostObjectTest.AViewIntoAnArgumentOutlivesTheCall`,
`AMapsViewIntoTheNameOutlivesTheRead`, `ALentMacroKeepsATextTheHostLentAsAView`,
`TheCopyOfAReturnedViewRespectsTheSequenceLimit`, and
`PublicSandboxPolicyTest.AViewIntoTheObjectOrTheNameOutlivesTheAttributeRead`.
