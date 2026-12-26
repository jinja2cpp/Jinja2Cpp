---
status: open
priority: medium
area: docs
depends: [0246]
touches: [bench/report.py, docs/comparison.md, "site:bin/sync-library-docs", "site:docs/comparison.md"]
---
# Comparison report: publish it on the site and add the sections 0246 left out

**Problem.** 0246's first PR generates `docs/comparison.md` (speed, per-area feature parity, robustness, injection,
versions, how to rerun) and a `comparison` workflow that produces it from a release candidate. It leaves out what needs
another task's output or a decision, and it is not on the website yet.

**Proposal.**
1. **Site page.** After the 0246 PR merges and the site's pin (`_data/library.yml`) moves past it, add one entry to
   `PAGES` in `site:bin/sync-library-docs` (`docs/comparison.md` to `docs/comparison.md`, permalink `/docs/comparison/`),
   run the script and commit its output. 0243's performance page links to it.
2. **Python module rows.** `bench/run.py --python-module` needs the module on `PYTHONPATH`; the `comparison` workflow
   builds only the C++ tree. Build the module in the workflow and pass the flag, so the page carries the
   `jinja2cpp (Python)` column (0355) and the module's parity pass rate (G13 names it, 0248).
3. **Threads and Hub.** Rows for multi-threaded throughput (`MT/Render`, `bench --threads`) and the Hub sweep headline
   (0614, `hub-sweep.yml`'s result) as sections of `bench/report.py`.
4. **Footprint and licenses.** The table 0615 produces (binary size, dependencies, license, portability), once 0615 lands.
5. **Release step.** Copy the artifact of the `comparison` run on the release candidate to `docs/comparison.md` in the
   RC's docs commit (`docs/release-2.0.md`, G13), so the page names the RC commit.

**Done when.** The page is live at `/docs/comparison/` on the site, carries the module, thread, Hub and footprint
sections, and the release steps name the regeneration.
