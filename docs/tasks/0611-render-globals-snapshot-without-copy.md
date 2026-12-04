---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1059
priority: low
area: perf
depends: [0164]
touches: [src/template_impl.h, src/render_workspace.h, src/render_workspace.cpp, src/cycle_collector.cpp]
---
# A render reads the thread's globals snapshot without a shared_ptr copy

**Problem.** Every render of a template with an environment copies the thread's cached
`std::shared_ptr<const GlobalsSnapshot>` (`GetGlobalsSnapshot`, src/template_impl.h) and
releases it at the end: an out-of-line `__shared_count` copy and `_M_release`, about 30
instructions of `Render/plain_text`'s 950 after 0164 (callgrind, master 7171afd plus 0164),
and two atomic read-modify-writes per render in a multi-threaded program. The copy is
there because the render may outlive the cache entry: a render started inside it may
convert the globals again and replace the cached snapshot (`ConvertGlobalsSnapshot`), and
`GlobalScopeWritten` resets it.

**Proposal.** Hold a plain pointer to the cached snapshot and keep a snapshot the cache drops
while a render runs on the thread (RenderScope's count) alive in the workspace, as
`RenderWorkspace::Retire` keeps a replaced template, freed once no render runs. Check what
points at the render's own `shared_ptr` today: `RunningGlobals::owner`, which a nested
render copies to share the snapshot and `SharedSnapshotKeeper` compares, and the swap of a
suspendable render's workspace (`SwapContents`, docs/tasks/0457). A lifetime change on the
render path: architect plan first, sanitizer runs on the nested-render, suspension and
global-written tests.

**Done when.** `Render/plain_text` and `Render/substitute` lose the copy (about -25 Ir each)
with no other Render row worse than +0.3%, and the nested-render tests (0324, 0481, 0491)
pass under ASan/UBSan.

**Done.** Design B of the architect plan (docs/tasks/0611 plan): the cache owns the snapshot alone
(`unique_ptr`), a render holds a plain pointer in its `RunningGlobals` entry, and
`RenderWorkspace::DropGlobals` hands a snapshot the cache drops to the outermost running render that reads it
(`RunningGlobals::kept`), so it dies where the shared_ptr local did, before that render's collector. A render
registers in the chain before it takes the snapshot, with no collector until its params are converted, so the
window in which a GenericMap accessor renders is covered (test `NestedRenderInAGenericParamOfItsOuterRender`).
Tests: `ReplacedGlobalsGoWithTheirLastRender`, `GlobalsSnapshotOutlivesCacheChangesWhileSuspended`. Measured with
`bench/count.py`: `Render/plain_text` 950 to 937 and `Render/substitute` 1,631 to 1,619 (-13 each, short of the
-25 estimated: the earlier registration, the `kept` slot and its check give back about 17 of the 30), no
Render row worse than +0.18%. The rest of the Done-when line holds; the shortfall was reported with the PR.
