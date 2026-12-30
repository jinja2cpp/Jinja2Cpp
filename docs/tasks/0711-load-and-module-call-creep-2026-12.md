---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1222
priority: low
area: perf
depends: []
touches: [src/expression_parser.h, src/template_parser.h, src/template_impl.h, src/name_resolver.h, src/name_resolver_index.cpp, src/name_resolver.cpp, src/expression_parser.cpp, src/lexer.h]
---
# Load of `{{ }}` and a kept module call crept +0.7-2% in the week to 2026-12-27

**Problem.** Found by the 2026-12-28 perf scout (`/mnt/project-files/perf-track/2026-12-28-scout.md`). The week's engine
merges made nearly every Render row faster, but these rows rose on the CI trend (`bench-data`) from a3d3c80 to 4cd0466,
in steps that each passed the gate:

| Row | Week | Largest steps |
|---|---:|---|
| Load/plain_text | +2.03% (2,953 to 3,013 Ir) | #1146 +17, #1155 +13, #1113 +9, #1103 +8, #1130 +7 |
| Module/keep | +1.78% (7,244 to 7,373 Ir) | #1098 -84, then #1114 +59, #1130 +49, #1127 +38, #1179 +36, #1138 +16 |
| Load/substitute | +1.40% (6,691 to 6,785 Ir) | #1146 +51, #1155 +13 |
| Load/large_static | +0.78% (147,467 to 148,618 Ir) | #1146 +969, #1155 +191 |
| Load/many_tags | +0.51% | #1146 +32,307 |

Allocation counts did not change. Ruslan accepted #1146's rises (up to +0.76%) as a named exception, so this is a
win-back, not a regression to revert. What callgrind shows, a3d3c80 against ae9f88b:

- **Every `{{ }}`, about 10 Ir (#1146, task 0393).** The prompt fragment check is off by default, but each expression still
  tests `m_fragments` twice, clears a `root` and passes its address to `ExpressionParser::Parse`, which tests it again.
  On `Load/large_static` (100 expressions): `Parse` +200, `FineParseExpression` +450, `FineParseBlock` +559.
- **Every Load, about 60 Ir.** `~NameResolver` is a function of its own now (54 Ir; the destructors that held it lost
  about 40): it gained `m_targetReads`, `m_selfReads`, `m_pendingResets` and `m_largeIndexes`. The rest is spread over
  frames of 6 to 14 Ir.
- **Every kept module call, about 130 Ir.** `FindValueWithViews` +46, a table function no longer inlined +43, `OwnView`
  and `OwnViews` over the result +46 (0661, #1114), `UserCallableBody` +29, `EndCall` +26. #1130's part is already in 0704.

**Proposal.**
1. Test for the check once per expression: a cold, out-of-line path for `m_fragments` that parses with `root`, and
   the common path as it was before #1146.
2. Put the resolver members only some templates use behind one pointer (`m_largeIndexes` already is one), so that the
   destructor has one test for all of them.
3. In the module call, skip `OwnView` for a result that is a `std::string` the call itself made. Keep 0661's
   ownership rule for every other type, and run its tests under ASan.

Read 0709 first: GCC's inline budget is per file, so a smaller `template_parser.cpp` can lose other inlining.

**Done when.** On `bench/count.py`, `Load/substitute`, `Load/large_static` and `Load/many_tags` are within +0.3% of
a3d3c80, `Load/plain_text` and `Module/keep` within +1%, and no other row is above the gate; or the residue is attributed
and accepted.

**Outcome.** Against a3d3c80: `Load/plain_text` -0.78%, `Load/substitute` -0.79%, `Load/large_static` -0.47%, `Load/many_tags`
-0.20%, `Module/keep` +0.29%. All targets are met and no other case is above 56b17a8 by more than 0.28%.

- The prompt fragment check costs a template without it nothing: whether a tag is parsed plainly, with the check, or not at all
  after an error is one value (`FineParse`), tested once as `m_fineParseStopped` was.
- Fixed costs of every Load: `Settings::newlineSequence` is compared without a call for each text, the lexer's test of the two end
  delimiters is a bit test, no list of errors or metadata block is made where there is none, and `NoteSelfRead`'s frames are
  behind the pointer the big-template indexes had (`RareState`).
- A tag outside every macro does not enter the scan for `caller`, `varargs` and `kwargs` (`MarkSpecialNamesInMacro`).
- `Module/keep` had already come back to +0.43% with 0709, so step 3 of the proposal (`OwnView`) was not needed.
