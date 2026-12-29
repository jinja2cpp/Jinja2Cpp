---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1206
priority: high
area: parity
depends: [0704]
touches: [src/expression_evaluator.cpp#CallExpression, src/statements.cpp#SelfBlockCall, src/statements.cpp#SuperBlockCall, src/render_context.h]
shares: [test/parity/cases/autoescape.py, test/parity/divergences/statements.txt]
---
# A kept block reference is Markup under the caller's autoescape, not its own template's

**Problem.** Found by the security review of 0704, older than it for `super`. Jinja2's BlockReference gives Markup when
the `eval_ctx` of the context it belongs to escapes, here the setting of the caller decides. A template compiled without
autoescape that keeps a `super` (or `self.b`, `self.b.super`) hands it to one that calls it under
`{% autoescape true %}`: the block wrote its variables unescaped and the result is taken as safe:

    main: {% autoescape true %}{% set v = '<x>' %}{% set ns = namespace() %}{% include 'c' %}{{ ns.s() }}{% endautoescape %}
    c:    {% extends 'p' %}{% block b %}{% set ns.s = super %}{% endblock %}
    p:    {% block b %}<p>{{ v }}</p>{% endblock %}

prints `<p><x></p>`; Jinja2 `&lt;p&gt;&lt;x&gt;&lt;/p&gt;`. It takes templates of different escape modes, so data alone
cannot reach it. Pinned by `statements.super_kept_past_block_called_under_autoescape`.

**Approach.** Where a macro's result is marked (`SetMarkup(values.IsAutoescape())`, and the paths that write it to the
output directly), ask a block reference for the runtime setting of its home: that of the home context while it runs, the
template's own once it has ended. Check `autoescape` toggled around the call in the same template and in an include, the
module API and `{% call %}`, with every pair of settings.

**Done when.** The divergence line is gone and a matrix of the settings of the caller, the block's template and the
block matches Python for `self.b`, `super` and `self.b.super`.

**As built (2026-12-28).** A closure's site keeps which EvalContext it was made under and its template's own setting
(`EvalContextRef`). An include, an import and a call of another template's closure put the EvalContext they leave on a
list on the C++ stack (`WaitingEvalContext`), so that the setting in force there is found even when a block nested in the
closure's home set it. `ResultIsMarkup` asks that for a block's reference and the caller for a macro. The bodies of kept
macros, `self.b` and super() run under it too: a `{% set %}` block or `join` in one was Markup by the caller's setting,
which let a variable through unescaped the same way. 508 of 14000 random template sets of mixed settings differed from
Python before, 196 of them escaping less; none do now. A closure of the caller that a kept macro calls back switches to
the caller's EvalContext again, as both run on one context. With such calls added to the generator, the 7 of 12000 sets
that differ are all the last kind of 0716, none escaping less. A loop's filter that a macro
of another template runs by reading ahead (`loop.length`) runs under the loop's settings (`EvalContextScope`); that
corrected `~` in such a filter, which took the macro's before too. A `self` or super() takes the
EvalContext from its template's frame, not from the context it is homed at, which may be running a macro of another
template that called back into this one.

Left: a call block of the caller that a kept macro calls back finds the other template's `self` (0716), whose block is
now taken by that block's own setting: where that turns escaping off, a stored result is raw that was escaped before.
What `{% autoescape %}` itself does with a name of an ended body or a `break`, and a filter read ahead under the reading
macro's own setting, is 0724.
