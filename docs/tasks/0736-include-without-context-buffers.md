---
status: done
priority: low
area: parity
touches: [test/parity/divergences/statements.txt, docs/parity.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1252
---
# Decide two accidents of Jinja2's generated code: an include without context in a buffered body, and a name a call block reads

**Problem.** Found by the random comparison of 0729, older than it. Matching Python here pulls against rendering what the
template says.
- `{% include 'x' without context %}` in a block `set`, a `filter` block or a macro: Jinja2 compiles it to a `yield` of the
  included module's output, past the buffer of the body around it. The text comes out before the filtered or assigned
  one, and not in it; a macro that has one returns a generator, printed as `<generator object ...>`. Jinja2C++ puts it
  where the tag is, as Jinja2 does with context (`include_without_context_in_block_set`, `.._in_filter`).
- A macro kept from a call block in a block finds a name the call block also reads live; Jinja2 copied it into a Python
  local of the call block (`block_call_block_kept_macro_keeps_name_call_block_read`). 0716 lists the same for a macro of a
  child as deliberate.

**Proposal.** List all three as deliberate and say so in the documentation of the differences from Python: the first is a
defect of Jinja2, which would be reported there rather than copied.

**Done when.** The lines say `deliberate`, or the cases match.
