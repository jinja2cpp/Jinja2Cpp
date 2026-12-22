---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1089
priority: low
area: parity
depends: []
touches: [src/statements.cpp#ForStatement, src/statements.cpp#CaptureLastPass, src/template_parser.cpp#ForStatement]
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

**Result (batch 22 A).** Cause: a level that `loop(...)` starts runs in its own scope over a link to the scopes below
the loop (MakeLoopRecursion). The level's loop end captured its closures with that scope as their continuation, but the
level's own end captured nothing unless it failed, so the continuation was left open over a scope that no longer existed
and the names below read as undefined. The level now ends with `FrameEnd::Call(levelScopes, link)` as a macro call
does, so its closures see the scopes below the loop live, then kept as they end. The sweep of the closure paths (about
85 templates: recursive levels in macros, blocks, scoped blocks, includes, imports, call blocks, extends, `self`,
`super`, stored `loop`) found one more gap: a recursive loop with an `else` reset nothing as it ended, while Jinja2's
body function resets the names the body bound before the `else`, as any loop does; it now ends as a plain loop
(`RecursiveLoopEnd`, `SetRecursiveBody(..., hasElse)`). An `else` with nothing in it (a comment, whitespace
trimmed away) is none to Jinja2 (`if node.else_`), so such a loop keeps its last pass as before. Every other difference was a listed deliberate divergence (0165
`missing` sentinel). Pinned by 12 new statements corpus cases. The verifier found two older gaps, filed as 0654
(loop(undefined) skips the `else`) and 0655 (a closure past a loop reads a global the body read).
