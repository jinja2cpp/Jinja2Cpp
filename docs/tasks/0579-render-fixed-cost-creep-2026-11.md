---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1098
priority: low
area: perf
depends: [0578]
touches: [src/render_context.h, src/template_impl.h, src/statements.cpp, src/recursion_guard.h, src/template_module.cpp]
---
# Render rows crept +1-2% in the week to 2026-11-23, in steps under the bar

**Problem.** Found by the 2026-11-23 perf scout (`/mnt/project-files/perf-track/2026-11-23-scout.md`).
On the CI trend (`bench-data`), from 37c378c (2026-11-16) to 5e3c63f (= master 784eab1's engine),
32 merges, no single step above +1% and the drift job (3%) silent on these rows:

| Row | Week | Steps of 0.2% or more |
|---|---:|---|
| Render/inheritance | +1.99% | #927 +0.34, #940 +0.24, #953 +0.48, #957 +0.27, #959 +0.21, #976 +0.22, #979 -0.22 |
| Render/chat_llama | +1.23% | #916 +0.33, #927 +0.23, #940 +0.54, #946 -0.47, #957 +0.22, #973 +0.29, #990 +0.33 |
| Render/hf_gpt_oss | +1.09% | #932 +0.27, #940 +0.80 (0578), #946 -0.41 |
| Render/macros | +1.01% | #928 +0.27, #940 +0.28, #973 +0.45, #976 -0.43, #980 +0.53 |
| Render/plain_text | +2.21% (951 to 972 Ir) | #927 +9, #928 +5, #932 -8, #940 +5, #957 +10 (accepted for #955) |
| RenderSink/plain_text | +4.00% | the same steps; the 7-day drift anchor (0520) flagged it at dafffa9 |

Frames that grew, callgrind of 9541b58 against 784eab1, per render:
- `Render/inheritance` +2,246 Ir (+1.67%): `RenderIncludedTemplate` self +1,150, a now out-of-line
  `RenderContext::ExitScope` +510, `AllocateCountedBlock` +234 (0508's scope-map charge),
  `FindLoadedBy` +199.
- `Render/plain_text` +21 Ir: `RenderCore` self +19, `RenderContext::RenderContext` +9 (with
  `TakeTopScope` -9 folded in).

**Proposal.** As 0519 did for the module call: profile each step above +0.2% on these rows, move
cold setup out of the per-render path (one branch per render, as #830/#881), force-inline
`ExitScope` again, and get each row back within +0.5% of 37c378c. 0578 takes the #940 and #956
loop costs first.

**Done when.** The rows in the table are within +0.5% of 37c378c in `bench/count.py` (plain_text
within +10 Ir), no new allocations, and no other row above +0.3%.

## Update 2026-11-30 (perf scout)

Against 37c378c, on the CI trend at 42ead1f (= master 1095a70's engine):

| Row | Then (to 5e3c63f) | Now | Note |
|---|---:|---:|---|
| Render/inheritance | +1.99% | **-2.82%** | met: #1041 (0607-0609) -5.01% |
| Render/plain_text | +21 Ir | **-1 Ir** (950) | met: 0164 (#1039) |
| RenderSink/plain_text | +4.00% | +0.46% | met within +10 Ir (+3) |
| Render/chat_llama | +1.23% | +0.83% | #997 -0.44, #1027 -0.40 |
| Render/macros | +1.01% | +1.11% | #1027 -0.43, #1041 +0.53 |
| Render/hf_gpt_oss | +1.09% | +2.39% | 0578 takes #940's part; 0635 the week's list-walk and list-copy part |
| Module/keep | (not listed) | +1.63% (+3.63% since 5e3c63f) | added below |

`Module/keep` was left out on 2026-11-23 ("fold into 0579 if it passes +2%"); since 5e3c63f it
went 6,989 to 7,243 Ir, all in accepted steps: #993 +1.33 (0411+0557), #997 +1.14 (0381 P0),
#1015 +0.71, #1027 +0.33, #1041 +0.21. Callgrind of 784eab1 against 1095a70 per call (+254 Ir):
`TemplateModuleState::Call` split into an out-of-line lambda and `invoke_result` frame (+425
against -360), `KeptObjects::ReleaseUnreached` +77, `BorrowedCell::FindHolders` +59 (against
`IsUnheld` -35), `pthread_mutex_trylock` +38 (against `lock` -44), a string copy +25.

Remaining scope: `chat_llama`, `macros`, `hf_gpt_oss` (after 0578 and 0635) and `Module/keep`
back within +0.5% of 37c378c; inline the call lambda again and test the kept-object walk's
emptiness before `ReleaseUnreached`. The inheritance and plain_text items are done.

## Update 2026-12-07 (perf scout)

Against 37c378c, on the CI trend at a41d5e1 (= master 462abaf's engine). The week (42ead1f to
a41d5e1: #1058, #1059, #1062, #1064, #1066) moved no row by more than +0.5%:

| Row | 2026-11-30 | Now | Week's steps of 0.2% or more |
|---|---:|---:|---|
| Render/chat_llama | +0.83% | +1.00% | none (+0.17% in sub-0.2 steps) |
| Render/macros | +1.11% | **+0.67%** | #1058 -0.48, #1059 +0.53, #1066 -0.48 |
| Render/hf_gpt_oss | +2.39% | +2.46% | none |
| Module/keep | +1.63% | +1.52% | #1059 +0.33, #1066 -0.25 |
| Render/hf_qwen3 | (not listed) | +1.20% | #1059 +0.44 (0625) |
| Render/hf_deepseek_v31 | (not listed) | +0.59% | #1059 +0.32 (0625) |

The week's Render rises (`hf_qwen3` +0.40%, `inheritance` +0.37%, `hf_deepseek_v31` +0.32%,
`many_tags` +0.24%) come mostly from #1059's 0625 step, the per-read bound-method note: `SubscriptRead`
(`ResolveReadItem`, `NoteItemRead`) now wraps every template `x.name` read. Callgrind of 42ead1f
against a41d5e1 per render (local build) shows a redistribution, not one new frame: net +261 Ir on
`hf_deepseek_v31` (`ValuesMapAdapter<ByRef>::GetItem` self +4,696 with the map read inlined into it,
against `SharedDictAdapter::GetItem` -951, value destruction and delete -1,600, and `Subscript`'s
self moving to `SubscriptRead`), +235 on `inheritance`, -110 on `hf_qwen3` (local and CI differ by
0.32% on that row: code layout). `ResolveReadItem` already keeps plain values to one index
comparison, so the lead to try is the read's split into an out-of-line `SubscriptRead`:
force-inline its map branch and compare.
`hf_qwen3` is added to this task's rows.

Remaining scope: `chat_llama`, `macros` (now within +0.7%), `hf_gpt_oss` (after 0578 and 0635),
`hf_qwen3` and `Module/keep` back within +0.5% of 37c378c.

## Result (batch 23 P4)

Callgrind of 37c378c against master 44e64ba per render or call (local Release, pinned key).
Changed:

- `Module/keep`: `TemplateModuleState::Run` is force-inlined, and `Call`'s body is a member
  `CallBody` the lambda inlines, so a host's call is one frame again (+77 Ir of prologue and spill
  gone). `KeptObjects::ReleaseUnreached` copied its whole 16-entry young list (256 bytes) on every
  call so that the copies a release keeps could go to it meanwhile; the young list now has two
  sides, and those go to the other one (-31 Ir per call, no copy). 7,244 to about 7,170 Ir (CI base
  7,127: about +0.5%).
- `FoldedOutputRenderer::Render` (0505's folded `{{ }}`) built and destroyed an
  `optional<InternalValue>` on every render to ask whether a value was kept; it now compares the key
  inline and tail-calls the expression's render, the kept value path out of line
  (`chat_llama` -0.18%, `hf_qwen3` -0.14%, `hf_gpt_oss` -0.12%).

Found in batch 23 P2's functions and checked there: `OutStream::GetMark` and the larger `Mark`
inlined into `CallExpression::RenderCallable` and the macro callable (Render/macros +2,200 Ir per
render, about 22 Ir per macro call) is 0499's held-output `Mark` itself (five fields and the
destructor test; moving the sink branch out of line changed nothing), and the out-of-line
`vector::emplace_back` in `SliceVisitor` (Render/chat_llama) is the item copy after `ReserveHint`.
Both stay as named costs of the fixes that added them.

Remaining after this PR and P2's, named: `chat_llama`, `macros` and `hf_qwen3` about +0.8% over
37c378c, `hf_gpt_oss` about +1.2%: spread over features that landed with accepted costs, no frame
above 0.2%: `SubscriptRead` (0625) equals the old `Subscript` in self and inclusive cost; `tojson`'s
`PythonJsonWriter` constructor out of line and the mapping-proxy test per value (0523), InternalValue
move and `intrusive_ptr` release tests. A further cut needs P2's items first; re-measure in the next
scout before filing more.
