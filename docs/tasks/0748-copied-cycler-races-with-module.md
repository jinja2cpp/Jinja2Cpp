---
status: open
priority: medium
area: robustness
depends: []
touches: [src/template_module.cpp, include/jinja2cpp/template.h]
---
# A cycler a module exports as a copy races with the module's calls

**Problem.** With `ModuleExports::Copies`, a cycler, a joiner or a kept `loop` of a module is handed to the host as a map that shares the module's
state. A thread that reads the copy's attributes while another thread calls a macro of the module that changes the object reads it without the module's lock:
ThreadSanitizer reports races, and the read can crash. `ModuleExports::Objects` reads through a view that takes the lock. Found by the verifier of 0744;
older than that change.

**Proposal.** Give the copy the values the object had when it was exported, or read through the view of the `Objects` mode. If neither, document that such a
copy must not be read while the module runs.

**Done when.** A test reads a copied cycler on one thread while another calls the module, without a report under ThreadSanitizer, or the limit is documented.
