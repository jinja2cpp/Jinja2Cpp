---
status: in-progress
priority: high
area: perf
depends: []
touches: [bench/bencher/, bench/run.py, bench/report.py, bench/README.md, docs/comparison.md]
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

A first part of the comparison on Bencher's bare-metal runner (Xeon at 3.2 GHz, master c772e7e, one round, 6 of 14
shards: 20 cases have a Python run). Each pair of numbers covers the same cases:

| Render against | Cases | Published page | Bare metal |
|---|---:|---:|---:|
| Python Jinja2 | 20 | 7.05x | 6.31x |
| MiniJinja | 12 | 2.09x | 1.97x |
| Tera | 4 | 1.17x | 1.16x |
| minja | 5 | 9.51x | 9.14x |
| inja | 1 | 11.02x | 10.73x |

Load against Python was 276x where the page has 336x on the same 20 cases, so Load is the least portable number.

- The averages hold in kind; quote them rounded, not to two decimals.
- `big_int_radix` against Python is 0.90x to 1.33x by CPU (task 0757): not a safe win.
- Render against Tera is a tie, not a win, on `for_filter_if`, `substitute`, `tera_realistic` and `tera_teams`.
- The image has Ubuntu's Python 3.12.3, the page's run had the one of `actions/setup-python`; part of the difference
  against Python may be the interpreter's build.

**Done here.** `bench/bencher/` runs the comparison as one offline image; `report.py` counts cases within 10% as level.

**Left.**
1. The other 8 shards, then two more rounds. An unclaimed Bencher project has a daily limit, so this needs an account.
2. Decide whether the release candidate's page (G13) takes its speed tables from the bare-metal run, and name the CPU.

**Done when** three complete bare-metal rounds agree within 5% on the means, and the page and the website print
numbers that they support.
