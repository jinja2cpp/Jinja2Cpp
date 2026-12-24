---
status: open
priority: low
area: perf
depends: []
touches: [src/name_resolver.cpp#MarkCandidateReads, src/name_resolver.cpp#FindCandidates]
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
