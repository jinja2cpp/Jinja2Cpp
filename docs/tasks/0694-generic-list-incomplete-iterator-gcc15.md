---
status: open
priority: medium
area: api
touches: [include/jinja2cpp/generic_list.h, test/allocation_failure_test.cpp]
---
# `GenericList::begin()` with an incomplete iterator breaks nlohmann's range probing under GCC 15

**Problem.** Found by the first `gcc-15` CI rows (0681). In `test/allocation_failure_test.cpp`, `doc == base` for two
`nlohmann::json` values failed to compile with GCC 15.2: while it weighs a conversion to `jinja2::GenericList`,
nlohmann's `is_range<GenericList>` asks `std::begin`/`std::end`, whose `decltype(__cont.begin())` needs
`GenericList::iterator`, and `jinja2::detail::GenericListIterator` is only forward-declared in `generic_list.h:242` in
that translation unit (`invalid use of incomplete type`). GCC 12 and 14 accepted it. The test now compares the two
documents as text, so CI is green; a consumer that includes the Jinja2C++ headers and nlohmann's `json.hpp` and
compares two `json` values could hit the same error.

**Proposal.** Reproduce in a small consumer (`value.h` plus `nlohmann/json.hpp`, `a == b`) with GCC 15. Make the
iterator complete where `begin()`/`end()` are declared, or constrain `GenericList`'s begin/end so range probing
cannot see them while the iterator is incomplete. A header change: needs a task decision (C++17 floor, ABI).
Then put the `==` back in the test.

**Done when.** A consumer comparing two `nlohmann::json` values with Jinja2C++'s headers included compiles with GCC 15.
