---
status: done
priority: medium
area: parity
depends: []
touches: [src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#StrengthenCapture, src/cycle_collector.cpp#KeptObjects]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1147
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A `super()` read by a kept macro loses its context once another holder of `super` lets go

**Problem.** Found by the third verifier round of 0668; the same on master b157ada. A block in a loop makes two captures as
it ends, one for its macros and one for `super`. Something outside holds both (`{% set ns.s = super %}` and
`{% set ns.f = m %}`, where `m` calls `super()`), so each is taken for one its own closures keep alive
(RenderContext::CaptureEscapes), and the copy of the frame's names holds `super` weakly. When `ns.s` is set to something
else, the capture of `super` goes, although the copy, which `m` still keeps, reads it: `super()` in `m` then renders the
parent block with the render's params and globals only: `<>`, Jinja2 `<T1>`. Pinned by
`statements.super_in_kept_macro_after_other_holder_drops`.

The other holder may be a copy of an ended include, which goes when KeptObjects::Keep next prunes, every 64 kept objects
or more. So whether such a template renders right depends on how many closures it kept before. No memory error: the
capture is held weakly, and an expired one is checked for.

**Approach.** The captures that end with one frame share its copy, outer capture and kind. Let a closure read from the
copy, whose own capture has expired, take the capture it is read through (StrengthenCapture, called by CopyCaptured and
ResetContextValue), with its site moved to that one. Holding the captures through each other would be a cycle that only
the render's end releases (0542).

**Done when.** The divergence line is gone, and the memory tests of 0529 and 0542 pass unchanged.

**Resolution.** As in the approach: MacroStatement::StrengthenCapture takes the capture a copy is read through
(ClosureKept::head) and gives it to a closure whose own capture has gone (ClosureSite::AdoptCapture).
