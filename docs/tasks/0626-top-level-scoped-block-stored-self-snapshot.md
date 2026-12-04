---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1058
priority: low
area: parity
depends: [0607]
touches: [src/statements.cpp#FindSelf, src/statements.cpp#BlockStatement::Render, src/statements.cpp#SelfBlockCall, src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#ClosureSite::CaptureOwnedBy, src/render_context.h#OwnsDerivedCapture]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A `self` stored in a scoped block at the template's top level reads the top level live

**Problem.** Split from 0607 (batch 16 A). A scoped block at the template's top level is called with
`context.derived(locals)` in Jinja2: its `self` (and a `self` read in an unscoped block or a macro in its body) is a
TemplateReference of that derived context, a snapshot of the top level when the block ran. The engine makes that
`self` with the template's own, live top level, so a `{% set t = 2 %}` after the block shows in a stored `self.y()`:
`[91]|[92]` where Jinja2 prints `[91]|[91]`. Five corpus lines pin it (`stored_self_of_top_level_scoped_block_*`,
`stored_macro_of_top_level_scoped_block_calling_self_block`).

A first fix (batch 16 A, reverted before push) let the block call's context own the capture of the top level
(OwnsDerivedCapture for depth == m_parentDepth == baseDepth, derivedEnd count baseDepth) and made the `self` there with
a site at the top level. It matched those five, but broke two shapes the verifier found: a scoped block at the top
level of a module imported with context (`import_scoped_block_of_module_stores_self_block`, `baseDepth` there is the
module's), and nested scoped blocks storing `self` and a macro (`nested_scoped_block_stored_self_and_macro`, a render
error). Both are now corpus cases that match.

**Proposal.** Make the snapshot apart from the capture machinery of the top level: at the end of the block call, copy
the top level into a capture of its own for the `self` made in the call (as 0596 does above the top level), and keep
the module and nested shapes in the corpus green.

**Done when.** The five lines are gone from test/parity/divergences/statements.txt, narrow and wide, and the module and
nested cases still match.

**Fix (batch 18 A).** `RenderContext::TopLevelBlockSelf`: in a scoped block called at the top level, `self` is made per
call, homed at the call's context with a capture of its own (`ClosureSite::CaptureOwnedBy`), not the template's live
`self`. While the call runs it reads the top level live; the call's end (`derivedEnd`, now from `baseDepth`) copies
every name the call saw, down to scope 0 and the module's importer names (`m_externalScope`), as `context.derived()`
copies `get_all()`. `SelfBlockCall` renders such a `self`'s blocks in a frame of their own over that copy (the
`endedFrame` path, with the live stack and the copy as its top level), not in the template's live frame, whose lazily
made `self` would be homed at the call's context. The five lines are gone; four corpus cases added
(re-entered through a macro, module and include with context, two `self`s of one call). Filed 0638 for a macro in an
unscoped block inside such a block, which still reads the other top-level names live.
