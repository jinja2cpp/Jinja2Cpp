---
status: open
priority: low
area: parity
depends: [0716]
touches: [src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#AddBlockAliases]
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
