---
status: open
priority: low
area: perf
depends: [0607, 0609]
touches: [src/render_context.h#RenderContext, src/statements.cpp#CaptureBlockClosures, src/statements.cpp#ClosureSite]
shares: []
---
# Win back the nested-render instructions batch 16 A's closure bookkeeping costs

**Problem.** PR #1040 (0607, 0608, 0609) costs `Nested/shared_globals` +1.94% instructions (163,864 against 160,774
on 7171afd) and +480 bytes with the same allocation count (+80 from the contexts and captures, +400 from the `loopUndefined` slot in each nested render's `LoadedTemplates`); `Nested/new_template` +0.72% and `Render/macros` +0.53% move
the same way. The merge was accepted over the 1% bar with this task as its follow-up. Likely sources, none measured
yet:
- `RenderContext` grew: `m_selfOwner`, `m_closuresMade`, `m_releasableModule`, `m_inReleasableModule`, which every
  context made for a nested render, a macro call or a block initialises and the copying constructors copy;
- `ClosureCaptures::blockSelf`, a `std::unique_ptr<InternalValue>`, in each capture (the +80 bytes are probably the
  captures and contexts a nested render makes);
- the `ClosuresRead` / `ReadsSelfOfParent` tests at the end of each block body, and the `m_inReleasableModule` test
  in `ClosureSite`'s constructor.

**Proposal.** Run `bench/count.py` with callgrind's per-function output on `Nested/shared_globals` for 7171afd and the
#1040 merge, and attribute the 3,100 instructions. Then pack the new flags into the existing bool group or a bit
field, move `blockSelf` out of `ClosureCaptures` into the rarely made derived-block state, and skip the end-of-block
tests when the block's body has no closure (a fact the parser already knows).

**Done when.** `Nested/shared_globals` is within +0.5% of 7171afd (or the residue is attributed and accepted), with
no allocation added, and the corpus and full suite still pass.

**Update 2026-12-28 (perf scout).** `Nested/shared_globals` rose a further +0.98% on the CI trend from a3d3c80 to 4cd0466
(163,368 to 164,971 Ir, same 160 allocations, +560 bytes): #1096 -928, #1130 +904, #1179 +631, #1114 +580, #1146 +331,
#1127 +330. Callgrind names `~UnitCall` +616 Ir, `~ClosureCaptures` +350 (not a function of its own before) and a hash
table function +430 (also newly outlined). `Nested/new_template` fell 0.50% and `Render/macros` 0.45% over the same
week, so `Nested/shared_globals` is the row left to win back.
