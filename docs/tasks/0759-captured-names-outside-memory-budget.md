---
status: open
priority: low
area: robustness
depends: [0752]
touches: [src/render_context.h, src/statements.cpp, test/limits_test.cpp]
---
# The names a closure captures are not counted against maxRenderMemory

**Problem.** A macro that is kept captures the variables around it in a map, whose keys are copies of the names, and nothing counts
their text. A template with a 20,000 character variable name passes a 64 MB `maxRenderMemory`:
`{% set n = namespace(l=[]) %}{% macro f() %}{% set N = 1 %}{% macro m() %}{{ N }}{% endmacro %}{% set n.l = n.l + [m] %}{% endmacro %}{% for i in range(10000) %}{{ f() }}{% endfor %}`
(`N` is the long name) renders at 220 MB, and with 40,000 passes it reaches 825 MB before the limit stops it.
The name stands in the source, so `maxTemplateSize` bounds the factor (about 13 times here); the like gap for the names of
undefined values had no such bound and is fixed (0752).

**Proposal.** Share the text of the name with the template's own copy, or count long names as `UndefinedTextCharge` does.

**Acceptance.** The template above stops with `ResourceLimitExceeded` near the budget, or stays within it; a row in `Cases()` of
`test/limits_test.cpp`.

**Found by.** The verifier of 0752.
