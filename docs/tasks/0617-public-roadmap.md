---
status: done
priority: medium
area: docs
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1120
touches: [docs/roadmap.md, "site:docs/roadmap/"]
shares: [README.md]
---
# Publish a public roadmap

**Problem.** The last release is 1.3.2 (June 2024), and the website was last updated in
2022. From outside, the project looks dormant, even though more than 500 tasks have
landed since October 2026. The backlog in `docs/tasks/` is internal: it has about 600
files and no user-facing view of where the project is heading. Ruslan (2026-11-28) chose to
improve visibility through a roadmap rather than a beta release.

**Proposal.** `docs/roadmap.md`, linked from the README and published on the site (0239+):
- **2.0:** what it brings, compared with 1.3.2 (parity score, speed against rivals, the
  sandbox and limits, chat templates, the Python module) and the remaining gates, in plain
  words. It gives no dates, only the gate list.
- **After 2.0:** registry publication (ConanCenter, vcpkg, BCR, PyPI) and the adoption work
  (0618 to 0623).
- It is regenerated or reviewed at each batch, and the merge steward checks it on each
  index sync, so that it never drifts from `docs/tasks/`.
- The links point to the parity and comparison reports (`docs/parity.md`, 0246).

**Done when.** `docs/roadmap.md` is on master and linked from the README, and its 2.0 list
matches `docs/release-2.0.md`'s open gates on the day it lands.

**Done.** `docs/roadmap.md`, linked from the README; the steward checklist keeps it current. Its
"After 2.0" list follows `docs/release-2.0.md` section 5, not the list above: by the 2.0 scope
rule the C API, CLI and adoption tasks (0618 to 0623) are in 2.0. The site page is left to 0242.
