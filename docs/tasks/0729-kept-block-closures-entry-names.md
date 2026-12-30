---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1228
priority: low
area: parity
depends: [0716]
touches: [src/statements.cpp#EnterCapturedScope, src/statements.cpp#AddBlockAliases, src/render_context.h, src/name_resolver_resets.cpp, src/name_resolver.cpp]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept closures of a block: a name the parent reads before it stores it, and the memory of unset names

**Problem.** Two leftovers of 0716.
- `statements.extends_block_kept_macro_name_parent_reads_before_store`, found by its random comparison, older than it: a
  macro kept from a child's block reads `v`, which the child set. The parent has `{% set v %}{{ v }}{% endset %}`: a body
  that reads the name before the parent's top level stores it, so the parent binds it as undefined when it starts
  (BindUndefinedStatement). The macro finds that binding; Jinja2 reads the context, which has the child's value.
- A block whose kept macro reads many names that are not set keeps each as an entry of its copy: 1000 calls of a block
  with 1000 such names take 238 MB, 16 MB before 0703 and 93 MB when the names are set.

**Approach.** For the first, a closure of a block passes over entry bindings below its block, as the block itself does
(`PassOverEntryBindings`): the call of a kept one needs the depth of its capture below which it does so. For the second,
share the copy of the undefined names between the calls of a block.

**Done when.** The divergence line is gone, the 1000 calls take no more than with the names set, and `bench/count.py` is
flat on the block and macro rows.

**As built (2026-12-30).**
- A call of a closure of a block that has ended links to the scopes below as to a context (`ScopeView::isContextBelow`):
  a lookup that takes the link passes over the names bound at entry from there down, as the block's own did. A closure
  that the call makes or includes sees the same; one it calls back has a link of its own and does not.
- The render makes the undefined of an unset name once (`IRendererCallback::UnsetName`), and the copies share it.
- A random comparison with Python over the same shapes found two more kinds, fixed here:
  - A name that a block, or a template that extends another, stores in a branch that did not run is a local that Jinja2
    resolved as the body started, and hands to an include. An include in a kept macro of it passed over it and read what
    the context held later (`SlotName::StoresMarker`).
  - So is one that a macro in a block stores in a branch: a macro defined in it and kept read the context live.
- A macro of a child, called by the parent before and after the parent stores a name it had bound at entry, kept the
  cached lookup of the first call: a stale value in Release, a failed contract check in Debug (older than this task). The
  store forgets it (`RenderContext::ForgetEntryBinding`).
- What that comparison still reports is deliberate (0716): a name that a macro of a child reads is a local of the call.
