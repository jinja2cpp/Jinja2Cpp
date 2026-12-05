---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1066
priority: medium
area: robustness
depends: [0626]
touches: [src/statements.cpp#SelfBlockCall]
---
# A call of a stored `self` block rebuilds the whole `self` on every call

**Problem.** Found by the security review of 0626 (batch 18 A, PR #1058). `SelfBlockCall` renders the block of a
`self` that resolves through kept frames (a `self` stored past an include, a module, or since 0626 the derived `self`
of a scoped block at the top level) in a frame of its own, and makes that frame's `self` with `MakeSelfOf` on every
call: one wrapped callable per block of the template. The cost is blocks × calls. On master the top-level case reused
the template frame's one `self`; the include and module cases already paid it.

```jinja
{% set ns = namespace(f=none) %}{% block x scoped %}{% set ns.f = self.b0 %}{% block b0 %}.{% endblock %}{% endblock %}
{# 800 empty {% block bbN %}{% endblock %} #}
{% for i in range(2000) %}{{ ns.f() }}{% endfor %}
```

ASan timings: master 0.042 s, branch 3.06 s (200 blocks: 0.038 s against 0.87 s); a `self` stored past an include,
800 blocks: 4.08 s on master too. Each call costs a few `maxRenderSteps` steps, and `UntrustedLimits()` sets no time
limit, so a template with many blocks can make a long render out of few steps: a CPU amplification.

**Partly fixed in PR #1058 (batch 18 A), Codex P2.** For a live stack (the 0626 top-level case) the frame's `self` is
now made once per kept site and cached in its `ClosureCapture::frameSelf`, holding no capture (as `endedSelf` does);
the 800-block template renders as fast as the unscoped one. A block that reads `self` gets a copy of the cached one
whose blocks keep the capture (`TemplateFrame::selfKeepsNothing`, FindSelf; Codex P2 #3: a block stored from the
cached `self` lost its snapshot once the callable that ran was dropped, corpus case
`stored_self_callable_of_top_level_scoped_block_outlives_first`). That copy is made per call, so a block that reads
`self` still pays blocks × calls: the template above with `{{ self.bb0 is defined }}` in `b0` takes 2.07 s (Debug
-O0) against 0.040 s for `.`. What remains here: that case, and the ended path (a `self` stored past an include or a
module, which makes one per call: 4.08 s on master for 800 blocks, the same now). A fix for both: a `self` whose items
strengthen on read (an item accessor over the cached weak map that sets the capture on the callable it returns), so
nothing is rebuilt per call.

**Proposal.** Make the frame's `self` once per kept site rather than per call: lazily, only when the block's body reads
`self` (the frame's `self` is read through FindSelf), or cached where it does not close a reference cycle (the
capture's copy holds `self` weakly, as WeakenCapture does; SelfBlocks and the capture must not hold a `self` that
keeps them). Or charge the `self` it makes against `maxRenderSteps` per block.

**Done when.** The template above with 800 blocks renders within 2x of the unscoped equivalent, a stored `self`
called after an include likewise, and the 0596, 0607 and 0626 corpus cases still match.

**Result (batch 19 A).** Both remaining paths make no per-block `self` per call now:
- The ended path (a `self` stored past an include or a module) caches the frame's `self` in the site's capture, as the
  live path does (`ClosureCapture::frameSelf`, blocks keeping nothing).
- A strengthened copy (`MacroStatement::StrengthenCapture` of a `self`: the copy `FindSelf` hands a block that reads
  `self`, and the one `CopyCaptured` makes of an include's `self` name for every call) is kept by the render's
  collector for the next call (`CycleCollector::Memo`, four entries, the original held too so no other object takes its
  address; none in a module's collector, whose values live across calls; kept in the collector's lazily made notes, so
a render that keeps none pays nothing, and freed uncounted, as a nested render's limits are gone by then, 0646). The memo is looked up before
  `SelfBlocksOfValue`, which reads every block.
ASan timings, 800 blocks, 2000 calls (before → after): top-level scoped `self` with a body reading `self` 1.89 s →
0.023 s (no blocks: 0.014 s); `self` stored past an include 5.04 s → 0.031 s (no blocks: 0.017 s), with a body
reading `self` 4.61 s → 0.035 s (0.025 s). `AllocationFailureTest.StoredSelfCallsDoNotRebuildSelf` counts the
allocations of 200 calls with 300 blocks against none: 260,001 more before, within 2,000 after.
