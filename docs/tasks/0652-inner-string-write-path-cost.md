---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1096
priority: low
area: perf
depends: []
touches: [src/out_stream.cpp, src/out_stream.h]
---
# Win back the write-path cost of 0647's inner-string checks (#1072)

**Problem.** Found by the 2026-12-21 perf scout (`/mnt/project-files/perf-track/2026-12-21-scout.md`).
#1072 (0647: a string a render makes inside itself counts against `maxSequenceSize` and the memory
budget) added an `m_inner` test and a `NoteInnerGrowth()` call after the append in
`OutStream::AppendToTarget`, `OutStream::WriteLong` and the `RenderValue` tail of
`OutStream::WriteValueTo<CharT>`, plus a `m_charged` test in `~OutStream`. It merged through the 3%
preflight gate, but on the CI trend (`bench-data`, a41d5e1 to c2370d4) it is the only step of the
week and it passes the perf track's 1% bar on two rows. Ruslan accepted those rows as a named exception on a
decision card (2026-12-18 13:08Z, recorded in the merge message of c2370d4), with this win-back task as the follow-up:

| Row | #1072 step | Instructions |
|---|---:|---|
| RenderTo/large_static | **+1.04%** | 19,812 to 20,018 |
| Render/large_static | **+1.02%** | 20,309 to 20,515 |
| RenderTo/plain_text | +0.95% | 739 to 745 |
| RenderSink/plain_text | +0.94% | 641 to 646 |
| Render/plain_text | +0.75% | 938 to 944 |
| RenderTo/substitute | +0.70% | |
| Render/substitute | +0.62% | 1,620 to 1,629 |
| Render/for_range | +0.56% | 36,999 to 37,205 |
| Render/mitsuhiko_table(_wide), RenderTo/RenderSink variants | +0.38..+0.45% | |
| Render/expressions | +0.44% | 414,217 to 416,039 |

No allocation changed. Callgrind, 20 iterations, a41d5e1 against master 41cdf17 (Release, `-g`,
pinned name-hash key), self cost per render:

- `WriteValueTo<CharT>` pays on its **fast paths**, which 0647 did not touch: +1 Ir per int written
  (`Render/for_range` +200, `mitsuhiko_table_wide` +20,000 from 10,000 ints) and +2 Ir per bool
  (`expressions` +1,800). The added `NoteInnerGrowth()` call after `RenderValue` keeps `this` live
  across a second call in the cold tail, so the shared prologue saves one more callee-saved register.
- `WriteLong` +150 per render on `large_static` (the `m_inner` test after the append, and its frame).
- `~OutStream` / `RenderCore` +4..+6 Ir per render (the `m_charged` test), which is the whole of the
  `plain_text` and `substitute` rise.

**Proposal.** Keep every check 0647 needs, off the hot paths:
1. Move the cold tail of `WriteValueTo` (`FlushBuffer(); RenderValue(...); if (m_inner) NoteInnerGrowth();`)
   into one `JINJA2CPP_NOINLINE` member, as `WriteRenderedToSink` already is, so the int/bool/string
   fast paths get back their old frame.
2. In `WriteLong`, test `m_inner` in the same out-of-line step as the append (or fold it into a
   per-stream "checked target" flag tested once with `m_target`), so the narrow string path stays one
   test long.
3. Make `~OutStream`'s release free for the render's own output stream: only an inner stream can have
   `m_charged != 0`, so test `m_inner` first (a bit already in a cache line the destructor touches) or
   give the inner stream its own small derived owner that releases in its destructor.

**Done when.** `bench/count.py` shows every row in the table within +0.3% of a41d5e1 (plain_text
within +2 Ir), no new allocations, and 0647's tests (inner string past `maxSequenceSize` throws; budget
charge released at stream end) still pass, narrow and wide.

**Result (batch 23 P2).** `bench/count.py`, local Release with the pinned name-hash key, against 462abaf (the
merge parent before #1072) and master 8ebe1ea; no allocation changed. 0647's checks all stay; only where they run
moved:

| Row | 462abaf (before #1072) | 8ebe1ea | this change | vs 462abaf |
|---|---:|---:|---:|---:|
| Render/large_static | 20,309 | 20,507 | 20,004 | -1.50% |
| RenderTo/large_static | 19,824 | 20,078 | 19,575 | -1.26% |
| Render/plain_text | 938 | 944 | 940 | +2 Ir |
| RenderTo/plain_text | 739 | 745 | 741 | +2 Ir |
| RenderSink/plain_text | 641 | 646 | 642 | +1 Ir |
| Render/substitute | 1,620 | 1,629 | 1,607 | -0.80% |
| Render/for_range | 36,999 | 37,205 | 36,267 | -1.98% |
| Render/expressions | 414,217 | 416,039 | 408,797 | -1.31% |
| Render/mitsuhiko_table | 5,112,964 | 5,135,936 | 5,011,095 | -1.99% |

What moved: the cold tail of `WriteValueTo` (sink and string target alike) is one `JINJA2CPP_NOINLINE`
`WriteRendered`; `WriteLong`'s narrow path tests `m_inner` before its appends and ends in the append, an inner
string taking `AppendToTarget`'s path; `AppendToTarget` hands an inner string to an out-of-line `AppendToInner`
before the plain appends; `Flush` no longer tests for an inner string at all (RenderToString, the only maker of
inner streams, calls the new `FlushInner`; a FULL-contract assert guards it); and `~OutStream` releases nothing:
an `OutStream::InnerCharge` guard beside the stream in `RenderToString` releases the inner string's budget charge,
on an exception too, with a FULL-contract check in `~OutStream` that nothing stays charged. The remaining +1..2 Ir
on plain_text are the two new members' initialisation in the render's stream.
