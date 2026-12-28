---
status: open
priority: high
area: parity
depends: [0704]
touches: [src/expression_evaluator.cpp#CallExpression, src/statements.cpp#SelfBlockCall, src/statements.cpp#SuperBlockCall]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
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
