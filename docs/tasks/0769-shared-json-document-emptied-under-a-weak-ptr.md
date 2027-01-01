---
status: in-progress
pr: https://github.com/jinja2cpp/jinja2cpp/pull/1258
priority: high
area: robustness
depends: [0487]
touches: [include/jinja2cpp/json_adapter.h, include/jinja2cpp/reflected_value.h, bindings/nlohmann_json/include/jinja2cpp/binding/nlohmann_json.h, test/allocation_failure_test.cpp, test/binding/nlohmann_json_binding_test.cpp, docs/api-2.0.md, MIGRATION.md]
---
# A shared JSON document is emptied while a `weak_ptr` can still reach it

**Problem.** `Reflect(std::shared_ptr<Json>)` with a binding that has `JsonTraits::Release` (nlohmann) emptied the
document when the view dropped the last reference (0487): it checked `use_count() == 1`, then called `Release`. The
count says nothing about a `std::weak_ptr`. A host cache that keeps one can `lock()` it on another thread after the
check, and then reads a document that is being emptied, or keeps an empty one. The acquire fence of 0339 orders what
earlier owners did; it does not stop a new one. `json_adapter.h` told the host not to do that, in the notes for
authors of `JsonTraits`, and nothing detected it.

Reproduced on 7cb0000 with GCC 13: one thread locks the `weak_ptr` while the other drops the last `Value` of a
200-item list. In 42,521 of 100,000 rounds the locked document had lost items. ThreadSanitizer reports the race
between the reader and `Release`.

**Why not a better check.** `std::shared_ptr` has no operation that claims the last reference and shuts out
`weak_ptr::lock()`, other than dropping it, after which the document is destroyed. The pointer's deleter is the one
place that runs when no pointer can reach the document any more, and the host sets it.

**Change.** The view never empties a shared document; it drops its reference, as any other owner does. It still empties
what it owns alone: a document moved in, and the copy it makes of a non-const lvalue.

- Given up: when memory runs out while the last reference to a shared `nlohmann::json` drops, nlohmann's destructor
  ends the process, as it does when the host drops that reference itself. This includes a `Reflect` that fails for
  lack of memory while it holds the only reference, and a view a host callable returns to a render. A host that needs the protection calls
  `Release` in the pointer's deleter; `json_adapter.h` shows how, and `jinja2cpp_alloc_tests` covers it.
- Gained besides: a pointer that does not own the document (an aliasing one, a no-op deleter) no longer empties
  it, and `Reflect` of a shared document makes one allocation fewer.

**Tests.** `NlohmannJsonOwnershipTest`: `LastViewLeavesTheSharedDocumentWhole`,
`LastViewLeavesADocumentOwnedElsewhereWhole`, `WeakPtrLockedWhileTheLastViewDrops`.

**Done when.** These pass, also under ThreadSanitizer, and the docs no longer ask the host to avoid `lock()`.
