---
status: open
priority: high
area: robustness
depends: []
touches: [src/statements.cpp, src/cycle_collector.cpp, src/cycle_collector.h, src/render_context.h]
shares: [fuzz/regressions/, test/]
issues: [https://github.com/jinja2cpp/Jinja2Cpp/issues/1232]
---
# Loops kept in the list they walk leak after a `break`

**Problem.** The nightly `fuzz host` job of 2026-12-30 (run 52719861507, master be5e753) ended red with a LeakSanitizer
report: 67,055,920 bytes in 11,580 allocations from one input of 365 bytes. The job counts a second reproducer,
`crash-da39a3ee...`, which is the hash of an empty input and has no text in the log. The leaked `RenderContext` anchors come from the
`ClosureSite` of a `for`, and 64 MB are the item lists that `KeepLoopState` fills through `LoopState::CollectRest`. The part
of the input that builds the cycle:

```jinja
{% do l.append(loop) %}
{% for x in l recursive %}{% if loop.first %}{% do l.append(loop) %}{% endif %}
{% for x in l recursive %}{% if loop.first %}{% do l.append(loop) %}{% endif %}{{ loop.index }}{% break %}{% endfor %}
{{ loop.index }}{% endfor %}
```

`l` holds the loops, and each kept loop holds a copy of what is left of `l`, so the list, the loops and their contexts keep
one another alive. The cycle collector exists to free such a group when the render ends, and here it did not. Gate G8 of
docs/release-2.0.md needs green fuzz nights, and a host that renders untrusted templates loses the memory for good.

Not reproduced locally yet. 0729 changed `src/statements.cpp` after be5e753, so master may behave differently. The full input is in the log of the job
(`reproducer artifacts/leak-dccecd43...`, base64) and in its `fuzz-artifacts-host` artifact.

**Proposal.** Replay the input on current master with `jinja2cpp_fuzz_host` under ASan. If it still leaks, find which holder the
collector does not count or gives up on (its limits included), and fix that. Look apart from the leak at the 64 MB: every kept loop copies the
rest of a list that grows by one loop a round, so check that the copies are charged to `maxRenderMemory`.

**Done when.** The input is in `fuzz/regressions/` and passes under LeakSanitizer, a unit test holds the reduced template,
and the nightly `fuzz host` job is green.

**Found by.** The daily backlog run, from issue #1232.
