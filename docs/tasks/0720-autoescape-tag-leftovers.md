---
status: open
priority: medium
area: parity
depends: [0717]
touches: [src/statements.cpp#AutoescapeStatement, src/statements.cpp#CaptureClosures]
shares: [test/parity/cases/autoescape.py, test/parity/divergences/autoescape.txt]
---
# `{% autoescape %}`: a name of an ended body, and a body left by `break`

**Problem.** Found while checking 0717, older than it. Both need a template that does it, data alone cannot reach them.
- `kept_macro_autoescape_name_of_ended_body`: a macro kept past an `{% autoescape on %}` body, with an
  `{% autoescape on %}` of its own, is called from the next such body. `on` reads as undefined in it, as every name an
  ended body bound does (0675, deliberate for output), so the setting is off and the macro writes its variables
  unescaped, also with `Settings::autoescape` on. Jinja2 reads what the next body bound. The other way round Jinja2
  fails or prints its `missing` sentinel; here escaping is lost silently.
- `setting_after_break_in_autoescape_block`: Jinja2 restores the setting at the end of the body, which a `break`,
  `continue` or `StopIteration` never reaches, so the rest of the template runs with the body's. It decides whether a
  macro's result or a `join` is Markup from there on. Here it ends with the body.

**Approach.** For the first, take a name that an ended frame reset as an error, or as "escape", in the value of
`{% autoescape %}`: escaping too much is safe. For the second, compare what Jinja2 does for each of the three ways out;
restoring is the safer behaviour when the body turns escaping off, so a deliberate divergence is likely right.

**Done when.** The first case escapes and the second matches or is listed as deliberate.
