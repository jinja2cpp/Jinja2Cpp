---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1245
priority: medium
area: robustness
depends: []
touches: [fuzz/embed_target.cpp, src/template_module.cpp, include/jinja2cpp/template.h, src/internal_value.h, src/statements.cpp, test/template_module_test.cpp]
---
# A cycler a module exports as a copy races with the module's calls

**Problem.** With `ModuleExports::Copies`, a cycler, a joiner or a kept `loop` of a module is handed to the host as a map that shares the module's
state. A thread that reads the copy's attributes while another thread calls a macro of the module that changes the object reads it without the module's lock:
ThreadSanitizer reports races, and the read can crash. `ModuleExports::Objects` reads through a view that takes the lock. Found by the verifier of 0744;
older than that change.

**Proposal.** Give the copy the values the object had when it was exported, or read through the view of the `Objects` mode. If neither, document that such a
copy must not be read while the module runs.

**Done when.** A test reads a copied cycler on one thread while another calls the module, without a report under ThreadSanitizer, or the limit is documented.

**Done.** The copy is one: `ExportCopier::CopyObject` reads the attributes when the object is exported, under the module's lock, and gives the host a map that
owns them. The same holds for an imported module and for the value of a dictsort pair, which shared a list with the module in the same way, and for a kept
`loop` in `Objects` mode. A cycler's `pos` and `current` now have their values in the copy (they were empty objects before); `next` and `reset` stay empty, as
they would change the module's cycler, not the copy. An item the host takes out of a copy no longer refers to the module, so the leak that 0744 left there is
gone too. A copy of a loop that still runs, which only a host's callable in the loop's body can make, leaves out `last`, `nextitem` or the length while the
loop has not fetched the items they need, and so does a copy of a loop left by a `break` while it ran over another `loop`, whose next step would move that
one on. A copy more than 1000 containers deep below an object fails with `RecursionLimitExceeded`. The public header changes in its comments only.
