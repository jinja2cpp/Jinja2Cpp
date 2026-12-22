---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1098
priority: low
area: perf
depends: []
touches: [src/name_resolver.cpp, src/name_resolver.h, src/node_arena.h, src/template_parser.cpp]
---
# Load rows crept +0.3-1.5% in the week to 2026-11-29, in steps under the bar

**Problem.** Found by the 2026-11-30 perf scout (`/mnt/project-files/perf-track/2026-11-30-scout.md`).
On the CI trend (`bench-data`), from 5e3c63f (2026-11-23, last week's scout end point) to 42ead1f
(= master 1095a70's engine), 25 of the 26 Load rows grew, none by a step above +0.75%, and the
drift job (3%) stayed silent:

| Row | Week | Steps of 0.2% or more |
|---|---:|---|
| Load/for_range | +1.52% (12,526 to 12,717) | #1013 +0.29, #1015 +0.35, #1019 +0.69 |
| Load/hf_qwen3 | +1.38% | #1013 +0.25, #1015 +0.75 (accepted), #1019 +0.26 |
| Load/inheritance | +1.19% | #1013 +0.65, #1019 +0.35 |
| Load/chat_mistral | +1.11% (51 to 52 allocs, accepted on #1015) | #1013 +0.30, #1015 +0.44, #1019 +0.29 |
| Load/for_loop_vars | +1.11% | #1013 +0.24, #1015 +0.24, #1019 +0.46 |
| Load/for_filter_if | +1.05% | #1013 +0.34, #1019 +0.53 |
| the other Load rows | +0.3% to +0.8% | mostly #1013 and #1019, +0.2 to +0.4 each |

Only Load/filters fell (-0.34%). #1013 is batch 13 B+D (set index, parser edits), #1015 batch 13 C
(0558: host calls in loop and block bodies see the names set there), #1019 batch 14 C (0584, 0586,
0592: name resolver and statements follow-ups).

Frames that grew, callgrind of 784eab1 against 1095a70, per Load of `hf_qwen3` (+6,606 Ir, +1.38%):
- 0558's body-set pass: `NameResolver::ResolveFrameBodySets` +2,191, `NoteBodyCall` +400,
  `ResolveBodySets` +168 (accepted as part of #1015's exception).
- `NodeArena::Locate` +1,314 (3,668 to 4,982), mostly from the body-set pass's `MakeText` and
  the new spans.
- `StatementsParser::Parse` self +1,080.
- `NameResolver::IsStored` +748 (3,851 to 4,599).
- `NameResolver::LoopSlotOf` +2,757 replaces the inlined `find_if` over loop binders (-3,200);
  67f9da5e split it out for clang-tidy's complexity check, about neutral.

On `Load/for_range` (+190 Ir) the same names lead: `LoopSlotOf` +72 against `find_if` -59,
`StatementsParser::Parse` +32, `IndexStores` +26, `ResolveSlots` +23.

**Proposal.** As 0516 did for the Load fixed costs: build the three train heads and profile each
step above +0.2%; skip the body-set pass's per-frame work when a frame has no body call, reuse
the stored name's arena text instead of a new `MakeText` per set name, and look at what #1013 and
#1019 added to `StatementsParser::Parse` on every statement. Keep `LoopSlotOf` out of line only
if it costs nothing; else mark it `JINJA2CPP_HOT_INLINE` with a NOLINT for the complexity check.

**Done when.** Every Load row is within +0.3% of 5e3c63f in `bench/count.py` (hf_qwen3 and
chat_mistral within their accepted #1015 cost), or the remaining cost is named and accepted,
with no new allocation and no Render row above +0.1%.

## Result (batch 23 P4)

Callgrind of 5e3c63f against master 44e64ba per Load (local Release, pinned name-hash key; local
counts equal the CI trend) put the week's growth in many small frames, as the 2026-11-30 scout
found. Changed:

- `ResolveFrameBodySets` copied each `set` name into the arena again (`MakeText`) for every frame
  with a body call; a `Store` made by `set` now keeps the target's arena text, which the calls
  share (no copy, no new allocation).
- `NodeArena::Locate` tests the block before the last before its binary search: an offset not in
  the last block is most often there (most `Get` calls of the resolver's passes and of `Seal`).
- `ResolveSlots` builds its store index in a `std::optional`, so a template of few stores pays for
  no empty `unordered_set`; `IsStored` tests `hasStores` inline; `LoopSlotOf` is force-inlined
  into `Find` again (the clang-tidy split stays in the source).

Against the CI counts of 5e3c63f, local Release at the PR head: 24 of the 27 Load rows are within
+0.3% (most below it: `for_filter_if` -1.8%, `macros` -1.7%, `html_autoescape` -1.2%); `hf_qwen3`
+0.37% and `chat_mistral` +0.11%, both inside #1015's accepted cost.

Remaining, named: `Load/for_range` +0.84% (+105 Ir: `StatementsParser::Parse` +24 for the
per-statement `InVolatileCode` and branch checks of 0570/0584, `ParseCall` +21 and
`Relocate<CallExpression>` +12 for 0558's body-call fields, an out-of-line `~vector<ParseError>`
of `m_fineErrors` +15, `ResolveSlots`/`SetUnitLayout` +20); `Load/plain_text` +22 Ir and
`Load/substitute` +28 Ir (the same `~vector` and `Load` fixed costs). Each is the cost of a fix that
landed, under the tiny-fixed-cost precedent; no further task.
