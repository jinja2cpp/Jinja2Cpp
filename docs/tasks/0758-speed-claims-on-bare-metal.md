---
status: in-progress
priority: high
area: perf
depends: []
touches: [.github/workflows/comparison.yml, bench/bencher/, bench/run.py, bench/report.py, bench/README.md, docs/comparison.md]
---
# The published speed claims come from one run on a shared machine

**Problem.** `docs/comparison.md` and the website print the ratios of a single run on a virtual machine with unknown
neighbours, and count a 1% lead as a win. A later run on another machine turned "faster on 41 of 41" into 40 of 41.

**What was checked (2026-12-31).** Ten nightly `benchmark` runs (2026-12-21 to 12-30, on different runner CPUs),
geometric mean of Render over the cases each run compares:

| Against | Range over ten nights | Published |
|---|---:|---:|
| Python Jinja2 | 7.69x to 8.71x | 8.27x |
| MiniJinja | 2.46x to 2.89x | 2.70x |
| Tera | 1.53x to 1.72x | 1.52x |
| inja | 5.32x to 6.75x | 6.91x |
| minja | 10.02x to 12.68x | 12.27x |

The whole comparison on Bencher's bare-metal runner (Xeon at 3.2 GHz, master c772e7e, three complete rounds of 14
jobs, 2026-12-31). The page and the first bare-metal column cover the same cases; the last column is every case of
c772e7e in the three rounds:

| Geometric mean against | Cases | Published page | Bare metal | All cases, rounds 1 / 2 / 3 |
|---|---:|---:|---:|---:|
| Render: Python Jinja2 | 41 | 8.27x | 7.36x | 6.84x / 6.82x / 6.80x (43 cases) |
| Render: inja | 7 | 6.91x | 6.64x | 6.64x / 6.63x / 6.63x |
| Render: minja | 16 | 12.27x | 11.65x | 11.36x / 11.38x / 11.33x (17) |
| Render: MiniJinja | 28 | 2.70x | 2.54x | 2.52x / 2.52x / 2.52x (30) |
| Render: Tera | 16 | 1.52x | 1.57x | 1.57x / 1.57x / 1.57x |
| Load: Python Jinja2 | 41 | 354.61x | 298.62x | 301x / 302x / 301x (43) |
| Load: inja | 7 | 1.55x | 1.64x | 1.64x / 1.63x / 1.64x |
| Load: minja | 16 | 9.58x | 10.03x | 9.95x / 9.89x / 9.90x (17) |
| Load: MiniJinja | 28 | 1.09x | 1.13x | 1.12x / 1.11x / 1.12x (30) |
| Load: Tera | 16 | 2.86x | 2.78x | 2.78x / 2.78x / 2.77x |

Our own times differ between the rounds by 0.6% at the median and 2.9% at most, against 5-15% on shared runners.

- Every average of the page holds in kind. Against Python the page is 12% (Render) and 19% (Load) above bare metal.
- Render against Python: ahead on 43 of 43 cases in each round. `big_int_radix` is 1.17x on this CPU, but 0.90x to
  1.33x over the nightly runners (task 0757), so "every case" is true per machine, not everywhere.
- Render against Tera: `plain_text`, `substitute`, `tera_realistic` and `tera_teams` are level (0.97x to 1.07x).
- Load against MiniJinja is about level on average, and MiniJinja is ahead on 9 or 10 of 30 cases, by up to 25%
  (`strings`).
- The page was measured on ae9f88b with the Python of its container; the image has Ubuntu's Python 3.12.3. Part of the
  difference against Python may be the interpreter's build.

**Decided (Ruslan, 2026-12-31).** The page shows both runs, the GitHub runner's and the bare-metal one, from now on, and
is refreshed from time to time up to the release candidate.

**In progress, in a PR of its own.**
- The `comparison` workflow builds once and measures twice. The image for bare metal carries the runner's own programs,
  interpreter and libraries, so the two runs differ in the hardware alone.
- `report.py` quotes the bare-metal averages, shows both sets of tables, and counts cases within 10% as level.

**Filed from it:** 0757, 0760, 0761, 0762 and 0763, the places where a rival is ahead or level.

**Left.** Refresh the page after each perf batch and on the release candidate.

**Done when** the page and the website print the numbers of both machines for the same commit.
