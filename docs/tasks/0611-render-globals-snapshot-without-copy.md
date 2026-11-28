---
status: open
priority: low
area: perf
depends: [0164]
touches: [src/template_impl.h, src/render_workspace.h, src/render_workspace.cpp]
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
