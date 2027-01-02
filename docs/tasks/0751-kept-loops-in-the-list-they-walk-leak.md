---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1248
priority: high
area: robustness
depends: []
touches: [src/statements.cpp, src/cycle_collector.cpp, src/cycle_collector.h, src/internal_value.h]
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

**Cause.** The collector walks from what the render noted. Once the lists the template stored to are gone, a cycle of kept loops has no
note but the one a kept loop makes of itself (`NoteKeptFrame`, 0612), and that check looked only for a way back to the same loop, three
steps deep and 64 objects wide, and took "not found within the bound" for "no cycle". Two loops that hold each other are one step too
deep, so this leaks with no limit involved:

```jinja
{% set la=[1,2,3] %}{% set lb=[1,2,3] %}
{% for x in la %}{% do lb.append(loop) %}{% for y in lb %}{% do la.append(loop) %}{% break %}{% endfor %}{% break %}{% endfor %}
```

**Fix.** Every loop kept past its statement is noted, without a check of what it holds (`CycleCollector::NoteKeptLoop`). The note does not
hold the loop: it is a link in the loop's own frame, in a list the render keeps (`KeptLoops`), so a loop dropped at once frees its copy
of the list and its tree at once, and a note costs the same whatever the loop holds. The walk at the render's end starts from the
loops still alive. A first version widened the check instead; it was dropped, as a hostile list made the check slow and the notes it
added held memory that a budget then missed. The nightly input still renders until a limit stops it, as in Python it would not end, and
then leaks nothing. The copies are charged to `maxRenderMemory`: that limit is what stopped it at 64 MB. The input itself cannot go to
`fuzz/regressions/`, as the targets without limits would not end on it; two bounded templates with the same cycles stand for it there.

**Next.** 0753: a repeated list and, in a module, a `dictsort` pair hide what they hold from the collector.

**Closed.** The nightly `fuzz host` job is green on a master with the fix (run 53224972480, 2027-01-02, c0c4e5f), as are the other
fuzz jobs of that run.
