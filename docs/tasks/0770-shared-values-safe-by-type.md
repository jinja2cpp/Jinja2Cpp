---
status: in-progress
pr: https://github.com/jinja2cpp/jinja2cpp/pull/1260
priority: high
area: robustness
depends: [0339, 0769]
touches: [src/shared_value.h, src/shared_owner.h, src/template.cpp, src/template_impl.h, src/template_module.cpp, src/template_env.cpp, src/template_env_impl.h, src/host_call_context.cpp, src/host_call_context.h, src/internal_value.cpp, src/internal_value.h, src/statements.cpp, src/statements.h, scripts/use_count_check.py, scripts/use_count.query, scripts/preflight.sh, .github/workflows/clang-tidy.yml]
---
# Values that several owners share are safe to change by their type, not by a check at each caller

**Problem.** `IsSoleOwner` (0339) asked a `std::shared_ptr` whether it is the only owner, and the caller then wrote the
object in place. The answer holds only if nothing can make a new owner after the check, and `std::weak_ptr::lock()` can
(0769 was that bug, in the JSON view). The four callers were correct because no `weak_ptr` to their objects exists,
which nothing but reading the code showed.

**Change.** The helper, its fence and its branch for ThreadSanitizer are gone. What each use became:

| Use | Before | Now |
|---|---|---|
| Globals map (`ChangeGlobals`) | written in place after the check | `SharedValue::Edit` (`src/shared_value.h`) |
| A macro's attributes, a callable's function (`TraverseBoxed`) | read after the check | `SharedValue`, and a `ValueObject` count |
| First Load of a template (`LoadsInPlace`) | parsed into the shared object | every Load parses into a new one |
| A host call's context map (`MakeContextMap`) | the object used again after the check | only its memory, which `std::shared_ptr` gives back when no strong or weak pointer is left |

`SharedValue<T>` gives its holders a const value; the one way to change it is `Edit`, which makes the check itself and
copies when there is another holder. Its count is its own, with no weak references.

An object that was never loaded holds an empty template the environment makes once for all of them, so constructing one
allocates nothing. The list of templates kept while they load (0517, 0522) is gone: a Load parses into a template that
it owns.

**Behaviour that changes.**

- Host code that a Load calls (an autoescape selector) and that loads the same object once: the object keeps that
  inner template, which was loaded last, as `template.h` says and as two inner Loads or an assignment already did. Before,
  the outer one replaced it.
- Objects of one environment (or of none) and one character type that hold no loaded template, because they were never
  loaded or their Load failed, compare equal. Assigning one such object to another changes nothing, so host code that
  does it during a first Load does not keep that Load's result out.

**The check in CI.** `scripts/use_count_check.py` now covers the whole tree on each pull request and reports
`std::atomic_thread_fence` too. The lines in `src/` that stay, each marked with its reason, read a `std::shared_ptr`'s count, under a module's lock or as a hint, and write nothing another
owner could reach on the strength of it.

**What no C++ type rules out.** A reference kept from before `Edit`, and two threads that use one `SharedValue` object
without a lock.

**Tests.** `SharedValueTest.*`, `TemplateApiTest.NeverLoadedTemplatesAreEqual` and `SetSettingsReleasesTheOldSettings`, `CallSiteTest.KeptContextsDroppedOnAnotherThread`, the rows of
`TemplateApiTest.LoadFromTheSelectorOfTheFirstLoad`; `SharedOwnerTest.*` under ThreadSanitizer as before.

**Cost** (`bench/count.py` against c0c4e5f). `Load/plain_text`, the smallest template: +0.3% instructions. The pointer
copies and the lookup of the shared empty template cost about what constructing an implementation did. A macro's callable
is 32 bytes smaller, as it has no control block.

**Done when.** These pass, also under the sanitizers, and no row of the instruction gate fails.
