---
status: done
priority: low
area: ci
depends: [0613]
touches: [.github/workflows/, bench/robustness/]
shares: [docs/release-2.0.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1156
---
# Run the robustness column on a schedule and on the release candidate

**Problem.** 0613 added `bench/robustness/run.py`: it replays the fuzz regressions, the parity corpus and the chat
templates through Jinja2C++ and four rival engines under ASan, and `--expect-clean jinja2cpp` exits 1 on any crash, hang or
memory outcome of Jinja2C++. Nothing runs it, so the numbers in `bench/README.md` go stale and a regression in what the
column claims (0 crashes, 0 hangs, 0 memory blow-ups) would be found by hand. A run takes 8 minutes on 4 cores plus a clang
ASan build of the library and the engines (about 15 minutes cold).

**Proposal.** A weekly workflow (and `workflow_dispatch`) that builds `robustness_driver` as the README describes and runs
`run.py --out counts.json --expect-clean jinja2cpp`, uploads `counts.json`, and writes the table to the job summary. Release
gate G13 (docs/release-2.0.md) names the run on the candidate commit. The rivals' counts are not gated: they move with the
rivals' releases, which stay pinned in `bench/CMakeLists.txt`.

**Done when.** The workflow is green on master, its summary shows the table, and G13 cites it.

**Landed.** `.github/workflows/robustness.yml` (weekly Tuesday 03:17 UTC, `workflow_dispatch`, and pull requests that touch the column): clang-18 ASan build of `robustness_driver`, `run.py --out counts.json --expect-clean jinja2cpp`, the table in the job summary, `counts.json` and `table.md` uploaded. G13 in docs/release-2.0.md cites it. The first run is the PR's own check.
