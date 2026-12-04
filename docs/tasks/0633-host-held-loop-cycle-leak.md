---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1058
priority: medium
area: robustness
touches: [src/statements.cpp#LoopFrame, src/statements.cpp#LoopAccessor, test/public_host_object_test.cpp]
---
# A cycle through a loop frame that the host also holds leaks

**Problem.** Found by the verifier of the 0612 leak fix (batch 17 A), the same before and after
that fix. When a host callable keeps a copy of `loop` as a `jinja2::Value` past the render and
the template also closes a cycle through the frame, the frame leaks once the host drops its
copy:

```jinja
{% for x in [[1], [2]] %}{{ keep(loop) }}{{ loop.changed(loop) }}{% endfor %}
{% set l = [1] %}{% for x in l %}{{ keep(loop) }}{% if loop.first %}{% do l.append(loop) %}{% endif %}{% endfor %}
```

At the render's end the host's copy makes the frame reachable, so the collector rightly keeps
it; when the host drops its copy later, outside any render, no collector walks from the frame.
A recursive loop with no cycle does not leak. The host's copy reads correct values
(`index/length` 1/2, 2/2). The probe was a host callable storing `loop` and dropping it on another
thread after the render.

**Proposal.** Decide how a value the host keeps past the render lets go of a cycle it was part
of: break the frame's self-references when the render ends and the host is the only outside
owner (the frame's items and the `lastChanged` list are a cache the host's copy does not need
past the render), or hand such frames to a collector that runs when the host's last copy goes.
Pin it with a host-surface fuzz regression and an LSan unit test.

**Done when.** Both templates above, with the host keeping and later dropping `loop`, leak
nothing under LeakSanitizer, and the host's copy still reads the same values.

**Fix (batch 18 A).** The host's copy of `loop` is a `LoopHostCopy` when a render made it (`CycleCollector::ExportToken`),
as a list's or dict's is a `HostCopy` (0424): when the host's last copy goes after the render has ended, it hands the
frame to `CycleCollector::CollectExport`, whose walk empties the frame (`LoopFrame::Clear`) when nothing but its own
cycle holds it. Pinned by `PublicHostObjectTest.KeptLoopInACycleGoesWithTheHostsValue` (both templates above, kept once
and twice, dropped on the render's thread and on another one), which leaks under LeakSanitizer without the fix.
