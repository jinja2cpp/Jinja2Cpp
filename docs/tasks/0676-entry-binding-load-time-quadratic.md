---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1150
priority: low
area: perf
depends: []
touches: [src/name_resolver.cpp#MarkCandidateReads, src/name_resolver.cpp#FindCandidates, src/name_resolver.cpp#FindInMacro, src/name_resolver.cpp#LoopSlotOf, src/name_resolver.h, src/name_resolver_index.cpp, CMakeLists.txt, src/template_parser.cpp#ParseMacroParams, src/template_parser.cpp#AssignTargetParser, test/name_resolver_test.cpp]
---
# Load time of entry bindings grows with reads times nesting, and with parameters times stores

**Problem.** Found by the load timings of 0668; the same on master b157ada (Release build, one core).
- NameResolver::MarkCandidateReads walks every read inside a frame at each frame that ends: 240 nested macros that each
  end with `{% set a = 1 %}`, around 100,000 `{{ a }}` in the innermost (0.7 MB), load in 7.0 s. The parser's depth limit
  bounds the factor, but an untrusted template can cost seconds.
- NameResolver::FindCandidates searches a frame's parameters for each name it stores (BindsName): a macro with 10,000
  parameters that a macro inside reads and 10,000 other stores (0.26 MB) loads in 0.67 s, one with 5,000 in 0.15 s.

**Approach.** Answer both from an index, as ResolveOuterNames does for the resets (0668): settle a read at the innermost
frame that binds its name, so that the frames around do not visit it again, and look parameters up by hash once a frame
has more than a few.

**Done when.** Both shapes load in time linear in their size, checked by a count of work, not a clock (0616), and
Load/* in `bench/count.py` stays within 0.3%.

**Result.** Release build, one core, the shapes above at full size (master b44c3eb, then this change):

| Shape | Size | Before | After |
|---|---|---|---|
| 240 nested macros ending in `set a`, 100,000 `{{ a }}` inside | 694 KB | 8.03 s | 0.035 s |
| a macro of 10,000 parameters, a macro inside reading them, 10,000 stores | 358 KB | 1.15 s | 0.016 s |
| the same with 5,000 | 177 KB | 0.21 s | 0.007 s |
| 200 nested loops ending in `set a`, 20,000 blocks inside reading `a` | 759 KB | 1.14 s | 0.034 s |
| a loop of 40,000 targets, each read once in its body | 759 KB | 0.33 s | 0.028 s |

- `MarkCandidateReads` keeps its scan while the scans of the whole parse stay under four times the reads made plus
  4096; past that an index (`NameResolver::ReadIndex`, built once, grown as the parse goes on) answers each candidate
  by two lookups. A read counts for a frame around it when no block lies between them, which is the same as the
  innermost block around the read's frame being the frame's own innermost one, so the index keys the reads by that
  block and the name; a second map keeps the first read of each name in each frame, which drops a candidate.
- `FindCandidates` looks names up in a set of the frame's binders once it has more than 8 (`BindsName` searched them
  for each stored name).
- The parameters shape had a third quadratic step, outside the resolver: `ParseMacroParams` searched the parameters
  before it for each one (the duplicate check), and `MarkDefaultsReferringToArgs` for each name in a default. Both use a
  set past 8 parameters.
- Two more of the same kind, the first found by the verifier: a read of a macro's argument searched its arguments
  (`FindInMacro`), and a read of a loop target its targets (`LoopSlotOf`); past 16 binders both use one index by frame
  and name (`LargeIndexes::binders`, `IndexedBinderPlace`). The parse of a loop's targets searched the names before each (`AssignTargetParser::PlaceOf`),
  now by a map past 16.
- The new code lives in `src/name_resolver_index.cpp`: in name_resolver.cpp it made GCC stop inlining the binder
  search and `NodeArena::Locate` into `Find`, +0.5% to +2% on every Load row. Loops and macros of more than 16 binders
  are indexed as `ResolveSlots` places them (`IndexBinders`), and `Find` tests a flag, so templates without them pay a
  test per frame walked. Local `bench/count.py` against b44c3eb: every Load row within +0.25%
  (inja_medium_template and dict_ops +0.25%, plain_text +5 Ir for the index holder's destructor). Moving the binder
  test out of `Find`, or splitting `Find` for its cognitive complexity, cost up to +1.4% each time: its inlining is
  sensitive to its shape.
- Counted, not timed: `NameResolver::EntryWork()` counts the reads and binders the entry bindings looked at.
  `test/name_resolver_test.cpp` checks both shapes and the block shape against a linear bound, renders 15 entry-binding
  cases (Python Jinja2's output) with and without padding that sends them to the index, and checks that a macro of 20
  parameters still rejects a repeated one and that its default sees the parameters; the reads of 10,000 macro arguments
  and 10,000 loop targets stay linear (`StoresScanned()`, which now also counts binders searched), and 20 targets or
  arguments render as Python Jinja2 does.
