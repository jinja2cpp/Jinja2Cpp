---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#EnterEndedTemplateFrame, src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#BlockStatement]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept closures: a block in a macro of a scoped block, and a frame that runs again

**Problem.** Found by the random comparison with Python of 0668; the same on master b157ada.
- A macro defined in a scoped block and kept past it holds a block of its own. In an included template that block renders
  nothing once the include has ended: `{% block a scoped %}{% macro m() %}<{% block b scoped %}B{% endblock %}>{% endmacro %}
  {% set ns.f = m %}{% endblock %}`, called after the include, prints `<>`, Jinja2 `<B>` (0552 covers a macro of the top
  level). Pinned by `statements.block_in_macro_of_scoped_block_kept_past_include`.
- In the running template the block renders, but an include in it sees none of the names of the scoped block's derived
  context, such as the target of the loop around: `[]`, Jinja2 `[2]`. Pinned by
  `statements.block_in_macro_of_scoped_block_in_loop_includes`.
- A frame that runs again, a `with` body in a loop, reuses its Python locals, so a closure kept from an earlier run reads
  what the new run stored: `{% for i in [1, 2] %}{% with %}{% set y = i %}{{ ns.f() }}...` prints `<2>`, here `<>`. Pinned
  by `statements.macro_of_with_called_in_next_pass`. Two sibling frames of one depth share the locals too, an accident of
  Jinja2's generated names (`l_1_x`): decide whether to match either or to list both as deliberate.

**Approach.** For the blocks, keep the template's `self` with the capture of the scoped block's derived context
(ClosureCapture::endedSelf), as the top level's capture does, and give the block that context's names.

**Done when.** The first two divergence lines are gone, and the third is gone or marked deliberate.

**Resolution.** The captures of a scoped block call's derived context keep the template's `self` when the template ends
before the render (RenderContext::EndedSelfOfDerived, one per template run), so a call of a closure that sees them once
the include has ended enters a frame of the template whose top level is the derived context's copy
(EnterEndedTemplateFrame); super() passes over such a frame (TemplateFrame::entersKept). This fixes the first item, also
with a `with` or a loop between the block and the macro. The second item, in a template that still runs, moved to 0682
(what was tried is there). The third is listed as deliberate, as 0165 lists a loop's names: Jinja2's behaviour comes from
a shared generated Python local.
