---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1066
priority: low
area: parity
depends: [0626]
touches: [src/statements.cpp#BlockStatement::Render, src/statements.cpp#BlockStatement::RenderBody]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A macro in an unscoped block inside a top-level scoped block reads the top level live

**Problem.** Found by 0626 (batch 18 A). Jinja2 calls an unscoped block in a scoped block's body with that block's
derived context, so a macro defined in the inner block and called after the scoped block's call reads the names of the
top level as they were when the call ran. The engine's inner block (made at the template's top level, not marked
derived: `InDerivedBlock` is false at the top level) lets its closures read the top level live, so a `{% set t = 2 %}`
after the block shows in the macro: `<[1]2>` where Jinja2 prints `<[1]1>`. One corpus line pins it:

```jinja
{% set ns = namespace(f=none, s=none) %}{% set t = 1 %}{% block b3 scoped %}{% set ns.s = self.b0 %}{% block b0 %}{% macro m() %}<{{ self.b3() }}{{ t }}>{% endmacro %}{% set ns.f = m %}[{{ t }}]{% endblock %}{% endblock %}{% set t = 2 %}|{{ ns.f() }}|{{ ns.s() }}|{{ self.b0() }}
```

`stored_self_of_top_level_scoped_block_re_entered_by_macro` in test/parity/divergences/statements.txt. The `self` such
a macro reads is already the derived one (0626); only its other names are live. A macro defined directly in the scoped
block's body reads the snapshot (BlockStatement::RenderBody copies from DerivedCopyFrom when the context owns the derived
captures).

The same holds for a macro defined in a scoped block of an included template: it reads the include's top level live
(the verifier of 0626 saw `3` where Jinja2 prints `1`, master the same), with no corpus line yet: add one with the fix.

**Proposal.** Let the inner block's end copy the top level for its closures when it runs in the body of a scoped block
called at the top level, as the scoped block's own body does (RenderBody's `blockEnd`, `OwnsDerivedCaptures`): mark the
inner block's context as seeing the scoped call's derived context, without changing which scopes its lookups see.

**Done when.** The line is gone from test/parity/divergences/statements.txt, narrow and wide, and the 0596, 0607 and
0626 corpus cases still match.

**Result (batch 19 A).** The inner block is not at the top level in the engine's terms: in a scoped block's body
`InDerivedBlock` holds, so the inner block reads `self` from the scoped call (`SetSelfOf`). Its end copied the scopes
from the template's top level up, without the top level itself, so its macros read that live. `BlockStatement::RenderBody`
now copies from `DerivedCopyFrom` for a block that reads the scoped call's `self` (`ReadsSelfOfParent`), as the scoped
block's own body does. The divergence line is deleted; new corpus cases match Jinja2 3.1.6:
`macro_in_unscoped_block_of_scoped_block_of_include`, `macro_in_scoped_block_of_include`,
`macro_in_unscoped_block_of_scoped_block_in_loop`, `macro_in_unscoped_block_of_scoped_block_called_twice`.
