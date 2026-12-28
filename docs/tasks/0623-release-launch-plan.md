---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1189
priority: medium
area: release
depends: [0246, 0617]
touches: [docs/launch/]
---
# A launch plan for 2.0

**Problem.** 2.0 arrives more than two years after 1.3.2. The comparison report (0246), the
Python module on PyPI and the roadmap (0617) are only seen by people who already look at
the repository. Ruslan (2026-11-28): no beta, which would push us to the side. The release
itself has to make the noise.

**Proposal.** `docs/launch/` holds the plan, the drafts, and a checklist that runs on the tag
day:
- An announcement post: what changed since 1.3.2, the parity score, the speed and
  robustness tables, and `pip install jinja2cpp` as a faster drop-in for Python Jinja2
  (0248, with its upstream-suite pass rate).
- Channels: r/cpp, Hacker News, the Python and LLM communities (the Hugging Face forum,
  r/LocalLLaMA), isocpp.org news, and awesome-cpp and awesome-llm lists. Also lightning talk
  proposals for C++ conferences (CppCon, Meeting C++, C++Now).
- The order: registries and PyPI first, then the site and report, then the posts.
- Every external post is drafted here and approved by Ruslan before it goes out.

**Done when.** The plan and drafts are on master before the RC, and the tag-day checklist is
complete with links to each published post.

**Status (2026-12-28, batch 32 A).** The plan, drafts, talk proposals and checklist are in
[docs/launch/](../launch/README.md). Nothing is posted. The task stays in-progress until the
tag-day checklist has the links of the published posts.
