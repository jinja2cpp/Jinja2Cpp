---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1211
priority: medium
area: parity
depends: [0717]
touches: [src/statements.cpp#AutoescapeStatement, src/statements.cpp#CaptureClosures]
shares: [test/parity/cases/autoescape.py, test/parity/divergences/autoescape.txt]
---
# `{% autoescape %}`: a name of an ended body, and a body left by `break`

**Problem.** Found while checking 0717, older than it. All need a template that does it, data alone cannot reach them.
- `kept_macro_autoescape_name_of_ended_body`: a macro kept past an `{% autoescape on %}` body, with an
  `{% autoescape on %}` of its own, is called from the next such body. `on` reads as undefined in it, as every name an
  ended body bound does (0675, deliberate for output), so the setting is off and the macro writes its variables
  unescaped, also with `Settings::autoescape` on. Jinja2 reads what the next body bound. The other way round Jinja2
  fails or prints its `missing` sentinel; here escaping is lost silently.
- `setting_after_break_in_autoescape_block`: Jinja2 restores the setting at the end of the body, which a `break`,
  `continue` or `StopIteration` never reaches, so the rest of the template runs with the body's. It decides whether a
  macro's result or a `join` is Markup from there on. Here it ends with the body.
- `filter_read_ahead_under_macro_autoescape`: a macro that reads `loop.length` under an `{% autoescape %}` of its own runs
  the loop's filter with that setting in Jinja2, as the template has one. A loop in a block runs on a context of the
  block's here, which keeps its own. The filter writes no output; what it calls Markup in a test differs.

**Approach.** For the first, take a name that an ended frame reset as an error, or as "escape", in the value of
`{% autoescape %}`: escaping too much is safe. For the second, compare what Jinja2 does for each of the three ways out;
restoring is the safer behaviour when the body turns escaping off, so a deliberate divergence is likely right. For the
third, LoopState would need the context that reads it (PeekNow has none).

**Done when.** The first case escapes and the others match or are listed as deliberate.

**As built (2026-12-29).** The undefined value of a name that an ended frame reset is marked (`UndefinedInfo::isReset`),
and an `{% autoescape %}` whose value is false and whose tag reads such a name escapes. That covers a `with` or loop
target too, where Jinja2 escapes because its `missing` sentinel is true, and the engine did not. For a name the body only
read, from the context, the value there decides: an undefined or false one does not escape, as in Jinja2.

It escapes more than Jinja2, always deliberately, where the text would be let through on the word of a value that is
gone: a tag that computes with the name (`not name`, `name == 1`), a name the body bound, also when a later run has bound it
as false, and a name that is only read where the context holds it as true and Jinja2 finds it undefined. A name copied out of the tag first
(`{% set e = not name %}{% autoescape e %}`) is not covered: `e` is a value of its own.
The setting after a `break` and the filter read ahead are listed as deliberate.
