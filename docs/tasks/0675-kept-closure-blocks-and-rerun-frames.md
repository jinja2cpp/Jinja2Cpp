---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1175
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

**Status after batch 28 C.** The third item is listed as deliberate, as 0165 lists a loop's names: Jinja2's behaviour
comes from one generated Python local the runs share. The first two stay open, pinned by eight lines (the two above, the
same with a `with` or a loop between the block and the macro, an unscoped block's include in an ended include, a block
that reads `self.c()`, a caller in another loop, a child that overrides the block).

**What was tried (and why it was taken out).** Giving the captures of the derived context the template's `self`
(ClosureCapture::endedSelf, made once per template run) so that EnterEndedTemplateFrame enters a frame of the template
with the derived copy as its top level, also while the template runs (`blocks = owner->live`), and SuperBlockCall passing
over such frames. It fixed seven of them, but two verifier rounds with random comparison found shapes master renders right
that it broke, now guarded by corpus cases (`statements.include_scoped_macro_*`,
`statements.kept_super_of_include_in_kept_macro_reads_stored_self`, `statements.kept_super_macro_then_parent_*`):
- the frame the call enters is the context's frame for the whole call, so closures the caller defined and the call runs
  (a macro passed in, a `caller()` body) render their blocks and `self` in the include's frame;
- the `self` needs a site with a capture (KeepEndedSelf calls CaptureOnEnd first), or `self.x()` sees no names;
- HomeCall::Enter copies the TemplateFrame, so a cache on it is made again on every such call (600 blocks x 2000 calls:
  563 MB);
- the frame of a live template breaks super() and `self.c()` lookups (passing over the frame fixed some, broke another);
- each call copies the derived context again: +39% instructions for such kept calls.

**Approach for next time.** Not a frame on the context: give the kept call's own body (its unscoped blocks, includes and
`self`, not the closures it calls) the derived context, as RenderContext::InDerivedBlock does for a live scoped block,
with the template's blocks found from the capture only where the call renders a block statement of its own body.

**Resolution (batch 30 P).** The eight lines of the first two items are gone. Not a frame for the whole call, as tried
above: a block statement asks whether the code running it sees a scope a kept closure entered whose copies include a
scoped block's derived context (`RenderContext::FindKeptDerived`). If so it renders with that context: a scoped block over
the scopes the macro sees, an unscoped one in a context of its own that holds the copy alone, with the template's blocks,
which the capture keeps (`ClosureCapture::blocks`, no value and so no cycle). Closures of the caller that the call runs do
not see that scope, so they keep their own template's blocks. Nothing is entered for a call whose body has no block.
A macro of the running template that a closure of an ended include calls renders its blocks from its own template too
(`RenderContext::IsOutsideEndedFrame`).
