---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1146
priority: low
area: api
depends: [0358]
touches: [src/template_parser.h, src/prompt_fragments.cpp, src/prompt_fragments.h, include/jinja2cpp/template_env.h, include/jinja2cpp/prompt.h]
---
# Warn about a special token fragment written next to `{{ }}` in prompt mode

Filed by the 0358/0359 plan (Ruslan 2026-11-05).

**Problem.** The prompt mode guarantee (docs/cpp-only-filters.md) leaves one hole: template
text or a literal that ends with a proper prefix of a special right before `{{ }}`, or starts with
a proper suffix right after it (`<|{{ role }}|>`), can form a special with a clean value, as
`<scr{{ x }}` does in HTML.

**Proposal.** In prompt mode, a load-time check of the text around each expression against the
environment's patterns: a warning first (through the error handler or a load diagnostic), an error
under an option.

**Done when.** Load tests show `<|{{ role }}|>` is reported and `<|im_start|>{{ role }}` is not.

**Progress (2026-12-25).** Ruslan chose the setting before the freeze: `Settings::promptFragments`, `Off` (default) or
`Error`. There is no warning: the public API has no channel for one, and the enum is append-only, so a warning can follow with
its channel. Only a fragment with text on both sides of the value is reported, as the edge separators of `neutralize` already
break a special that a value starts or ends; a tag is reported from its start alone. What the check does not see is listed
in docs/cpp-only-filters.md, "Prompt escaping mode".
