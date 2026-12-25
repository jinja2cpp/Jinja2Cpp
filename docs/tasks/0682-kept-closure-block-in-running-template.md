---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#EnterEndedTemplateFrame, src/statements.cpp#SuperBlockCall, src/statements.cpp#BlockStatement]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A block in a kept macro of a scoped block, while the template still runs, misses the derived context

**Problem.** Split from 0675. A macro defined in a scoped block and called after the call has ended, in the template
that is still running, holds a block: Jinja2 calls it with the scoped block's derived context, which the macro closes
over, so an unscoped block or an include in it sees the names the call saw (the target of the loop around it). Here the
block sees the template's top level and the caller's scopes: `[]` for `[2]`. Pinned by
`statements.block_in_macro_of_scoped_block_in_loop_includes`, `..._called_in_other_loop` and `..._child_overrides`. Once
the template (an include) has ended, 0675 gives the block that context.

**What was tried (0675).** Entering a frame of the template for the call while it runs too (EnterEndedTemplateFrame with
the capture of the derived context, `blocks = owner->live`), with the derived context's copy as its top level. It fixed
the three cases but broke shapes master renders right: a super() called in such a call that renders a parent block
calling `self.c()` (a second call then reads `ns` as undefined), found by random comparison (seed 517465 of the 0675
verifier's generator), and parent blocks' own kept macros (`statements.kept_super_macro_then_parent_*`, fixed there only
by SuperBlockCall passing over such frames). A frame for the live template needs the template's sites and `self`
lookups to tell it from the running frame.

**Approach.** Rather than a frame, give the call's unscoped blocks and includes the derived context: mark the call's
context derived (RenderContext::m_derivedDepth) down to the scope of the derived copy for the call only (HomeCall), so
BlockStatement::Render's InDerivedBlock path applies.

**Done when.** The three divergence lines are gone, with the random comparison of 0675 showing no case master got right.
