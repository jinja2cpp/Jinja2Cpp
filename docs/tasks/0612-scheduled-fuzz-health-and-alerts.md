---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1046
priority: high
area: robustness
depends: [0624]
touches: [.github/workflows/fuzz.yml#fuzz, .github/workflows/scheduled-health.yml, docs/steward-checklist.md, fuzz/regressions/]
---
# Triage the nightly fuzz findings and alert on red scheduled runs

**Problem.** Nobody reads the scheduled workflows, so 18 red nights of the differential check
(0624) went unnoticed. The audit of 2026-11-28 also found:
- libFuzzer targets failing their Fuzz step on master's nightly runs: `host` (2026-11-19),
  `untrusted` (2026-11-13 and 2026-11-24) and `alloc_failure` (2026-11-27). The logs of the
  last three show LeakSanitizer reports; the 2026-11-13 log was not read. No task covers
  them, and their artifacts expire
  (90 days, or sooner under the repository's retention setting).
- The "Minimize corpus" step hit the 90-minute job cap on at least five nights. Those
  corpora were never saved, so later runs start from older ones.

A gate that nobody reads gives no protection. G8 also asks for "no new crash, leak or silent
wrong value" on the candidate.

**Proposal.**
1. Download the failing inputs from those runs, reproduce each one under ASan/LSan, and add
   a regression input to `fuzz/regressions/` for every real leak. Fix each leak here, or file
   it as its own task when the fix touches files another open task owns.
2. Give minimization its own time budget (`-max_total_time`, or a cap on corpus size), so the
   save step always runs.
3. Add a `scheduled-health.yml` workflow (daily, after the nightlies). It lists the
   scheduled runs on master and opens or updates one issue per red workflow, labelled
   `nightly-red`, then closes the issue when the workflow is green again.
4. Add a line to `docs/steward-checklist.md`: the steward reads open `nightly-red` issues
   at every wake.

**Done when.** Every failing input from 2026-11-11 to 2026-11-28 is reproduced and then
either fixed with a regression input or filed. Three consecutive nights of `fuzz.yml` are
green, with the corpus saved. A deliberately red dispatch opens a `nightly-red` issue, and
a green rerun closes it.

**Result (batch 17 A).** Triage of the scheduled runs 2026-11-11 to 2026-11-29 (CI logs; the
artifact zips could not be fetched from the agent container):

| Date | Target | Report | Outcome |
|---|---|---|---|
| 11-13 | untrusted | 1829 B in 12 allocations via `ScopeRef::ForName` (`RenderLoopInScopes`), plus 1 OOM input | leak: the scope maps of a frame the cycles below leaked; `LoopFrame::Clear` empties them now. The OOM input was not recovered |
| 11-19 | host | 728 B in 1 allocation, `MakeRef<LoopFrame>` in `LoopFramePool::TakeOther` | fixed (cycle 2) |
| 11-24 | untrusted | 1776 B in 3 allocations (recursive loop, wide include) | fixed (cycles 1 and 2) |
| 11-25 | untrusted | 816 B in 1 allocation, LoopFrame, at exit (empty unit) | fixed, same stack and size as cycle 2 |
| 11-27 | alloc_failure | 816 B in 1 allocation, LoopFrame, at exit (empty unit) | fixed, same as 11-25 |
| 11-11 to 11-28 | differential | runner lost or job cap | 0624 |

Two cycles through a loop frame escaped the render's collector (src/statements.cpp):
1. `loop.changed(loop)` (or `[loop]`, or `loop.changed` itself) stores into the frame's
   `lastChanged` list without noting the store; `CallLoopChanged` now notes each argument as
   `list.append` does.
2. A loop over a list the body appends `loop` to holds its own frame among its items once the
   list is gone. A frame kept past its loop (or left by an error) whose bounded walk (depth 3, 64
   objects) reaches the frame itself is now noted (`NoteKeptFrame`, after the rest of a stopped
   loop is collected), and `LoopFrame::Clear` drops what `Traverse` reports. Other kept frames,
   recursive loops over lists and dicts among them, stay unnoted, so the notes keep no tree
   (`LimitsEnvTest.DroppedNestedClosuresGiveTheirTreesBack` rows). When the note cannot be
   allocated the frame is cleared and the render fails (or is failing already), instead of
   leaking: 5400 allocation-failure inputs over nine loop templates replay clean under ASan, and
   `fuzz/regressions/alloc-failure-loop-own-items.j2` pins one.

Filed: 0633 (a cycle through a frame that the host also holds leaks once the host drops it;
the same before this fix).

The CI logs printed no `Base64:` for these inputs, so the templates were rebuilt from the stacks
and checked to leak before the fix (ASan and valgrind); that they are the exact CI inputs is
unproven. Regression inputs: `fuzz/regressions/cycle-through-loop-changed-self.j2`,
`cycle-through-loop-own-items.j2`; rows in `ExpressionTest.CyclesThroughObjects` (outputs from
Jinja2 3.1.6). After the fix, local fuzzing found nothing: untrusted 25 min, host 15 min,
alloc_failure 10 min. The Fuzz step now prints every reproducer under 8 KiB as base64, so the
next finding is readable from the log alone.

The minimize step never hit the job cap in this window (nine runs were cancelled during it at
20-24 minutes, for a reason the log tails do not show); it now has its own 20-minute budget, the job 120 minutes,
and both minimize and save also run after a red Fuzz step. `scheduled-health.yml` and
`scripts/scheduled_health.py` keep one `nightly-red` issue per red scheduled workflow (also one
that has not run on schedule for 9 days) and close it when green; `--self-test` checks the
decisions. Still to do after the merge: a deliberately red dispatch that opens an issue and a
green rerun that closes it (a workflow can be dispatched only once it is on master), and three
consecutive green nights of `fuzz.yml` with the corpus saved.

**After the merge.** The red dispatch check passed on 2026-11-29: a red `hub-sweep` dispatch
opened #1049 and a green one closed it. It also opened a false alarm for `scheduled-health`
itself, which had not run yet; #1051 fixed that (a workflow with no run is red only once it is
9 days old). Night 1 (2026-11-30, run 46410557475) was green on every job with the corpus saved.
Night 2 (2026-12-01, run 46724150229) was red on three jobs:
- `prompt_escape` found a special token leaking through prompt-mode escaping. It reproduces
  only in the clang RelWithDebInfo fuzz build: filed 0636.
- `loader` reported out of memory after its resident size grew over the run. The input it
  blamed is fine on its own: filed 0637.
- The differential check's Compare step hit its 30-minute limit. Reading the replay's output
  re-split the whole buffer on every 64 KiB read, which is quadratic in a long output line:
  one chunk of 250 inputs took 198 s instead of 2 s. That is fixed here, and the replays now
  run `--jobs` at a time. On the 4373-input local corpus the C++ side went from 260 s to 50 s,
  with identical outcomes.
The three-night count restarts once 0636 and 0637 are fixed, or the nights are green without them.

**Closed 2026-12-21.** After 0636 (#1062) and 0637 (#1066) the nights went red again from 2026-12-06 on other
causes, fixed by 0647 (#1072, merged 2026-12-18). Since then three scheduled runs in a row were green on every job
with the corpus saved: 2026-12-19 (run 50462168145), 2026-12-20 (50600144174) and 2026-12-21 (50764145655). The
differential check's Python side ran cold on the first two nights (2155 s and 1414 s for about 21.1k inputs; the
second found no usable cache, likely a new interpreter build in the fingerprint) and from the cache on the third
(560 inputs rendered, 20647 cached, 61 s). The corpus merge still never finishes in its budget: 0648.
