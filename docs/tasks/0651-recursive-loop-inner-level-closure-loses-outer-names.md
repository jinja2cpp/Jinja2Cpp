---
status: open
priority: low
area: parity
depends: []
touches: [src/statements.cpp#ForStatement, src/statements.cpp#CaptureLastPass]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A macro an inner level of a recursive loop defines loses the names outside the loop once stored

**Problem.** Found by the verifier of 0650 (batch 21 A); the same on master 0bfebec, narrow and wide. A macro defined
in the body of a recursive loop, in a level that `loop(...)` started, stored and called after the loop, reads a name the
template's top level holds as undefined: `{% set t = 1 %}{% for i in [1] recursive %}{% macro m() %}<{{ t }}{{ i }}>{% endmacro %}{% set _ = ns.l.append(m) %}{{ loop([3]) if i == 1 }}{% endfor %}|{% for f in ns.l %}{{ f() }}{% endfor %}`
prints `|<11><3>`; Jinja2 3.1.6 prints `|<11><13>`. The outer level's macro keeps `t`; the inner one's capture keeps
the loop's own names only, so the frames below it are not copied or linked (likely the inner level's `FrameEnd`
continuation or the recursive site's reads, see `CaptureRecursiveSite`, docs/tasks/0537, 0551). Pinned by
`statements.macro_in_inner_level_of_recursive_loop_reads_outer_name`.

**Proposal.** Make the capture of an inner recursive level keep (or link to) the scopes below the loop, as the
outermost level's does, so its closures read the names the loop saw.

**Done when.** The divergence line is gone, narrow and wide, and the 0537 and 0551 corpus cases still match.
